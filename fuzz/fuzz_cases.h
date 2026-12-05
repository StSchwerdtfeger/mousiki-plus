#pragma once
// The inputs that come from outside, one function each, shared by the libFuzzer targets (fuzz/fuzz_*.cpp) and by the quick random-input test
// that runs with the normal tests (tests/test_parser_robustness.cpp). Every function takes arbitrary bytes and must neither crash, hang, nor
// trip a sanitizer; what comes out does not matter here.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <thread>
#include <vector>
#if defined(_WIN32)
#include <process.h>
#define MUSIC_FUZZ_PID _getpid()
#else
#include <unistd.h>
#define MUSIC_FUZZ_PID getpid()
#endif

#include "book_cue.h"
#include "cli_commands.h"
#include "cli_core.h"
#include "id3_edit.h"
#include "chiptune.h"
#include "lyrics_fetcher.h"
#include "native_duration.h"
#include "playlist_import.h"
#include "playlist_manager.h"
#include "remote_server.h"
#include "scrobble.h"
#include "scrobble_overlay.h"
#include "tiny_json.h"

namespace mousiki::fuzz {

inline std::string text_of(const uint8_t* d, size_t n) { return std::string(reinterpret_cast<const char*>(d), n); }

// a folder of our own for the cases that read a file (one per process, so parallel fuzzers do not meet)
inline const std::filesystem::path& scratch_dir() {
    static const std::filesystem::path p = [] {
        auto d = std::filesystem::temp_directory_path() / ("mousiki_fuzz_" + std::to_string(MUSIC_FUZZ_PID));
        std::error_code ec;
        std::filesystem::create_directories(d, ec);
        return d;
    }();
    return p;
}
inline std::filesystem::path write_scratch(const char* name, const uint8_t* d, size_t n) {
    const auto f = scratch_dir() / name;
    std::ofstream o(f, std::ios::binary | std::ios::trunc);
    o.write(reinterpret_cast<const char*>(d), static_cast<std::streamsize>(n));
    return f;
}

// .lrc / plain lyrics text (from the web, from a file next to the track, from the tags)
inline void lyrics_case(const uint8_t* d, size_t n) {
    const std::string raw = text_of(d, n);
    double delay = 0;
    (void)lyrics_read_lines(raw, &delay);
    (void)lyrics_plain_lines(raw);
}

// the JSON of the web services and of the program's own files
inline void json_case(const uint8_t* d, size_t n) {
    const std::string raw = text_of(d, n);
    tinyjson::Value v;
    if (tinyjson::parse(raw, v)) (void)tinyjson::escape(v.as_string());
    tinyjson::Value a;
    (void)tinyjson::parse_answer(raw, a);
}

// What the player does first with a command line that came over the network (/api/cli), without the player: each command of the chain
// goes through the network's allow-list and the argument checks (cli_commands.h), the answer says what would run. The fuzz case below
// answers the server's queue with it, so the whole way of a network line is fuzzed: request, PIN, queue, the checks, the JSON reply.
inline std::string network_line_answer(const std::string& line, bool& ok) {
    ok = true;
    std::string out;
    for (const std::string& part : cli::split_chain(line)) {
        bool soft = false;
        const std::string one = cli::script_line(part, soft);
        if (one.empty()) continue;
        std::string name, arg;
        cli::split_command(one, name, arg);
        std::string why = cli::network_refusal(name, arg);
        if (why.empty()) {
            if (const cli::Command* c = cli::find_command(name)) why = cli::arg_error(*c, arg);
            else why = "unknown command \"" + name + "\"";
        }
        out += (out.empty() ? "" : "\n") + (why.empty() ? "ok: " + name + (arg.empty() ? "" : " " + arg) : "error: " + why);
        if (!why.empty() && !soft) {
            ok = false;
            break;
        }
    }
    return out;
}

// Stands in for the player while one request of the fuzz case below is answered: takes the commands the server queued and answers the
// /api/cli ones at once (network_line_answer). Started for that request and joined after it (a thread that stayed would take the
// commands of whatever runs next in the same process, the normal tests among them).
class NetworkAnswerer {
public:
    NetworkAnswerer()
        : t_([this] {
              while (!stop_.load()) {
                  for (const remote::Command& c : remote::net::take_commands()) {
                      if (c.name != "cli" || c.id.empty()) continue;
                      bool ok = true;
                      const std::string text = network_line_answer(c.arg, ok);
                      remote::net::deliver_reply(c.id, ok, text);
                  }
                  std::this_thread::sleep_for(std::chrono::microseconds(200));
              }
          }) {}
    ~NetworkAnswerer() {
        stop_ = true;
        t_.join();
    }

private:
    std::atomic<bool> stop_{false};
    std::thread t_;
};

// One request of the remote app's web server, as it comes in: the request line, the headers (Host, X-Mousiki-Pin, Origin,
// Sec-Fetch-Site ...), up to 8 KB -- read by parse_request() as serve_one() does, then answered by handle_request(). Twice: with
// /api/cli off (the default), and with it on, where a line with the right PIN (123456) goes through the queue to the stand-in of the
// player and back as JSON. The address of the peer comes from the input too (LAN or not, the shared range). Every lock-out is reset
// for each input (a new PIN ends them), so the guessing limits do not shut the door on the rest of the run.
inline void remote_case(const uint8_t* d, size_t n) {
    static const bool once = [] {
#if !defined(_WIN32)
        // a valid command may write a file for the program (remote_control): into a throw-away HOME, never the real one
        setenv("HOME", scratch_dir().string().c_str(), 1);
        unsetenv("XDG_CONFIG_HOME");
#endif
        return true;
    }();
    (void)once;
    const std::string raw = text_of(d, n);
    const remote::net::ParsedRequest pr = remote::net::parse_request(raw);
    std::string path;
    std::vector<std::pair<std::string, std::string>> q;
    (void)remote::net::parse_request_line(pr.line, path, q);
    (void)remote::net::host_ok(pr.host, "");
    (void)remote::net::host_ok(pr.host, pr.line);
    (void)remote::net::lan_peer(pr.line);
    (void)remote::net::lan_peer(pr.line, true);
    (void)remote::net::pin_ok(pr.line);
    const unsigned char last = n ? d[n - 1] : 0;
    const std::string peer = last < 200 ? "192.168.1." + std::to_string(last)
        : last < 230                    ? "100.64.0." + std::to_string(last)
                                        : "8.8.8." + std::to_string(last);
    for (const bool cli_on : {false, true}) {
        if (cli_on && raw.find("/api/cli") == std::string::npos) break;   // (the same answer as with it off)
        remote::net::configure({false, 4747, "654321", "", false});        // (a new PIN: every lock-out ends)
        remote::net::configure({false, 4747, "123456", "", cli_on});
        if (cli_on) {
            NetworkAnswerer answerer;
            (void)remote::net::handle_request(pr.line, peer, pr.host, pr.hdr);
        } else {
            (void)remote::net::handle_request(pr.line, peer, pr.host, pr.hdr);
        }
    }
}

// The ID3 writer: an MP3 file (any bytes) gets new title / artist / album / year frames -- the frame walk of the tag that is there, the
// new tag, the ID3v1 tag at the end. The file is a scratch copy; the edits change with the input's first byte.
inline void id3_case(const uint8_t* d, size_t n) {
    const auto f = write_scratch("fuzz_tags.mp3", d, n);
    const unsigned char k = n ? d[0] : 0;
    std::vector<std::pair<std::string, std::string>> edits = {
        {"TIT2", "Fuzz title"}, {"TPE1", (k & 1) ? "" : "Artist \xC3\xA9 \xE6\x97\xA5"}, {"TALB", std::string(k % 61, 'a')}, {"YEAR", (k & 2) ? "1999" : ""}};
    std::string err;
    (void)id3_edit_text_frames(f, edits, &err);
    if (n >= 128) (void)id3v1_with_edits(text_of(d + n - 128, 128), edits);
    (void)id3v1_with_edits(text_of(d, n), edits);
}

// Scrobbling: what Last.fm / ListenBrainz answer (any status, any body), what curl printed, the two files (scrobble.json,
// scrobble_queue.json), and the overlay's paste and keys; the first byte picks the HTTP status. Whatever comes back must be printable text
// and keys / tokens that pass the checks (they go into a request), never an escape sequence.
inline void scrobble_case(const uint8_t* d, size_t n) {
    using namespace mousiki::scrobble;
    const std::string raw = text_of(d, n);
    static const int kStatus[] = {0, 200, 400, 401, 403, 404, 429, 500, 502, 503};
    const int http = kStatus[(n ? d[0] : 0) % (sizeof kStatus / sizeof kStatus[0])];
    auto printable = [](const std::string& s) {
        for (char c : s)
            if (static_cast<unsigned char>(c) < 0x20 || c == 0x7f) std::abort();
    };
    for (const Reply& r : {lastfm_reply(http, raw), listenbrainz_submit_reply(http, raw), listenbrainz_validate_reply(http, raw)}) {
        printable(r.message);
        printable(r.user);
        if (!r.session_key.empty() && !token_ok(r.session_key)) std::abort();
        if (!r.token.empty() && !token_ok(r.token)) std::abort();
    }
    const HttpResult h = curl_result(n ? d[0] % 8 : 0, raw);
    if (h.http != 0 && (h.http < 100 || h.http > 599)) std::abort();
    const Accounts a = accounts_from_json(raw);
    if ((!a.lastfm.session_key.empty() && !token_ok(a.lastfm.session_key)) || (!a.listenbrainz.token.empty() && !token_ok(a.listenbrainz.token))) std::abort();
    printable(a.lastfm.user);
    (void)accounts_from_json(accounts_to_json(a));
    std::vector<Pending> q = queue_from_json(raw);
    if (q.size() > kQueueMax) std::abort();
    if (!q.empty()) {
        (void)lastfm_body(lastfm_scrobble(queue_batch(q, 0), "k", "s"), "secret");
        (void)listenbrainz_json("import", queue_batch(q, 1));
    }
    // the request a tag can be part of: a body with anything in it never breaks out of its quoted value
    HttpRequest req;
    req.url = kListenBrainzSubmit;
    req.headers = {"Content-Type: application/json"};
    req.body = raw;
    req.post = true;
    const std::string cfg = curl_config(req);
    size_t lines = 0;
    for (char c : cfg) lines += c == '\n';
    if (lines != 4) std::abort();
    // the overlay: a paste and a few keys
    mousiki::scrobble_ui::State st;
    st.open = true;
    st.editing = 1 + (n ? d[0] % 3 : 0);
    mousiki::scrobble_ui::paste(st, raw);
    View v;
    for (size_t i = 0; i < std::min<size_t>(n, 64); ++i) (void)mousiki::scrobble_ui::key(st, v, d[i], (d[i] & 0x80) != 0);
}

// a playlist of the program (one path a line) and an imported M3U / M3U8
inline void playlist_case(const uint8_t* d, size_t n) {
    write_scratch("fuzz_list.txt", d, n);
    (void)PlaylistManager::load(scratch_dir(), "fuzz_list");
    const auto m3u = write_scratch("fuzz_import.m3u8", d, n);
    std::string name;
    std::vector<std::filesystem::path> tracks;
    int urls = 0;
    std::vector<ExtInf> inf;
    (void)import_parse_m3u(m3u, &name, &tracks, &urls, &inf);
}

// the .cue file of an audio book and its bookmark lines
inline void cue_case(const uint8_t* d, size_t n) {
    const auto f = write_scratch("fuzz_book.cue", d, n);
    BookCue c;
    if (c.load(f)) {
        (void)c.get("TITLE");
        (void)c.get("REM NARRATOR");
        (void)c.get_raw("REM BOOKMARK");
        c.set("REM PUBLISHER", "x");
        (void)c.save(scratch_dir() / "fuzz_book_out.cue");
    }
    BookMark m;
    if (parse_bookmark(text_of(d, n), m)) (void)format_bookmark(m);
}

// the readers of the tags and the length in the audio files themselves (they run inside the program, on files from anywhere): the first byte
// picks the kind of file, the rest is the file
inline void tags_case(const uint8_t* d, size_t n) {
    static const char* const kExt[] = {".mp3", ".flac", ".ogg", ".opus", ".m4a", ".mp4", ".wav", ".sid", ".aac", ".m4b"};
    if (n == 0) return;
    const char* ext = kExt[d[0] % (sizeof kExt / sizeof kExt[0])];
    const auto f = write_scratch((std::string("fuzz_audio") + ext).c_str(), d + 1, n - 1);
    (void)probe_duration_native(f);
    const std::string e = ext;
    if (e == ".mp3") (void)probe_id3v2_native(f);
    else if (e == ".flac") (void)probe_flac_native(f);
    else if (e == ".ogg" || e == ".opus") (void)probe_ogg_native(f);
    else if (e == ".m4a" || e == ".m4b" || e == ".mp4" || e == ".aac") (void)probe_mp4_native(f);
    else if (e == ".wav") (void)probe_wav_native(f);
    else if (e == ".sid") (void)read_sid_header(f);
    // (the other readers are tried on every file too: a file is not always what its extension says)
    (void)probe_id3v2_native(f);
    (void)probe_flac_native(f);
    (void)probe_ogg_native(f);
    (void)probe_mp4_native(f);
    (void)probe_wav_native(f);
}

} // namespace mousiki::fuzz

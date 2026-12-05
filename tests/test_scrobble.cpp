// Scrobbling (scrobble.h, scrobble_service.h, scrobble_overlay.h, md5.h): the rules, the texts that go to Last.fm / ListenBrainz and
// to curl, the answers, the files, and the whole worker against a fake network -- no request ever leaves the test.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <sstream>
#include <thread>

#include "md5.h"
#include "process_util.h"
#include "scrobble.h"
#include "scrobble_overlay.h"
#include "scrobble_service.h"
#include "task_owner.h"
#include "terminal_ui.h"
#include "test_framework.h"
#include "tiny_json.h"

using namespace mousiki;
using namespace mousiki::scrobble;
namespace fs = std::filesystem;

namespace {

Track song(const std::string& artist = "Artist", const std::string& title = "Title", int dur = 200, long long at = 1700000000) {
    Track t;
    t.artist = artist;
    t.title = title;
    t.album = "Album";
    t.duration = dur;
    t.started_at = at;
    return t;
}

std::string slurp(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

// A form body back into its fields (for checking what would be sent).
std::map<std::string, std::string> form(const std::string& body) {
    std::map<std::string, std::string> m;
    std::istringstream in(body);
    for (std::string kv; std::getline(in, kv, '&');) {
        const size_t eq = kv.find('=');
        auto dec = [](const std::string& s) {
            std::string o;
            for (size_t i = 0; i < s.size(); ++i) {
                if (s[i] == '%' && i + 2 < s.size()) {
                    o += static_cast<char>(std::stoi(s.substr(i + 1, 2), nullptr, 16));
                    i += 2;
                } else o += s[i];
            }
            return o;
        };
        m[dec(kv.substr(0, eq))] = eq == std::string::npos ? "" : dec(kv.substr(eq + 1));
    }
    return m;
}

std::string field(const std::string& body, const std::string& key) {   // (a copy: no reference into a temporary map)
    const auto m = form(body);
    const auto it = m.find(key);
    return it == m.end() ? std::string("<missing>") : it->second;
}

struct TempDir {
    fs::path dir;
    TempDir() {
        static int n = 0;
        dir = fs::temp_directory_path() / ("mousiki_scrobble_test_" + std::to_string(++n) + "_" + std::to_string(reinterpret_cast<uintptr_t>(this)));
        fs::remove_all(dir);
        fs::create_directories(dir);
    }
    ~TempDir() {
        std::error_code ec;
        fs::remove_all(dir, ec);
    }
};

// The fake network: answers by address, remembers every request.
struct FakeNet {
    std::vector<HttpRequest> seen;
    std::vector<HttpResult> answers;   // given out in order; empty: "no answer"
    HttpResult next(const HttpRequest& r) {
        seen.push_back(r);
        if (answers.empty()) return HttpResult{};
        HttpResult a = answers.front();
        answers.erase(answers.begin());
        return a;
    }
};
HttpResult answer(int http, const std::string& body) {
    HttpResult r;
    r.http = http;
    r.curl_exit = 0;
    r.body = body;
    return r;
}

}  // namespace

// ---- MD5 ---------------------------------------------------------------------------------------------------------------------------------

TEST(scrobble_md5_rfc1321_vectors) {
    CHECK_EQ(md5_hex(""), std::string("d41d8cd98f00b204e9800998ecf8427e"));
    CHECK_EQ(md5_hex("a"), std::string("0cc175b9c0f1b6a831c399e269772661"));
    CHECK_EQ(md5_hex("abc"), std::string("900150983cd24fb0d6963f7d28e17f72"));
    CHECK_EQ(md5_hex("message digest"), std::string("f96b697d7cb7938d525a2f31aaf161d0"));
    CHECK_EQ(md5_hex("abcdefghijklmnopqrstuvwxyz"), std::string("c3fcd3d76192e4007dfb496cca67e13b"));
    CHECK_EQ(md5_hex("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789"), std::string("d174ab98d277d9f5a5611c2c9f419d9f"));
    CHECK_EQ(md5_hex("12345678901234567890123456789012345678901234567890123456789012345678901234567890"), std::string("57edf4a22be3c955ac49da2e2107b67a"));
    CHECK_EQ(md5_hex("The quick brown fox jumps over the lazy dog"), std::string("9e107d9d372bb6826bd81d3542a419d6"));
    // the lengths around the padding boundary (55 / 56 / 63 / 64 bytes) give different, 32-digit hashes
    std::vector<std::string> seen;
    for (size_t n : {55u, 56u, 57u, 63u, 64u, 65u, 119u, 120u}) {
        const std::string h = md5_hex(std::string(n, 'x'));
        CHECK_EQ(h.size(), size_t(32));
        for (const auto& s : seen) CHECK(s != h);
        seen.push_back(h);
    }
}

// ---- the rules ---------------------------------------------------------------------------------------------------------------------------

TEST(scrobble_when_a_play_counts) {
    CHECK_NEAR(threshold_sec(200), 100.0, 1e-9);   // half
    CHECK_NEAR(threshold_sec(600), 240.0, 1e-9);   // at most 4 minutes
    CHECK_NEAR(threshold_sec(0), 240.0, 1e-9);     // length unknown
    CHECK(track_eligible(song()));
    CHECK(!track_eligible(song("Artist", "Title", 30)));   // 30 s is not longer than 30 s
    CHECK(track_eligible(song("Artist", "Title", 31)));
    CHECK(track_eligible(song("Artist", "Title", 0)));
    CHECK(!track_eligible(song("-", "Title")));             // the player's "no tag"
    CHECK(!track_eligible(song("Artist", "  ")));
    CHECK(!track_eligible(song("\x1b\x07", "Title")));      // nothing but control characters

    Play p;
    p.begin(song("A", "T", 200));
    CHECK(p.active());
    CHECK(!p.heard(10));
    CHECK(!p.heard(99.5));
    CHECK(p.heard(100));      // counts once ...
    CHECK(!p.heard(150));     // ... and only once
    p.begin(song("A", "T", 20));
    CHECK(!p.active() && !p.heard(1000));
    p.begin(song("A", "T", 1000));
    CHECK(!p.heard(239) && p.heard(240));
    p.begin(song("A", "T", 300));
    p.clear();
    CHECK(!p.heard(1000));
    p.begin(song("A", "T", 300));
    CHECK(!p.heard(-1) && !p.heard(std::nan("")));
}

TEST(scrobble_fields_are_cleaned) {
    CHECK_EQ(clean_field("  Hello\tWorld \n"), std::string("Hello World"));
    CHECK_EQ(clean_field("a\x1b[31mb"), std::string("a[31mb"));   // ESC out
    CHECK_EQ(clean_field("-"), std::string(""));
    const std::string longer(kFieldMax + 50, 'x');
    CHECK_EQ(clean_field(longer).size(), kFieldMax);
    std::string utf;   // a cut never splits a character
    for (size_t i = 0; i < kFieldMax; ++i) utf += "\xC3\xA9";
    const std::string c = clean_field(utf);
    CHECK(c.size() <= kFieldMax && c.size() % 2 == 0);
}

// ---- Last.fm -----------------------------------------------------------------------------------------------------------------------------

TEST(scrobble_lastfm_signature_and_body) {
    const Params p = {{"method", "auth.getSession"}, {"token", "tok123456"}, {"api_key", "k"}, {"format", "json"}};
    // sorted by name, format left out, the secret at the end
    CHECK_EQ(lastfm_signature(p, "SECRET"), md5_hex("api_keykmethodauth.getSessiontokentok123456SECRET"));
    const std::string body = lastfm_body(lastfm_get_session("k", "tok123456"), "SECRET");
    const auto f = form(body);
    CHECK_EQ(f.at("api_sig"), md5_hex("api_keykmethodauth.getSessiontokentok123456SECRET"));
    CHECK_EQ(f.at("format"), std::string("json"));
    CHECK(body.find("SECRET") == std::string::npos);   // the secret itself is never sent
    CHECK_EQ(url_encode("a b&c=d/é~"), std::string("a%20b%26c%3Dd%2F%C3%A9~"));
}

TEST(scrobble_lastfm_requests) {
    std::vector<Track> batch;
    for (int i = 0; i < 60; ++i) batch.push_back(song("A" + std::to_string(i), "T", 200, 1700000000 + i));
    const Params p = lastfm_scrobble(batch, "key", "sess");
    int artists = 0;
    for (const auto& kv : p)
        if (kv.first.compare(0, 7, "artist[") == 0) ++artists;
    CHECK_EQ(artists, 50);   // at most 50 in one request
    const auto f = form(lastfm_body(p, "s"));
    CHECK_EQ(f.at("artist[0]"), std::string("A0"));
    CHECK_EQ(f.at("timestamp[49]"), std::to_string(1700000049));
    CHECK_EQ(f.at("method"), std::string("track.scrobble"));
    CHECK_EQ(f.at("sk"), std::string("sess"));
    const auto np = form(lastfm_body(lastfm_now_playing(song("A&B", "T=1"), "key", "sess"), "s"));
    CHECK_EQ(np.at("artist"), std::string("A&B"));
    CHECK_EQ(np.at("track"), std::string("T=1"));
    CHECK_EQ(np.at("duration"), std::string("200"));
    CHECK_EQ(lastfm_auth_url("0123456789abcdef0123456789abcdef", "tok_123"),
             std::string("https://www.last.fm/api/auth/?api_key=0123456789abcdef0123456789abcdef&token=tok_123"));
}

TEST(scrobble_lastfm_answers) {
    Reply r = lastfm_reply(200, R"({"token":"abcdef0123456789"})");
    CHECK(r.outcome == Outcome::Ok && r.token == "abcdef0123456789");
    r = lastfm_reply(200, R"({"session":{"name":"bob","key":"d580d57f32848f5dcf574d1ce18d78b2","subscriber":0}})");
    CHECK(r.outcome == Outcome::Ok && r.session_key == "d580d57f32848f5dcf574d1ce18d78b2" && r.user == "bob");
    r = lastfm_reply(200, R"({"session":{"name":"bob","key":"bad key\r\nX: y"}})");   // a key that could go into a request: not taken
    CHECK(r.outcome == Outcome::Rejected && r.session_key.empty());
    r = lastfm_reply(200, R"({"scrobbles":{"scrobble":[],"@attr":{"accepted":2,"ignored":"1"}}})");
    CHECK(r.outcome == Outcome::Ok && r.accepted == 2 && r.ignored == 1);
    CHECK(lastfm_reply(403, R"({"error":9,"message":"Invalid session key"})").outcome == Outcome::AuthLost);
    CHECK(lastfm_reply(200, R"({"error":14,"message":"Unauthorized Token"})").outcome == Outcome::NotYet);
    CHECK(lastfm_reply(503, R"({"error":11,"message":"offline"})").outcome == Outcome::Retry);
    CHECK(lastfm_reply(200, R"({"error":16})").outcome == Outcome::Retry);
    CHECK(lastfm_reply(429, R"({"error":29})").outcome == Outcome::Retry);
    CHECK(lastfm_reply(400, R"({"error":6,"message":"Invalid parameters"})").outcome == Outcome::Rejected);
    CHECK(lastfm_reply(200, R"({"error":13})").outcome == Outcome::KeyRefused);   // a wrong shared secret: the key, not the scrobbles
    CHECK(lastfm_reply(403, R"({"error":10,"message":"Invalid API key"})").outcome == Outcome::KeyRefused);
    CHECK(lastfm_reply(403, R"({"error":26,"message":"Suspended API key"})").outcome == Outcome::KeyRefused);
    CHECK(lastfm_reply(0, "").outcome == Outcome::Retry);
    CHECK(lastfm_reply(502, "<html>bad gateway</html>").outcome == Outcome::Retry);
    CHECK(lastfm_reply(404, "<html>").outcome == Outcome::Rejected);
    // a message from the server reaches the screen without escape sequences
    r = lastfm_reply(400, "{\"error\":6,\"message\":\"evil \\u001b]0;title\\u0007 text\"}");
    CHECK(r.message.find('\x1b') == std::string::npos && r.message.find('\x07') == std::string::npos);
    // nonsense in place of numbers
    r = lastfm_reply(200, R"({"scrobbles":{"@attr":{"accepted":"9999999999","ignored":-5}}})");
    CHECK(r.accepted <= 1000000 && r.ignored <= 0);
}

// ---- ListenBrainz ------------------------------------------------------------------------------------------------------------------------

TEST(scrobble_listenbrainz_payloads) {
    tinyjson::Value v;
    CHECK(tinyjson::parse(listenbrainz_json("playing_now", {song("Rick \"R\" Astley", "Never")}), v));
    CHECK_EQ(tinyjson::string_field(v, "listen_type"), std::string("playing_now"));
    const tinyjson::Value* pl = v.find("payload");
    CHECK(pl && pl->arr.size() == 1);
    if (pl && pl->arr.size() == 1) {
        CHECK(pl->arr[0].find("listened_at") == nullptr);   // playing_now carries no time
        const tinyjson::Value* md = pl->arr[0].find("track_metadata");
        CHECK(md && tinyjson::string_field(*md, "artist_name") == "Rick \"R\" Astley");
        CHECK(md && tinyjson::string_field(*md, "release_name") == "Album");
        const tinyjson::Value* ai = md ? md->find("additional_info") : nullptr;
        CHECK(ai && tinyjson::number_field(*ai, "duration_ms") == 200000.0);
        CHECK(ai && tinyjson::string_field(*ai, "submission_client") == "Mousiki");
    }
    CHECK(tinyjson::parse(listenbrainz_json("single", {song(), song()}), v));
    CHECK(v.find("payload") && v.find("payload")->arr.size() == 1);   // single: exactly one
    CHECK(tinyjson::number_field(v.find("payload")->arr[0], "listened_at") == 1700000000.0);
    std::vector<Track> many(80, song());
    CHECK(tinyjson::parse(listenbrainz_json("import", many), v));
    CHECK_EQ(v.find("payload")->arr.size(), kBatch);
}

TEST(scrobble_listenbrainz_answers) {
    CHECK(listenbrainz_submit_reply(200, R"({"status":"ok"})").outcome == Outcome::Ok);
    CHECK(listenbrainz_submit_reply(401, R"({"code":401,"error":"Invalid authorization token."})").outcome == Outcome::AuthLost);
    CHECK(listenbrainz_submit_reply(429, "").outcome == Outcome::Retry);
    CHECK(listenbrainz_submit_reply(503, "").outcome == Outcome::Retry);
    CHECK(listenbrainz_submit_reply(0, "").outcome == Outcome::Retry);
    CHECK(listenbrainz_submit_reply(400, R"({"code":400,"error":"bad"})").outcome == Outcome::Rejected);
    Reply r = listenbrainz_validate_reply(200, R"({"code":200,"message":"Token valid.","valid":true,"user_name":"alice"})");
    CHECK(r.outcome == Outcome::Ok && r.user == "alice");
    CHECK(listenbrainz_validate_reply(200, R"({"code":200,"message":"Token invalid.","valid":false})").outcome == Outcome::AuthLost);
    CHECK(listenbrainz_validate_reply(500, "").outcome == Outcome::Retry);
    r = listenbrainz_validate_reply(200, "{\"valid\":true,\"user_name\":\"a\\u001b[2Jb\"}");
    CHECK(r.user.find('\x1b') == std::string::npos);
}

// ---- curl --------------------------------------------------------------------------------------------------------------------------------

TEST(scrobble_curl_config_cannot_be_broken_out_of) {
    HttpRequest r;
    r.url = "https://api.listenbrainz.org/1/submit-listens";
    r.headers = {"Authorization: Token abcdef12-3456", "Content-Type: application/json"};
    r.body = "{\"x\":\"line\\nbreak\"}\n--insecure\n\"; -k";   // a body with real line breaks and quotes
    const std::string c = curl_config(r);
    CHECK(!c.empty());
    // every line is one of the four options, its value one quoted string
    std::istringstream in(c);
    int lines = 0;
    for (std::string l; std::getline(in, l);) {
        ++lines;
        CHECK(l.rfind("url = \"", 0) == 0 || l.rfind("header = \"", 0) == 0 || l.rfind("data-raw = \"", 0) == 0 || l.rfind("write-out = \"", 0) == 0);
        CHECK(l.back() == '"');
        // inside the quotes no quote is left unescaped
        for (size_t i = l.find('"') + 1; i + 1 < l.size(); ++i)
            if (l[i] == '"') CHECK(l[i - 1] == '\\');
    }
    CHECK_EQ(lines, 5);
    CHECK_EQ(curl_quote("a\"b\\c\nd\x01"
                        "e"),
             std::string("\"a\\\"b\\\\c\\nde\""));
    // what is refused
    HttpRequest bad = r;
    bad.url = "http://api.listenbrainz.org/";   // not https
    CHECK(curl_config(bad).empty());
    bad.url = "https://x.org/ a";
    CHECK(curl_config(bad).empty());
    bad.url = "file:///etc/passwd";
    CHECK(curl_config(bad).empty());
    bad = r;
    bad.headers = {"Authorization: Token x\r\nX-Evil: 1"};   // a header with a line break
    CHECK(curl_config(bad).empty());
    bad.headers = {"no colon"};
    CHECK(curl_config(bad).empty());
    // the arguments: the checks stay on the command line, nothing secret is there
    const auto args = curl_args();
    CHECK(args.size() > 2 && args[1] == "-q");   // first, or a .curlrc is read
    bool https_only = false, config_stdin = false;
    for (size_t i = 0; i + 1 < args.size(); ++i) {
        if (args[i] == "--proto" && args[i + 1] == "=https") https_only = true;
        if (args[i] == "--config" && args[i + 1] == "-") config_stdin = true;
    }
    CHECK(https_only && config_stdin);
    for (const auto& a : args) CHECK(a != "-k" && a != "--insecure" && a != "-L" && a != "--location");
}

TEST(scrobble_curl_output) {
    HttpResult r = curl_result(0, "{\"ok\":1}\n200");
    CHECK(r.http == 200 && r.body == "{\"ok\":1}");
    r = curl_result(0, "line1\nline2\n401");
    CHECK(r.http == 401 && r.body == "line1\nline2");
    r = curl_result(6, "\n000");   // could not resolve the host
    CHECK(r.http == 0 && r.body.empty() && r.curl_exit == 6);
    r = curl_result(0, "no status");
    CHECK(r.http == 0);
    r = curl_result(0, "x\n2000");
    CHECK(r.http == 0);
    r = curl_result(0, "x\n036");   // not an HTTP status
    CHECK(r.http == 0);
    r = curl_result(0, "x\n999");
    CHECK(r.http == 0);
    r = curl_result(-1, "");
    CHECK(r.http == 0 && r.curl_exit == -1);
}

#if !defined(_WIN32)
TEST(scrobble_stdin_reaches_the_program_and_not_the_argument_list) {
    const ProcResult r = run_capture_input({"sh", "-c", "cat"}, "secret-on-stdin\n", 1024);
    CHECK_EQ(r.exit_code, 0);
    CHECK_EQ(r.out, std::string("secret-on-stdin\n"));
    const ProcResult cut = run_capture_input({"sh", "-c", "cat"}, std::string(5000, 'z'), 100);   // at most max_out kept
    CHECK_EQ(cut.out.size(), size_t(100));
    const ProcResult gone = run_capture_input({"sh", "-c", "exit 3"}, std::string(1 << 20, 'z'), 100);   // the child does not read: no SIGPIPE death
    CHECK_EQ(gone.exit_code, 3);
    CHECK(run_capture_input({"mousiki-no-such-program-xyz"}, "x", 10).exit_code == -1);
}
#endif

// ---- small checks ------------------------------------------------------------------------------------------------------------------------

TEST(scrobble_small_checks) {
    CHECK_EQ(screen_text("ok\x1b[2J\x07\r\nnext\xC2\x9B"
                         "31m",
                         100),
             std::string("ok[2J  next31m"));
    CHECK_EQ(screen_text(std::string(500, 'a'), 64).size(), size_t(64));
    CHECK(token_ok("0123abcd-ef01-2345-6789-abcdef012345"));
    CHECK(!token_ok("short"));
    CHECK(!token_ok("abc def ghi"));
    CHECK(!token_ok("abcdefgh\r\nX: 1"));
    CHECK(!token_ok(std::string(129, 'a')));
    CHECK_EQ(token_trim("  \"0123abcd-ef01\"\n"), std::string("0123abcd-ef01"));
    CHECK(api_key_ok("0123456789abcdefABCDEF0123456789"));
    CHECK(!api_key_ok("0123456789abcdefABCDEF012345678"));
    CHECK(!api_key_ok("0123456789abcdefABCDEF012345678g"));
    CHECK_EQ(masked("0123456789abcdef"),
             std::string("\xE2\x80\xA2\xE2\x80\xA2\xE2\x80\xA2\xE2\x80\xA2\xE2\x80\xA2\xE2\x80\xA2\xE2\x80\xA2\xE2\x80\xA2"
                         "cdef"));
    CHECK(masked("abc").find("abc") == std::string::npos);   // a short one shows nothing of itself
    CHECK_EQ(backoff_sec(0), 0LL);
    CHECK_EQ(backoff_sec(1), 30LL);
    CHECK_EQ(backoff_sec(2), 60LL);
    CHECK_EQ(backoff_sec(20), 1800LL);
}

// ---- files -------------------------------------------------------------------------------------------------------------------------------

TEST(scrobble_accounts_file) {
    Accounts a;
    a.lastfm.user = "bob";
    a.lastfm.session_key = "d580d57f32848f5dcf574d1ce18d78b2";
    a.lastfm.enabled = false;
    a.listenbrainz.token = "0123abcd-ef01-2345-6789-abcdef012345";
    a.listenbrainz.user = "alice";
    a.now_playing = false;
    const Accounts b = accounts_from_json(accounts_to_json(a));
    CHECK(b.lastfm.user == "bob" && b.lastfm.session_key == a.lastfm.session_key && !b.lastfm.enabled);
    CHECK(b.listenbrainz.token == a.listenbrainz.token && b.listenbrainz.user == "alice" && !b.now_playing);
    // a damaged or hand-edited file: values that do not look right are not used
    const Accounts c =
        accounts_from_json(R"({"lastfm":{"session_key":"x\r\nInjected: 1","api_key":"nothex","api_secret":"x"},"listenbrainz":{"token":"a b"}})");
    CHECK(c.lastfm.session_key.empty() && c.lastfm.api_key.empty() && c.listenbrainz.token.empty());
    const Accounts d = accounts_from_json("not json at all {{{");
    CHECK(d.lastfm.session_key.empty() && d.listenbrainz.token.empty() && d.now_playing);
}

TEST(scrobble_queue_file_and_operations) {
    std::vector<Pending> q;
    Pending p;
    p.track = song();
    queue_push(q, p);   // for no service: not kept
    CHECK(q.empty());
    for (int i = 0; i < 5; ++i) {
        p.track = song("A" + std::to_string(i));
        p.lastfm = true;
        p.listenbrainz = i % 2 == 0;
        queue_push(q, p);
    }
    CHECK_EQ(queue_count(q, 0), size_t(5));
    CHECK_EQ(queue_count(q, 1), size_t(3));
    const std::vector<Pending> back = queue_from_json(queue_to_json(q));
    CHECK_EQ(back.size(), size_t(5));
    CHECK(back[2].track.artist == "A2" && back[2].listenbrainz && back[1].lastfm && !back[1].listenbrainz);
    queue_done(q, 0, 2);   // A0, A1 sent to Last.fm: A1 waits for nothing more and goes
    CHECK_EQ(q.size(), size_t(4));
    CHECK_EQ(std::string(queue_batch(q, 0).front().artist), std::string("A2"));
    CHECK_EQ(std::string(queue_batch(q, 1).front().artist), std::string("A0"));
    queue_forget(q, 1);
    CHECK_EQ(q.size(), size_t(3));
    CHECK_EQ(queue_count(q, 1), size_t(0));
    // the cap: the oldest go
    std::vector<Pending> big;
    p.lastfm = true;
    for (size_t i = 0; i < kQueueMax + 10; ++i) {
        p.track = song("A" + std::to_string(i));
        queue_push(big, p);
    }
    CHECK_EQ(big.size(), kQueueMax);
    CHECK_EQ(big.front().track.artist, std::string("A10"));
    // damaged entries are left out
    const auto bad =
        queue_from_json(R"({"pending":[{"artist":"","title":"x","started_at":5,"lastfm":true},{"artist":"a","title":"b","started_at":0,"lastfm":true},
        {"artist":"a","title":"b","started_at":7,"lastfm":false,"listenbrainz":false},3,{"artist":"a","title":"b","started_at":9,"lastfm":true}]})");
    CHECK_EQ(bad.size(), size_t(1));
    // numbers far out of range (found by the fuzzer: the cast was undefined)
    const auto huge = queue_from_json(R"({"pending":[{"artist":"a","title":"b","duration":1e300,"started_at":1.7e66,"lastfm":true}]})");
    CHECK(huge.size() == 1 && huge[0].track.duration == 24 * 3600 && huge[0].track.started_at == 9000000000000000LL);
}

// ---- the worker against a fake network ---------------------------------------------------------------------------------------------------

TEST(scrobble_nothing_is_sent_while_nothing_is_connected) {
    TempDir td;
    FakeNet net;
    Scrobbler s(td.dir, [&](const HttpRequest& r) { return net.next(r); });
    s.play_begin(song());
    s.play_heard(500);
    s.play_end();
    for (long long t = 0; t < 10; ++t) CHECK(!s.step(1700000000 + t));
    CHECK(net.seen.empty());
    CHECK(s.queue().empty());
    CHECK(!fs::exists(td.dir / "scrobble_queue.json"));   // (not even kept)
}

TEST(scrobble_listenbrainz_flow) {
    TempDir td;
    FakeNet net;
    Scrobbler s(td.dir, [&](const HttpRequest& r) { return net.next(r); });
    long long now = 1700000000;
    const std::string token = "0123abcd-ef01-2345-6789-abcdef012345";
    // a wrong token: refused, nothing kept
    s.listenbrainz_connect("not a token!");
    CHECK(!s.step(now));
    net.answers.push_back(answer(200, R"({"code":200,"message":"Token invalid.","valid":false})"));
    s.listenbrainz_connect(token);
    CHECK(s.step(now));
    CHECK_EQ(net.seen.back().url, std::string(kListenBrainzValidate));
    CHECK(!net.seen.back().post);
    CHECK(s.accounts().listenbrainz.token.empty());
    CHECK(!s.view().lb_connected);
    // the right one
    now += 5;
    net.answers.push_back(answer(200, R"({"code":200,"message":"Token valid.","valid":true,"user_name":"alice"})"));
    s.listenbrainz_connect(" " + token + "\n");
    CHECK(s.step(now));
    CHECK_EQ(net.seen.back().headers.at(0), "Authorization: Token " + token);
    CHECK(s.view().lb_connected && s.view().lb_user == "alice");
    CHECK(slurp(td.dir / "scrobble.json").find(token) != std::string::npos);
#if !defined(_WIN32)
    CHECK((fs::status(td.dir / "scrobble.json").permissions() & (fs::perms::group_all | fs::perms::others_all)) == fs::perms::none);
#endif
    // a play: now playing at once, the listen once half of it was heard
    s.play_begin(song("Artist", "Title", 200, now));
    net.answers.push_back(answer(200, R"({"status":"ok"})"));
    now += 2;
    CHECK(s.step(now));
    CHECK(net.seen.back().body.find("\"playing_now\"") != std::string::npos);
    s.play_heard(50);
    CHECK(!s.step(now + 2));   // not yet
    s.play_heard(100);
    CHECK_EQ(s.queue().size(), size_t(1));
    net.answers.push_back(answer(503, ""));   // the service is down: kept, tried again later
    now += 4;
    CHECK(s.step(now));
    CHECK(net.seen.back().body.find("\"single\"") != std::string::npos);
    CHECK_EQ(s.queue().size(), size_t(1));
    CHECK(!s.step(now + 5));      // waits (30 s)
    net.answers.push_back(answer(200, R"({"status":"ok"})"));
    CHECK(s.step(now + 31));
    CHECK(s.queue().empty());
    // the queue file was written and holds no secret
    const std::string qf = slurp(td.dir / "scrobble_queue.json");
    CHECK(qf.find(token) == std::string::npos);
    // the access is revoked on the site: stop, the token goes from the file
    s.play_begin(song("A2", "T2", 100, now + 40));
    s.play_heard(60);
    net.answers.push_back(answer(200, "{}"));   // (now playing)
    net.answers.push_back(answer(401, R"({"code":401,"error":"Invalid authorization token."})"));
    CHECK(s.step(now + 50));
    CHECK(s.step(now + 52));
    CHECK(s.view().lb_lost && !s.view().lb_connected);
    CHECK(slurp(td.dir / "scrobble.json").find(token) == std::string::npos);
    CHECK(s.view().lb_note.find(token) == std::string::npos);
    CHECK_EQ(s.queue().size(), size_t(1));   // kept for a new connection
    const size_t requests = net.seen.size();
    CHECK(!s.step(now + 5000));
    CHECK_EQ(net.seen.size(), requests);
}

TEST(scrobble_lastfm_flow) {
    TempDir td;
    FakeNet net;
    Scrobbler s(td.dir, [&](const HttpRequest& r) { return net.next(r); });
    long long now = 1700000000;
    // no API key: nothing is asked
    if (builtin_api_key().empty()) {
        s.lastfm_connect();
        CHECK(!s.step(now));
        CHECK(net.seen.empty());
        CHECK(!s.set_own_key("nothex", "nothex"));
        CHECK(s.set_own_key("0123456789abcdef0123456789abcdef", "fedcba9876543210fedcba9876543210"));
    }
    s.lastfm_connect();
    net.answers.push_back(answer(200, R"({"token":"tok0123456789abcdef"})"));
    CHECK(s.step(now));
    CHECK_EQ(net.seen.back().url, std::string(kLastfmApi));
    CHECK(field(net.seen.back().body, "method") == "auth.getToken");
    CHECK(net.seen.back().url.find("api_key") == std::string::npos);   // everything in the body, nothing in the address
    const std::string url = s.take_open_url();
    CHECK(url.rfind("https://www.last.fm/api/auth/?api_key=", 0) == 0 && url.find("token=tok0123456789abcdef") != std::string::npos);
    CHECK(s.take_open_url().empty());   // once
    CHECK_EQ(static_cast<int>(s.view().lf_stage), 2);
    // waiting for the approval: asked every 5 seconds
    CHECK(!s.step(now + 2));
    net.answers.push_back(answer(200, R"({"error":14,"message":"Unauthorized Token - This token has not been authorized"})"));
    CHECK(s.step(now + 5));
    CHECK_EQ(static_cast<int>(s.view().lf_stage), 2);
    net.answers.push_back(answer(200, R"({"session":{"name":"bob","key":"d580d57f32848f5dcf574d1ce18d78b2","subscriber":0}})"));
    CHECK(s.step(now + 10));
    CHECK(field(net.seen.back().body, "token") == "tok0123456789abcdef");
    CHECK(s.view().lf_connected && s.view().lf_user == "bob" && s.view().lf_stage == 0);
    CHECK(s.take_note().find("connected as bob") != std::string::npos);
    // scrobbles: three plays while Last.fm is down, then one request for all of them
    for (int i = 0; i < 3; ++i) {
        s.play_begin(song("A" + std::to_string(i), "T", 200, now + 100 + i * 300));
        s.play_heard(120);
        s.play_end();
    }
    net.answers.clear();
    // (the now playing of the last of them comes first: not answered, never sent again)
    CHECK(s.step(now + 20));
    CHECK_EQ(field(net.seen.back().body, "method"), std::string("track.updateNowPlaying"));
    CHECK_EQ(s.queue().size(), size_t(3));
    net.answers.push_back(answer(503, R"({"error":11,"message":"Service Offline"})"));
    CHECK(s.step(now + 22));
    CHECK_EQ(field(net.seen.back().body, "method"), std::string("track.scrobble"));
    CHECK_EQ(s.queue().size(), size_t(3));
    net.answers.push_back(answer(200, R"({"scrobbles":{"@attr":{"accepted":3,"ignored":0}}})"));
    CHECK(s.step(now + 60));
    const auto f = form(net.seen.back().body);
    CHECK(f.at("artist[0]") == "A0" && f.at("artist[2]") == "A2" && f.count("artist[3]") == 0);
    CHECK(s.queue().empty());
    // revoked on last.fm: the session key goes
    s.play_begin(song("A9", "T", 200, now + 2000));
    s.play_heard(150);
    net.answers.push_back(answer(200, "{}"));
    net.answers.push_back(answer(403, R"({"error":9,"message":"Invalid session key - Please re-authenticate"})"));
    CHECK(s.step(now + 2001));
    CHECK(s.step(now + 2003));
    CHECK(s.view().lf_lost && !s.view().lf_connected);
    CHECK(slurp(td.dir / "scrobble.json").find("d580d57f32848f5dcf574d1ce18d78b2") == std::string::npos);
}

TEST(scrobble_a_secret_repeated_by_the_server_is_not_shown) {
    TempDir td;
    const std::string token = "0123abcd-ef01-2345-6789-abcdef012345";
    {
        Accounts a;
        a.listenbrainz.token = token;
        std::ofstream(td.dir / "scrobble.json") << accounts_to_json(a);
    }
    FakeNet net;
    Scrobbler s(td.dir, [&](const HttpRequest& r) { return net.next(r); });
    s.set_now_playing(false);
    s.play_begin(song());
    s.play_heard(150);
    net.answers.push_back(answer(400, "{\"code\":400,\"error\":\"bad listen for token " + token + "\"}"));
    CHECK(s.step(1700000000));
    CHECK(s.view().lb_note.find(token) == std::string::npos);
    CHECK(s.view().lb_note.find("***") != std::string::npos);
}

TEST(scrobble_disconnect_deletes_the_secret_at_once) {
    TempDir td;
    {
        Accounts a;
        a.listenbrainz.token = "0123abcd-ef01-2345-6789-abcdef012345";
        a.lastfm.session_key = "d580d57f32848f5dcf574d1ce18d78b2";
        a.lastfm.user = "bob";
        std::ofstream(td.dir / "scrobble.json") << accounts_to_json(a);
    }
    FakeNet net;
    Scrobbler s(td.dir, [&](const HttpRequest& r) { return net.next(r); });
    CHECK(s.view().lf_connected && s.view().lb_connected);
    s.play_begin(song());
    s.play_heard(150);
    CHECK_EQ(s.queue().size(), size_t(1));
    s.disconnect(1);
    std::string file = slurp(td.dir / "scrobble.json");
    CHECK(file.find("0123abcd-ef01-2345-6789-abcdef012345") == std::string::npos);
    CHECK(file.find("d580d57f32848f5dcf574d1ce18d78b2") != std::string::npos);   // (the other stays)
    CHECK_EQ(queue_count(s.queue(), 1), size_t(0));   // its waiting scrobbles are not sent to a later account
    s.disconnect(0);
    file = slurp(td.dir / "scrobble.json");
    CHECK(file.find("d580d57f32848f5dcf574d1ce18d78b2") == std::string::npos && file.find("bob") == std::string::npos);
    CHECK(s.queue().empty());
    CHECK(!s.view().lf_connected && !s.view().lb_connected);
    // an answer that arrives after a disconnect is about the old access: it changes nothing
    for (long long t = 0; t < 5; ++t) s.step(1700000000 + t);
    CHECK(net.seen.empty());
}

TEST(scrobble_switched_off_service_gets_nothing) {
    TempDir td;
    {
        Accounts a;
        a.listenbrainz.token = "0123abcd-ef01-2345-6789-abcdef012345";
        a.listenbrainz.enabled = false;
        a.now_playing = true;
        std::ofstream(td.dir / "scrobble.json") << accounts_to_json(a);
    }
    FakeNet net;
    Scrobbler s(td.dir, [&](const HttpRequest& r) { return net.next(r); });
    s.play_begin(song());
    s.play_heard(150);
    CHECK(!s.step(1700000000));
    CHECK(net.seen.empty() && s.queue().empty());
    s.set_enabled(1, true);
    s.set_now_playing(false);
    s.play_begin(song());
    CHECK(!s.step(1700000002));   // now playing is off
    s.play_heard(150);
    net.answers.push_back(answer(200, "{}"));
    CHECK(s.step(1700000004));
    CHECK_EQ(net.seen.size(), size_t(1));
}

TEST(scrobble_worker_thread_sends_and_stops) {
    TempDir td;
    {
        Accounts a;
        a.listenbrainz.token = "0123abcd-ef01-2345-6789-abcdef012345";
        std::ofstream(td.dir / "scrobble.json") << accounts_to_json(a);
    }
    std::mutex mu;
    std::vector<std::string> bodies;
    Scrobbler s(td.dir, [&](const HttpRequest& r) {
        std::lock_guard<std::mutex> lk(mu);
        bodies.push_back(r.body);
        return answer(200, R"({"status":"ok"})");
    });
    TaskOwner owner;
    s.start(owner);
    s.start(owner);   // (once only)
    s.play_begin(song("A", "T", 100, 1700000000));
    s.play_heard(60);
    for (int i = 0; i < 100; ++i) {   // the worker sends now playing, then (a second later) the listen
        {
            std::lock_guard<std::mutex> lk(mu);
            if (bodies.size() >= 2) break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    {
        std::lock_guard<std::mutex> lk(mu);
        CHECK_EQ(bodies.size(), size_t(2));
        if (bodies.size() == 2) CHECK(bodies[0].find("playing_now") != std::string::npos && bodies[1].find("\"single\"") != std::string::npos);
    }
    CHECK(owner.stop_and_join(3000).empty());   // the worker ends when asked (it looks at the stop twice a second)
    CHECK(s.queue().empty());
    CHECK(fs::exists(td.dir / "scrobble_queue.json") && queue_from_json(slurp(td.dir / "scrobble_queue.json")).empty());
}

namespace {
int listens_in(const std::string& body) {
    int n = 0;
    for (size_t at = body.find("\"listened_at\""); at != std::string::npos; at = body.find("\"listened_at\"", at + 1)) ++n;
    return n;
}
}  // namespace

TEST(scrobble_a_refused_batch_loses_only_the_bad_scrobble) {
    TempDir td;
    {
        Accounts a;
        a.listenbrainz.token = "0123abcd-ef01-2345-6789-abcdef012345";
        a.now_playing = false;
        std::ofstream(td.dir / "scrobble.json") << accounts_to_json(a);
    }
    // the service refuses every request that holds A5 (a listen it does not take); the others it takes
    std::vector<int> sizes;
    std::vector<std::string> accepted;
    Scrobbler s(td.dir, [&](const HttpRequest& r) {
        sizes.push_back(listens_in(r.body));
        if (r.body.find("\"A5\"") != std::string::npos) return answer(400, R"({"code":400,"error":"bad listen"})");
        for (int i = 0; i < 8; ++i)
            if (r.body.find("\"A" + std::to_string(i) + "\"") != std::string::npos) accepted.push_back("A" + std::to_string(i));
        return answer(200, R"({"status":"ok"})");
    });
    const long long t0 = 1700000000;
    for (int i = 0; i < 8; ++i) {
        s.play_begin(song("A" + std::to_string(i), "T", 200, t0 + i * 600));
        s.play_heard(150);
        s.play_end();
    }
    long long now = t0 + 10000;
    for (int round = 0; round < 40 && !s.queue().empty(); ++round) {
        s.step(now);
        now += 2;
    }
    CHECK(s.queue().empty());   // all sent but the bad one, which is left out
    CHECK_EQ(accepted.size(), size_t(7));
    CHECK(std::find(accepted.begin(), accepted.end(), "A5") == accepted.end());
    CHECK(!sizes.empty() && sizes.front() == 8);   // first try: everything at once
    CHECK(sizes.size() <= 8);                      // halving: a few requests, not one per scrobble
    CHECK(s.view().lb_note.find("sent") != std::string::npos || s.view().lb_note.find("left out") != std::string::npos);
}

TEST(scrobble_a_service_that_refuses_everything_does_not_drain_the_queue) {
    TempDir td;
    {
        Accounts a;
        a.listenbrainz.token = "0123abcd-ef01-2345-6789-abcdef012345";
        a.now_playing = false;
        std::ofstream(td.dir / "scrobble.json") << accounts_to_json(a);
    }
    int requests = 0;
    Scrobbler s(td.dir, [&](const HttpRequest&) {
        ++requests;
        return answer(400, R"({"code":400,"error":"refused"})");
    });
    const long long t0 = 1700000000;
    for (int i = 0; i < 10; ++i) {
        s.play_begin(song("A" + std::to_string(i), "T", 200, t0 + i * 600));
        s.play_heard(150);
        s.play_end();
    }
    long long now = t0 + 10000;
    for (int round = 0; round < 30; ++round) {
        s.step(now);
        now += 2;
    }
    // split down to one, two single ones left out, the third refusal in a row keeps the rest and waits
    CHECK(s.queue().size() >= 7);
    CHECK(s.view().lb_note.find("kept") != std::string::npos);
}

TEST(scrobble_last_fm_old_scrobbles_and_a_refused_key) {
    TempDir td;
    {
        Accounts a;
        a.lastfm.session_key = "d580d57f32848f5dcf574d1ce18d78b2";
        a.lastfm.api_key = "0123456789abcdef0123456789abcdef";
        a.lastfm.api_secret = "fedcba9876543210fedcba9876543210";
        a.listenbrainz.token = "0123abcd-ef01-2345-6789-abcdef012345";
        a.now_playing = false;
        std::ofstream(td.dir / "scrobble.json") << accounts_to_json(a);
    }
    FakeNet net;
    Scrobbler s(td.dir, [&](const HttpRequest& r) { return net.next(r); });
    const long long now = 1700000000;
    s.play_begin(song("Old", "T", 200, now - 15 * 24 * 3600));   // 15 days ago (played while offline)
    s.play_heard(150);
    s.play_begin(song("New", "T", 200, now - 3600));
    s.play_heard(150);
    s.play_end();
    CHECK_EQ(queue_count(s.queue(), 0), size_t(2));
    // Last.fm: the old one is left out (said in the overlay), the new one is sent; ListenBrainz gets both
    net.answers.push_back(answer(200, R"({"scrobbles":{"@attr":{"accepted":1,"ignored":0}}})"));
    CHECK(s.step(now));
    CHECK_EQ(field(net.seen.back().body, "artist[0]"), std::string("New"));
    CHECK_EQ(field(net.seen.back().body, "artist[1]"), std::string("<missing>"));
    CHECK(s.view().lf_note.find("older than 14 days") != std::string::npos || s.view().lf_note.find("sent") != std::string::npos);
    CHECK_EQ(queue_count(s.queue(), 1), size_t(2));
    // a refused API key: nothing more goes to Last.fm, the scrobbles wait, ListenBrainz goes on
    s.play_begin(song("Third", "T", 200, now));
    s.play_heard(150);
    s.play_end();
    net.answers.clear();
    net.answers.push_back(answer(403, R"({"error":26,"message":"Suspended API key"})"));
    CHECK(s.step(now + 2));
    CHECK(s.view().lf_key_refused);
    CHECK_EQ(queue_count(s.queue(), 0), size_t(1));   // kept
    net.answers.push_back(answer(200, R"({"status":"ok"})"));
    CHECK(s.step(now + 4));
    CHECK(net.seen.back().url == std::string(kListenBrainzSubmit));   // (not Last.fm again)
    // a new key: tried again
    CHECK(s.set_own_key("00112233445566778899aabbccddeeff", "ffeeddccbbaa99887766554433221100"));
    CHECK(!s.view().lf_key_refused);
}

// ---- the overlay -------------------------------------------------------------------------------------------------------------------------

TEST(scrobble_overlay_keys) {
    using scrobble_ui::Action;
    scrobble_ui::State st;
    st.open = true;
    View v;
    // Last.fm: ENTER connects; DEL while connected asks first, only y disconnects
    CHECK(scrobble_ui::key(st, v, '\r', false).kind == Action::LfConnect);
    v.lf_connected = true;
    CHECK(scrobble_ui::key(st, v, kKeyDelete, false).kind == Action::None);
    CHECK_EQ(st.ask, 1);
    CHECK(scrobble_ui::key(st, v, 'n', false).kind == Action::None);
    CHECK_EQ(st.ask, 0);
    scrobble_ui::key(st, v, 'd', false);
    Action a = scrobble_ui::key(st, v, 'y', false);
    CHECK(a.kind == Action::Disconnect && a.which == 0);
    v.lf_stage = 2;
    CHECK(scrobble_ui::key(st, v, '\r', false).kind == Action::LfOpenPage);
    CHECK(scrobble_ui::key(st, v, kKeyDelete, false).kind == Action::LfCancel);
    // ListenBrainz: ENTER opens the token field; a paste keeps printable characters only; ENTER sends it
    st.row = scrobble_ui::kRowLb;
    CHECK(scrobble_ui::key(st, v, '\r', false).kind == Action::None);
    CHECK(scrobble_ui::typing(st));
    scrobble_ui::paste(st, " 0123abcd-ef01-\n2345-6789-abcdef012345\x1b[0m ");
    a = scrobble_ui::key(st, v, '\r', false);
    CHECK(a.kind == Action::None);   // (blanks and the "[0m" of the escape stay in it: not a token)
    st.buffer.clear();
    scrobble_ui::paste(st, "notatoken but with blanks");   // blanks inside: refused, not quietly joined
    CHECK(scrobble_ui::key(st, v, '\r', false).kind == Action::None);
    st.buffer.clear();
    scrobble_ui::paste(st, "0123abcd-ef01-2345-6789-abcdef012345\n");
    a = scrobble_ui::key(st, v, '\r', false);
    CHECK(a.kind == Action::LbConnect && a.text == "0123abcd-ef01-2345-6789-abcdef012345");
    CHECK(!scrobble_ui::typing(st) && st.buffer.empty());
    // ESC in a field: nothing happens
    scrobble_ui::key(st, v, '\r', false);
    scrobble_ui::paste(st, "abcdefgh12345");
    CHECK(scrobble_ui::key(st, v, 27, false).kind == Action::None);
    CHECK(!scrobble_ui::typing(st) && st.buffer.empty());
    // the switches
    st.row = scrobble_ui::kRowLbOn;
    v.lb_enabled = true;
    a = scrobble_ui::key(st, v, 'C', true);
    CHECK(a.kind == Action::SetEnabled && a.which == 1 && !a.on);
    st.row = scrobble_ui::kRowNowPlaying;
    a = scrobble_ui::key(st, v, ' ', false);
    CHECK(a.kind == Action::SetNowPlaying && !a.on);
    // the own API key: key, then secret
    st.row = scrobble_ui::kRowApiKey;
    scrobble_ui::key(st, v, '\r', false);
    scrobble_ui::paste(st, "0123456789abcdef0123456789abcdef");
    CHECK(scrobble_ui::key(st, v, '\r', false).kind == Action::None);
    CHECK_EQ(st.editing, 3);
    scrobble_ui::paste(st, "fedcba9876543210fedcba9876543210");
    a = scrobble_ui::key(st, v, '\r', false);
    CHECK(a.kind == Action::SetKey && a.text == "0123456789abcdef0123456789abcdef" && a.text2 == "fedcba9876543210fedcba9876543210");
    // the rows wrap; ESC closes
    st.row = 0;
    scrobble_ui::key(st, v, 'A', true);
    CHECK_EQ(st.row, scrobble_ui::kRows - 1);
    CHECK(scrobble_ui::key(st, v, 27, false).kind == Action::Close);
}

TEST(scrobble_overlay_never_shows_a_secret) {
    remote_ui::Style style;
    scrobble_ui::State st;
    st.open = true;
    View v;
    v.lb_connected = true;
    v.lb_user = "alice";
    v.lf_own_key = true;
    v.lf_key_masked = masked("0123456789abcdef0123456789abcdef");
    int w = 0;
    std::string all;
    for (const auto& l : scrobble_ui::build(st, v, style, 120, 60, w)) all += l + "\n";
    CHECK(all.find("alice") != std::string::npos);
    CHECK(all.find("0123456789abcdef0123456789abcdef") == std::string::npos);
    // typing: dots, the end in clear
    st.row = scrobble_ui::kRowLb;
    st.editing = 1;
    st.buffer = "0123abcd-ef01-2345-6789-abcdef012345";
    all.clear();
    for (const auto& l : scrobble_ui::build(st, v, style, 120, 60, w)) all += l + "\n";
    CHECK(all.find("0123abcd") == std::string::npos && all.find("2345\xE2\x80\xA2") == std::string::npos && all.find("2345_") != std::string::npos);
    // the approval page with a QR code fits a small window too
    st = scrobble_ui::State{};
    v.lf_stage = 2;
    v.lf_auth_url = lastfm_auth_url("0123456789abcdef0123456789abcdef", "tok0123456789abcdef");
    for (int h : {12, 30, 80}) {
        const auto lines = scrobble_ui::build(st, v, style, 90, h, w);
        CHECK(static_cast<int>(lines.size()) <= h);
    }
    CHECK(scrobble_ui::row_value(v, 0).find("waiting") != std::string::npos);
}

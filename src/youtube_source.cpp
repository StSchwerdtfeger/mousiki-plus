// YouTube lookups: asks yt-dlp for the id, title and uploader of a search or a video id, for the
// online downloads.
#include "youtube_source.h"
#include <vector>
#include "path_utf8.h"
#include "process_util.h"
#include "ytdlp_options.h"
#include <sstream>

namespace mousiki {

bool valid_video_id(const std::string& id) {
    if (id.size() < 6 || id.size() > 32) return false;   // (YouTube's are 11 characters)
    for (unsigned char c : id)
        if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_' || c == '-')) return false;
    return true;
}

bool valid_track_url(const std::string& url) {
    if (url.size() > 2048 || (url.compare(0, 7, "http://") != 0 && url.compare(0, 8, "https://") != 0)) return false;
    for (unsigned char c : url)
        if (c <= 32 || c == 127) return false;   // no spaces / control characters
    return true;
}

// The options of one audio download, as the YT-DLP switches of the settings want them (ytdlp_options.h).
static std::vector<std::string> audio_download_options(const fs::path& cached) {
    std::vector<std::string> o = ytdlp_opts::ipv4_args();
    o.push_back("--no-warnings");
    for (const std::string& x : ytdlp_opts::android_args()) o.push_back(x);
    for (const std::string& x : ytdlp_opts::cookie_args()) o.push_back(x);
    o.push_back("-x");
    for (const std::string& x : ytdlp_opts::format_args()) o.push_back(x);
    for (const char* x : {"--audio-format", "opus", "--audio-quality", "0", "-o"}) o.push_back(x);
    o.push_back(ytdlp_template_literal(path_utf8(cached.parent_path() / cached.stem())) + ".%(ext)s");
    return o;
}

// One download of the best audio into <stem>.<ext>: the address goes last, after `--` (so it can never be read as an option).
static ProcResult yt_dlp_download(const std::vector<std::string>& options, const std::string& address) {
    // YouTube changes what each client gets (SABR-only streams, sign-in demands), so one fixed command does not last. The first try is the fast one
    // (fixed android client, IPv4). When it fails: 2. yt-dlp's own choice of clients (it keeps them up to date), no forced IPv4; 3. also without a
    // forced format, exactly what a plain `yt-dlp -x <url>` does. The first that works wins; when all fail, the log holds every try.
    auto without = [&](bool drop_client_args, bool drop_ipv4, bool drop_format) {
        std::vector<std::string> v;
        for (size_t i = 0; i < options.size(); ++i) {
            if (drop_client_args && options[i] == "--extractor-args" && i + 1 < options.size()) {
                ++i;
                continue;
            }
            if (drop_format && options[i] == "-f" && i + 1 < options.size()) {
                ++i;
                continue;
            }
            if (drop_ipv4 && options[i] == "-4") continue;
            v.push_back(options[i]);
        }
        return v;
    };
    std::vector<std::vector<std::string>> tries = {options};
    if (ytdlp_opts::state().retry.load()) {
        tries.push_back(without(true, true, false));
        tries.push_back(without(true, true, true));
    }
    ProcResult first;
    std::string log;
    for (size_t n = 0; n < tries.size(); ++n) {
        if (n > 0 && tries[n] == tries[n - 1]) continue;   // (a command without those options: nothing new to try)
        std::vector<std::string> argv = {"yt-dlp"};
        argv.insert(argv.end(), tries[n].begin(), tries[n].end());
        argv.push_back("--");
        argv.push_back(address);
        ProcResult r = run_capture(argv, /*merge_stderr=*/true);
        if (r.ok()) return r;
        if (n == 0) first = r;
        log += (n == 0 ? std::string() : "\n--- try " + std::to_string(n + 1) + " (yt-dlp's own clients" + (n == 2 ? ", no forced format" : "") + ") ---\n") +
            r.out;
    }
    first.out = log;
    return first;
}

// yt-dlp --print "%(title)s\t%(artist,uploader)s" "ytsearch1:QUERY"
// gives us a title before we commit to a deterministic cache filename.
static bool probe_title(const std::string& query, std::string& id, std::string& title, std::string& artist) {
    std::vector<std::string> rest = {"--no-warnings"};
    for (const std::string& x : ytdlp_opts::android_args()) rest.push_back(x);
    for (const std::string& x : ytdlp_opts::cookie_args()) rest.push_back(x);
    for (const char* x : {"--match-filters", "categories *= 'Music' & duration >= 90", "--flat-playlist", "--print", "%(id)s\t%(title)s\t%(uploader)s"})
        rest.push_back(x);
    rest.push_back("ytsearch10:" + query);
    ProcResult r = run_capture(ytdlp_opts::command(rest));
    if (!r.ok() || r.out.empty()) return false;

    // First line only (in case yt-dlp prints extra diagnostics).
    std::istringstream stream(r.out);
    std::string line;
    std::getline(stream, line);

    auto t1 = line.find('\t');
    if (t1 == std::string::npos) return false;
    auto t2 = line.find('\t', t1 + 1);

    id = line.substr(0, t1);
    if (t2 == std::string::npos) {
        title = line.substr(t1 + 1);
        artist.clear();
    } else {
        title = line.substr(t1 + 1, t2 - t1 - 1);
        artist = line.substr(t2 + 1);
    }

    if (!id.empty() && id.back() == '\r') id.pop_back();
    if (!title.empty() && title.back() == '\r') title.pop_back();
    if (!artist.empty() && artist.back() == '\r') artist.pop_back();
    return !title.empty() && !id.empty();
}

std::optional<SongResult> YoutubeSource::resolve(const std::string& query, std::string* error_out) {
    std::string id, title, artist;
    if (!probe_title(query, id, title, artist)) {
        if (error_out) *error_out = "yt-dlp couldn't find/reach a result for: " + query;
        return std::nullopt;
    }

    const std::string key = cache_.cache_key(title, id);   // (a different song with the same title has its own file)
    fs::path cached = cache_.path_for(key, "opus");
    if (cache_.is_cached(key, "opus")) {
        SongResult result{title, artist, cached, true};
        return result;
    }

    if (!valid_video_id(id)) {
        if (error_out) *error_out = "yt-dlp returned something that is no video id";
        return std::nullopt;
    }
    const std::string url = "https://www.youtube.com/watch?v=" + id;
    ProcResult r = yt_dlp_download(audio_download_options(cached), url);

    if (!cache_.is_cached(key, "opus")) {
        if (error_out) *error_out = "yt-dlp download failed:\n" + r.out;
        return std::nullopt;
    }

    cache_.record_audio_download(key, id);
    cache_.record_download("youtube", id);   // shared with yt-dlp runs outside Mousiki (history/downloaded_history.txt)
    SongResult result{title, artist, cached, false};
    return result;
}

// Writes the video id into the downloaded file (a copy of the audio with one more tag, MOUSIKI_ID: the sound is not touched), so that the
// file is recognised as this download after it was moved or renamed. A failure leaves the file as it is.
static void tag_downloaded_file(const fs::path& file, const std::string& video_id) {
    if (!valid_video_id(video_id)) return;
    const fs::path tmp = file.parent_path() / (path_utf8(file.stem()) + ".tagging" + path_utf8(file.extension()));
    std::error_code ec;
    const ProcResult r =
        run_capture({"ffmpeg", "-v", "error", "-y", "-i", path_utf8(file), "-map", "0", "-c", "copy", "-metadata", "MOUSIKI_ID=" + video_id, path_utf8(tmp)});
    if (r.exit_code == 0 && fs::exists(tmp, ec) && fs::file_size(tmp, ec) > 0) {
        fs::rename(tmp, file, ec);
        if (!ec) return;
    }
    fs::remove(tmp, ec);
}

std::optional<SongResult> YoutubeSource::resolve_by_id(const std::string& video_id, const std::string& title, const std::string& artist,
                                                       std::string* error_out) {
    if (video_id.find("://") != std::string::npos) {
        if (!valid_track_url(video_id)) {   // (http / https only, no spaces: never something yt-dlp could read as an option)
            if (error_out) *error_out = "not a track address";
            return std::nullopt;
        }
        // SoundCloud / Bandcamp: the id is the track's page URL. The audio is kept as the site delivers it (MP3, Opus,
        // AAC ...) -- no second lossy conversion -- so the cached file has whatever extension that is.
        static const char* const kExts[] = {"opus", "mp3", "m4a", "aac", "ogg", "flac", "wav", "webm"};
        auto find_cached = [&]() -> std::optional<fs::path> {
            for (const char* e : kExts)
                if (cache_.is_cached(title, e)) return cache_.path_for(title, e);
            return std::nullopt;
        };
        if (auto hit = find_cached()) return SongResult{title, artist, *hit, true};
        const fs::path stem = cache_.path_for(title, "opus");
        ProcResult r = yt_dlp_download(
            {"--no-warnings", "-x", "-f", "bestaudio/best", "-o", ytdlp_template_literal(path_utf8(stem.parent_path() / stem.stem())) + ".%(ext)s"}, video_id);
        if (auto got = find_cached()) return SongResult{title, artist, *got, false};
        if (error_out) *error_out = "yt-dlp download failed:\n" + r.out;
        return std::nullopt;
    }
    const std::string key = cache_.cache_key(title, video_id);   // (a different song with the same title has its own file)
    fs::path cached = cache_.path_for(key, "opus");
    if (cache_.is_cached(key, "opus")) {
        SongResult result{title, artist, cached, true};
        return result;
    }

    if (!valid_video_id(video_id)) {
        if (error_out) *error_out = "not a video id: " + video_id.substr(0, 40);
        return std::nullopt;
    }
    if (finder_) {   // moved out of the download folder but still in the library: that file is the download (no second copy)
        // 1. the file that carries the id in its tags (written at the download): whatever its name is now. 2. "<title> [<id>]" carries the id in the
        // name. 3. the plain title, but only for an id that was downloaded before (the history): another song of that name in the library is not played for it.
        if (const fs::path hit = finder_(std::string(), video_id); !hit.empty()) return SongResult{title, artist, hit, true};
        std::vector<std::string> stems = {CacheManager::stem_for(title + " [" + video_id + "]")};
        if (key != title) stems.insert(stems.begin(), CacheManager::stem_for(key));
        else if (cache_.in_history(video_id)) stems.push_back(CacheManager::stem_for(title));
        for (const std::string& st : stems) {
            const fs::path hit = finder_(st, std::string());
            if (!hit.empty()) return SongResult{title, artist, hit, true};
        }
    }
    const std::string url = "https://www.youtube.com/watch?v=" + video_id;
    ProcResult r = yt_dlp_download(audio_download_options(cached), url);

    if (!cache_.is_cached(key, "opus")) {
        if (error_out) *error_out = "yt-dlp download failed:\n" + r.out;
        return std::nullopt;
    }

    tag_downloaded_file(cached, video_id); // the id goes into the file: it is found again by it, whatever it is called later
    cache_.record_audio_download(key, video_id);
    cache_.record_download("youtube", video_id); // shared with yt-dlp runs outside Mousiki (history/downloaded_history.txt)
    SongResult result{title, artist, cached, false};
    return result;
}

} // namespace mousiki

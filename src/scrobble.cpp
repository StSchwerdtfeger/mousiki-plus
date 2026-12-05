// Scrobbling: the rules and the texts (scrobble.h).
#include "scrobble.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>

#include "md5.h"
#include "tiny_json.h"
#include "utf8_util.h"
#include "version.h"

namespace mousiki::scrobble {

namespace tj = tinyjson;

namespace {

std::string trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t')) ++a;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t')) --b;
    return s.substr(a, b - a);
}

// cut to at most `max` bytes without splitting a UTF-8 character
std::string cut_utf8(const std::string& s, size_t max) {
    if (s.size() <= max) return s;
    size_t n = max;
    while (n > 0 && (static_cast<unsigned char>(s[n]) & 0xC0) == 0x80) --n;
    return s.substr(0, n);
}

// a number of a file or an answer as a whole number: not a number -> 0, far out of range -> clamped (a cast of a huge double is undefined)
long long to_ll(double v) {
    if (!std::isfinite(v)) return 0;
    return static_cast<long long>(std::clamp(v, -9.0e15, 9.0e15));
}

}  // namespace

// ---- the rules ---------------------------------------------------------------------------------------------------------------------------

std::string clean_field(const std::string& s) {
    std::string t = trim(clean_tag_text(s));   // (valid UTF-8, no control characters; tabs and line breaks became blanks)
    if (t == "-") return "";
    return trim(cut_utf8(t, kFieldMax));
}

Track clean_track(const Track& t) {
    Track c = t;
    c.artist = clean_field(t.artist);
    c.title = clean_field(t.title);
    c.album = clean_field(t.album);
    c.duration = std::max(0, t.duration);
    return c;
}

bool track_eligible(const Track& t) {
    const Track c = clean_track(t);
    if (c.artist.empty() || c.title.empty()) return false;
    return c.duration == 0 || c.duration > kMinTrackSec;
}

double threshold_sec(int duration) {
    if (duration <= 0) return kMaxThresholdSec;
    return std::min(duration / 2.0, static_cast<double>(kMaxThresholdSec));
}

void Play::begin(const Track& t) {
    track_ = clean_track(t);
    active_ = track_eligible(track_);
    counted_ = false;
}

bool Play::heard(double seconds) {
    if (!active_ || counted_ || !(seconds >= 0)) return false;
    if (seconds + 1e-6 < threshold_sec(track_.duration)) return false;
    counted_ = true;
    return true;
}

// ---- files -------------------------------------------------------------------------------------------------------------------------------

std::string accounts_to_json(const Accounts& a) {
    tj::Value root = tj::Value::make_obj();
    root.set("version", tj::Value::make_num(1));
    tj::Value lf = tj::Value::make_obj();
    lf.set("enabled", tj::Value::make_bool(a.lastfm.enabled));
    lf.set("user", tj::Value::make_str(a.lastfm.user));
    lf.set("session_key", tj::Value::make_str(a.lastfm.session_key));
    lf.set("api_key", tj::Value::make_str(a.lastfm.api_key));
    lf.set("api_secret", tj::Value::make_str(a.lastfm.api_secret));
    root.set("lastfm", lf);
    tj::Value lb = tj::Value::make_obj();
    lb.set("enabled", tj::Value::make_bool(a.listenbrainz.enabled));
    lb.set("user", tj::Value::make_str(a.listenbrainz.user));
    lb.set("token", tj::Value::make_str(a.listenbrainz.token));
    root.set("listenbrainz", lb);
    root.set("now_playing", tj::Value::make_bool(a.now_playing));
    return tj::write(root);
}

Accounts accounts_from_json(const std::string& text) {
    Accounts a;
    tj::Value root;
    if (!tj::parse(text, root) || root.type != tj::Type::Object) return a;
    if (const tj::Value* lf = root.find("lastfm"); lf && lf->type == tj::Type::Object) {
        a.lastfm.enabled = tj::bool_field(*lf, "enabled", true);
        a.lastfm.user = screen_text(tj::string_field(*lf, "user"), 64);
        a.lastfm.session_key = tj::string_field(*lf, "session_key");
        a.lastfm.api_key = tj::string_field(*lf, "api_key");
        a.lastfm.api_secret = tj::string_field(*lf, "api_secret");
        // a value that could not have been written by Mousiki is not used (it goes into a request)
        if (!token_ok(a.lastfm.session_key)) a.lastfm.session_key.clear();
        if (!api_key_ok(a.lastfm.api_key) || !api_key_ok(a.lastfm.api_secret)) {
            a.lastfm.api_key.clear();
            a.lastfm.api_secret.clear();
        }
    }
    if (const tj::Value* lb = root.find("listenbrainz"); lb && lb->type == tj::Type::Object) {
        a.listenbrainz.enabled = tj::bool_field(*lb, "enabled", true);
        a.listenbrainz.user = screen_text(tj::string_field(*lb, "user"), 64);
        a.listenbrainz.token = tj::string_field(*lb, "token");
        if (!token_ok(a.listenbrainz.token)) a.listenbrainz.token.clear();
    }
    a.now_playing = tj::bool_field(root, "now_playing", true);
    return a;
}

std::string queue_to_json(const std::vector<Pending>& q) {
    tj::Value arr = tj::Value::make_arr();
    for (const Pending& p : q) {
        tj::Value o = tj::Value::make_obj();
        o.set("artist", tj::Value::make_str(p.track.artist));
        o.set("title", tj::Value::make_str(p.track.title));
        o.set("album", tj::Value::make_str(p.track.album));
        o.set("duration", tj::Value::make_num(p.track.duration));
        o.set("started_at", tj::Value::make_num(static_cast<double>(p.track.started_at)));
        o.set("lastfm", tj::Value::make_bool(p.lastfm));
        o.set("listenbrainz", tj::Value::make_bool(p.listenbrainz));
        arr.arr.push_back(std::move(o));
    }
    tj::Value root = tj::Value::make_obj();
    root.set("version", tj::Value::make_num(1));
    root.set("pending", arr);
    return tj::write(root);
}

std::vector<Pending> queue_from_json(const std::string& text) {
    std::vector<Pending> q;
    tj::Value root;
    if (!tj::parse(text, root) || root.type != tj::Type::Object) return q;
    const tj::Value* arr = root.find("pending");
    if (!arr || arr->type != tj::Type::Array) return q;
    for (const tj::Value& o : arr->arr) {
        if (o.type != tj::Type::Object) continue;
        Pending p;
        p.track.artist = tj::string_field(o, "artist");
        p.track.title = tj::string_field(o, "title");
        p.track.album = tj::string_field(o, "album");
        p.track.duration = static_cast<int>(std::clamp(to_ll(tj::number_field(o, "duration")), 0LL, 24LL * 3600));
        p.track.started_at = to_ll(tj::number_field(o, "started_at"));
        p.track = clean_track(p.track);
        p.lastfm = tj::bool_field(o, "lastfm");
        p.listenbrainz = tj::bool_field(o, "listenbrainz");
        if (p.track.artist.empty() || p.track.title.empty() || p.track.started_at <= 0) continue;
        queue_push(q, p);
    }
    return q;
}

void queue_push(std::vector<Pending>& q, const Pending& p) {
    if (!p.lastfm && !p.listenbrainz) return;
    q.push_back(p);
    if (q.size() > kQueueMax) q.erase(q.begin(), q.begin() + static_cast<std::ptrdiff_t>(q.size() - kQueueMax));
}

namespace {
bool waits_for(const Pending& p, int which) { return which == 0 ? p.lastfm : p.listenbrainz; }
void drop_empty(std::vector<Pending>& q) {
    q.erase(std::remove_if(q.begin(), q.end(), [](const Pending& p) { return !p.lastfm && !p.listenbrainz; }), q.end());
}
}  // namespace

void queue_done(std::vector<Pending>& q, int which, size_t n) {
    for (Pending& p : q) {
        if (n == 0) break;
        if (!waits_for(p, which)) continue;
        (which == 0 ? p.lastfm : p.listenbrainz) = false;
        --n;
    }
    drop_empty(q);
}

std::vector<Track> queue_batch(const std::vector<Pending>& q, int which, size_t max) {
    std::vector<Track> out;
    const size_t limit = std::max<size_t>(1, std::min(max, kBatch));
    for (const Pending& p : q) {
        if (out.size() >= limit) break;
        if (waits_for(p, which)) out.push_back(p.track);
    }
    return out;
}

size_t queue_drop_old_for_lastfm(std::vector<Pending>& q, long long now) {
    size_t n = 0;
    for (Pending& p : q)
        if (p.lastfm && now - p.track.started_at > kLastfmMaxAgeSec) {
            p.lastfm = false;
            ++n;
        }
    if (n) drop_empty(q);
    return n;
}

size_t queue_count(const std::vector<Pending>& q, int which) {
    size_t n = 0;
    for (const Pending& p : q)
        if (waits_for(p, which)) ++n;
    return n;
}

void queue_forget(std::vector<Pending>& q, int which) {
    for (Pending& p : q) (which == 0 ? p.lastfm : p.listenbrainz) = false;
    drop_empty(q);
}

// ---- Last.fm -----------------------------------------------------------------------------------------------------------------------------

std::string lastfm_signature(const Params& p, const std::string& secret) {
    Params sorted;
    for (const auto& kv : p)
        if (kv.first != "format" && kv.first != "callback") sorted.push_back(kv);
    std::stable_sort(sorted.begin(), sorted.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    std::string s;
    for (const auto& kv : sorted) s += kv.first + kv.second;
    return md5_hex(s + secret);
}

std::string url_encode(const std::string& s) {
    static const char* const hex = "0123456789ABCDEF";
    std::string out;
    out.reserve(s.size() * 3);
    for (char ch : s) {
        const unsigned char c = static_cast<unsigned char>(ch);
        if (ascii_alnum(c) || c == '-' || c == '_' || c == '.' || c == '~') out += static_cast<char>(c);
        else {
            out += '%';
            out += hex[c >> 4];
            out += hex[c & 15];
        }
    }
    return out;
}

std::string lastfm_body(const Params& p, const std::string& secret) {
    Params all = p;
    all.emplace_back("api_sig", lastfm_signature(p, secret));
    all.emplace_back("format", "json");
    std::string body;
    for (const auto& kv : all) body += (body.empty() ? "" : "&") + url_encode(kv.first) + "=" + url_encode(kv.second);
    return body;
}

Params lastfm_get_token(const std::string& api_key) { return {{"method", "auth.getToken"}, {"api_key", api_key}}; }

Params lastfm_get_session(const std::string& api_key, const std::string& token) {
    return {{"method", "auth.getSession"}, {"api_key", api_key}, {"token", token}};
}

Params lastfm_now_playing(const Track& t, const std::string& api_key, const std::string& session_key) {
    const Track c = clean_track(t);
    Params p = {{"method", "track.updateNowPlaying"}, {"artist", c.artist}, {"track", c.title}};
    if (!c.album.empty()) p.emplace_back("album", c.album);
    if (c.duration > 0) p.emplace_back("duration", std::to_string(c.duration));
    p.emplace_back("api_key", api_key);
    p.emplace_back("sk", session_key);
    return p;
}

Params lastfm_scrobble(const std::vector<Track>& tracks, const std::string& api_key, const std::string& session_key) {
    Params p = {{"method", "track.scrobble"}};
    const size_t n = std::min(tracks.size(), kBatch);
    for (size_t i = 0; i < n; ++i) {
        const Track c = clean_track(tracks[i]);
        const std::string ix = "[" + std::to_string(i) + "]";
        p.emplace_back("artist" + ix, c.artist);
        p.emplace_back("track" + ix, c.title);
        p.emplace_back("timestamp" + ix, std::to_string(c.started_at));
        if (!c.album.empty()) p.emplace_back("album" + ix, c.album);
        if (c.duration > 0) p.emplace_back("duration" + ix, std::to_string(c.duration));
    }
    p.emplace_back("api_key", api_key);
    p.emplace_back("sk", session_key);
    return p;
}

std::string lastfm_auth_url(const std::string& api_key, const std::string& token) {
    return "https://www.last.fm/api/auth/?api_key=" + url_encode(api_key) + "&token=" + url_encode(token);
}

// ---- ListenBrainz ------------------------------------------------------------------------------------------------------------------------

std::string listenbrainz_json(const std::string& listen_type, const std::vector<Track>& tracks) {
    tj::Value root = tj::Value::make_obj();
    root.set("listen_type", tj::Value::make_str(listen_type));
    tj::Value payload = tj::Value::make_arr();
    const size_t n = listen_type == "import" ? std::min(tracks.size(), kBatch) : std::min<size_t>(tracks.size(), 1);
    for (size_t i = 0; i < n; ++i) {
        const Track c = clean_track(tracks[i]);
        tj::Value listen = tj::Value::make_obj();
        if (listen_type != "playing_now") listen.set("listened_at", tj::Value::make_num(static_cast<double>(c.started_at)));
        tj::Value meta = tj::Value::make_obj();
        meta.set("artist_name", tj::Value::make_str(c.artist));
        meta.set("track_name", tj::Value::make_str(c.title));
        if (!c.album.empty()) meta.set("release_name", tj::Value::make_str(c.album));
        tj::Value info = tj::Value::make_obj();
        if (c.duration > 0) info.set("duration_ms", tj::Value::make_num(c.duration * 1000.0));
        info.set("media_player", tj::Value::make_str("Mousiki"));
        info.set("submission_client", tj::Value::make_str("Mousiki"));
        info.set("submission_client_version", tj::Value::make_str(MOUSIKI_VERSION));
        meta.set("additional_info", info);
        listen.set("track_metadata", meta);
        payload.arr.push_back(std::move(listen));
    }
    root.set("payload", payload);
    std::string out = tj::write(root);
    while (!out.empty() && (out.back() == '\n' || out.back() == ' ')) out.pop_back();
    return out;
}

// ---- answers -----------------------------------------------------------------------------------------------------------------------------

namespace {

Reply no_answer(int http) {
    Reply r;
    r.outcome = Outcome::Retry;
    r.code = http;
    r.message = http == 0 ? "no answer (network)" : "HTTP " + std::to_string(http);
    return r;
}

int int_of(const tj::Value* v) {
    if (!v) return 0;
    if (v->type == tj::Type::Number) return static_cast<int>(std::clamp(to_ll(v->num), -1000000LL, 1000000LL));
    if (v->type == tj::Type::String) {   // Last.fm writes some numbers as strings ("accepted": "1")
        long long n = 0;
        for (char c : v->str) {
            if (c < '0' || c > '9') return 0;
            n = n * 10 + (c - '0');
            if (n > 1000000) return 1000000;
        }
        return static_cast<int>(n);
    }
    return 0;
}

}  // namespace

Reply lastfm_reply(int http, const std::string& body) {
    tj::Value root;
    const bool json = tj::parse(body, root) && root.type == tj::Type::Object;
    if (!json) {
        if (http == 0 || http >= 500 || http == 429) return no_answer(http);
        Reply r;
        r.outcome = Outcome::Rejected;
        r.code = http;
        r.message = "HTTP " + std::to_string(http) + " (not an answer of Last.fm)";
        return r;
    }
    Reply r;
    if (const tj::Value* err = root.find("error")) {
        r.code = int_of(err);
        r.message = screen_text(tj::string_field(root, "message"), 160);
        if (r.message.empty()) r.message = "error " + std::to_string(r.code);
        switch (r.code) {
            case 8:    // operation failed (a problem behind the API)
            case 11:   // service offline
            case 16:   // temporarily unavailable
            case 29:   // rate limit exceeded
                r.outcome = Outcome::Retry;
                break;
            case 9: r.outcome = Outcome::AuthLost; break;    // invalid session key: the access was revoked
            case 10:   // invalid API key
            case 13:   // invalid method signature (a wrong shared secret)
            case 26:   // API key suspended
                r.outcome = Outcome::KeyRefused;
                break;
            case 14: r.outcome = Outcome::NotYet; break;     // unauthorized token: not allowed in the browser (yet)
            default: r.outcome = Outcome::Rejected; break;   // 4, 6, 15, ...: the request is wrong; sending it again does not help
        }
        return r;
    }
    if (http != 200) {
        if (http == 0 || http >= 500 || http == 429) return no_answer(http);
        r.outcome = Outcome::Rejected;
        r.code = http;
        r.message = "HTTP " + std::to_string(http);
        return r;
    }
    r.outcome = Outcome::Ok;
    r.code = 0;
    r.token = tj::string_field(root, "token");
    if (!r.token.empty() && !token_ok(r.token)) {
        r.token.clear();
        r.outcome = Outcome::Rejected;
        r.message = "an unexpected token";
    }
    if (const tj::Value* s = root.find("session"); s && s->type == tj::Type::Object) {
        r.session_key = tj::string_field(*s, "key");
        r.user = screen_text(tj::string_field(*s, "name"), 64);
        if (!token_ok(r.session_key)) {
            r.session_key.clear();
            r.outcome = Outcome::Rejected;
            r.message = "an unexpected session key";
        }
    }
    if (const tj::Value* sc = root.find("scrobbles"); sc && sc->type == tj::Type::Object) {
        if (const tj::Value* at = sc->find("@attr"); at && at->type == tj::Type::Object) {
            r.accepted = int_of(at->find("accepted"));
            r.ignored = int_of(at->find("ignored"));
        }
    }
    return r;
}

Reply listenbrainz_submit_reply(int http, const std::string& body) {
    Reply r;
    r.code = http;
    tj::Value root;
    const bool json = tj::parse(body, root) && root.type == tj::Type::Object;
    const std::string err = json ? screen_text(tj::string_field(root, "error"), 160) : std::string();
    if (http == 200) {
        r.outcome = Outcome::Ok;
        return r;
    }
    if (http == 0 || http == 429 || http >= 500) return no_answer(http);
    r.message = err.empty() ? "HTTP " + std::to_string(http) : err;
    r.outcome = http == 401 ? Outcome::AuthLost : Outcome::Rejected;
    return r;
}

Reply listenbrainz_validate_reply(int http, const std::string& body) {
    tj::Value root;
    const bool json = tj::parse(body, root) && root.type == tj::Type::Object;
    if (http == 0 || http == 429 || http >= 500 || (http == 200 && !json)) return no_answer(http);
    Reply r;
    r.code = http;
    if (http == 200 && tj::bool_field(root, "valid")) {
        r.outcome = Outcome::Ok;
        r.user = screen_text(tj::string_field(root, "user_name"), 64);
        return r;
    }
    r.outcome = Outcome::AuthLost;
    r.message = "the token is not valid";
    return r;
}

// ---- curl --------------------------------------------------------------------------------------------------------------------------------

std::string curl_quote(const std::string& s) {
    std::string out = "\"";
    for (char ch : s) {
        const unsigned char c = static_cast<unsigned char>(ch);
        switch (c) {
            case '\\': out += "\\\\"; break;
            case '"': out += "\\\""; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c >= 0x20 && c != 0x7f) out += static_cast<char>(c);   // (other control characters are left out)
        }
    }
    out += '"';
    return out;
}

namespace {
// what may stand in an address or a header here: printable ASCII without blanks (header values: blanks allowed)
bool plain_ascii(const std::string& s, bool blanks) {
    for (char ch : s) {
        const unsigned char c = static_cast<unsigned char>(ch);
        if (c < 0x20 || c >= 0x7f || (!blanks && c == ' ')) return false;
    }
    return true;
}
}  // namespace

std::string curl_config(const HttpRequest& r) {
    if (r.url.compare(0, 8, "https://") != 0 || r.url.size() <= 8 || !plain_ascii(r.url, false) || r.url.find('"') != std::string::npos) return "";
    std::string c;
    c += "url = " + curl_quote(r.url) + "\n";
    for (const std::string& h : r.headers) {
        if (!plain_ascii(h, true) || h.find(':') == std::string::npos) return "";   // (no line break can sneak a header or an option in)
        c += "header = " + curl_quote(h) + "\n";
    }
    if (!r.body.empty() || r.post) c += "data-raw = " + curl_quote(r.body) + "\n";   // (sent as it is -- data-raw: a leading @ is not a file name)
    c += "write-out = " + curl_quote("\n%{http_code}") + "\n";
    return c;
}

std::vector<std::string> curl_args() {
    return {"curl",
            "-q",   // first: no .curlrc (a config file of the user must not turn off the checks below, or add -k)
            "--silent",
            "--show-error",
            "--proto",
            "=https",   // https only, no other protocol
            "--max-redirs",
            "0",   // (no -L: a redirect is not followed anyway)
            "--connect-timeout",
            "10",
            "--max-time",
            "30",
            "--max-filesize",
            std::to_string(kReplyMax),
            "--user-agent",
            std::string("Mousiki/") + MOUSIKI_VERSION,
            "--config",
            "-"};   // the request (and its secrets) from stdin
}

HttpResult curl_result(int exit_code, const std::string& out) {
    HttpResult r;
    r.curl_exit = exit_code;
    const size_t nl = out.rfind('\n');
    if (nl == std::string::npos) return r;   // (no status line: curl did not get to the end)
    const std::string code = out.substr(nl + 1);
    if (code.size() != 3 || !std::all_of(code.begin(), code.end(), [](char c) { return c >= '0' && c <= '9'; })) return r;
    r.body = out.substr(0, nl);
    const int status = std::stoi(code);
    r.http = exit_code == 0 && status >= 100 && status <= 599 ? status : 0;   // (curl failed, or no HTTP status: not an answer)
    if (r.http == 0) r.body.clear();
    return r;
}

// ---- small checks ------------------------------------------------------------------------------------------------------------------------

std::string screen_text(const std::string& s, size_t max) {
    const std::string v = utf8_repair(s);
    std::string out;
    for (size_t i = 0; i < v.size();) {
        const unsigned char c = static_cast<unsigned char>(v[i]);
        if (c < 0x80) {
            if (c >= 0x20 && c != 0x7f) out += static_cast<char>(c);
            else if (c == '\n' || c == '\t' || c == '\r') out += ' ';
            ++i;
            continue;
        }
        size_t len = utf8_valid_seq_len(v, i);
        if (len == 0) len = 1;
        const bool c1 = c == 0xC2 && i + 1 < v.size() && static_cast<unsigned char>(v[i + 1]) < 0xA0;   // U+0080 .. U+009F
        if (!c1) out.append(v, i, len);
        i += len;
    }
    return trim(cut_utf8(out, max));
}

std::string token_trim(const std::string& pasted) {
    size_t a = 0, b = pasted.size();
    auto junk = [](char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '"' || c == '\''; };
    while (a < b && junk(pasted[a])) ++a;
    while (b > a && junk(pasted[b - 1])) --b;
    return pasted.substr(a, b - a);
}

bool token_ok(const std::string& token) {
    if (token.size() < 8 || token.size() > 128) return false;
    return std::all_of(token.begin(), token.end(), [](char c) { return ascii_alnum(static_cast<unsigned char>(c)) || c == '-' || c == '_'; });
}

bool api_key_ok(const std::string& key) {
    return key.size() == 32 &&
        std::all_of(key.begin(), key.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'); });
}

std::string masked(const std::string& secret) {
    if (secret.empty()) return "";
    const size_t show = secret.size() > 8 ? 4 : 0;
    std::string out;
    for (size_t i = 0; i < std::min<size_t>(secret.size() - show, 8); ++i) out += "\xE2\x80\xA2";   // •
    return out + secret.substr(secret.size() - show);
}

}  // namespace mousiki::scrobble

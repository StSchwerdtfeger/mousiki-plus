// Scrobbling to Last.fm and ListenBrainz: the rules and the texts, with no network and no threads (the part that sends is
// scrobble_service.h, the overlay is scrobble_overlay.h). Everything here is plain text work, so all of it is unit tested
// (tests/test_scrobble.cpp).
//
// When a play counts (the rule of Last.fm, which ListenBrainz follows): the track is longer than 30 seconds, and half of it or
// 4 minutes -- whichever comes first -- were really heard (pause time and the gap between two tracks never count; the player's
// listening history measures it). A track without an artist or a title tag is not sent.
//
// Safety (THREAT_MODEL.md, "Scrobbling"): the texts built here go to curl through its stdin (curl_config()), never through the
// argument list; every value is quoted so a line break in a tag cannot start a new curl option; what a server answers is only
// shown after screen_text() took out everything that is not printable (no terminal escape can come back from a server).
#pragma once
#include <string>
#include <utility>
#include <vector>

namespace mousiki::scrobble {

constexpr int kMinTrackSec = 30;          // shorter tracks are never scrobbled
constexpr int kMaxThresholdSec = 240;     // 4 minutes heard always count
constexpr size_t kQueueMax = 3000;        // scrobbles kept while a service cannot be reached (the oldest go first)
constexpr size_t kBatch = 50;             // scrobbles per request (Last.fm takes at most 50)
constexpr size_t kFieldMax = 512;         // bytes kept of an artist / title / album
constexpr size_t kReplyMax = size_t{256} * 1024;  // bytes read of an answer (a bigger one is cut off and fails to parse)

struct Track {
    std::string artist, title, album;
    int duration = 0;          // seconds; 0 = not known
    long long started_at = 0;  // unix seconds (UTC): when the play began
};

// A tag as it is sent: control characters out, white space at both ends out, at most kFieldMax bytes (cut on a UTF-8 boundary).
// "-" (the player's "no tag") becomes "".
std::string clean_field(const std::string& s);
// The track with every field cleaned.
Track clean_track(const Track& t);
// Can this play be scrobbled at all: artist and title known, and the track longer than 30 seconds (or of unknown length)?
bool track_eligible(const Track& t);
// The seconds that have to be heard: half the track, at most 4 minutes (length unknown: 4 minutes).
double threshold_sec(int duration);

// One play. begin() with the track (a track that cannot be scrobbled makes heard() always false); heard() with the seconds heard so
// far: true exactly once, at the moment the play counts.
class Play {
public:
    void begin(const Track& t);
    void clear() { active_ = false; }
    bool heard(double seconds);
    bool active() const { return active_; }
    const Track& track() const { return track_; }

private:
    Track track_;
    bool active_ = false;
    bool counted_ = false;
};

// ---- what is kept on the disk ----------------------------------------------------------------------------------------------------

// The accounts (scrobble.json in the config folder, readable by its owner only). Holds the secrets: never in config.txt, never in a
// log, never sent anywhere but to the service it belongs to.
struct Accounts {
    struct LastFm {
        bool enabled = true;        // scrobble while connected (the overlay's ON / OFF)
        std::string user;           // the account's name as Last.fm reported it
        std::string session_key;    // empty: not connected
        std::string api_key;        // an API key of one's own (empty: the one built in)
        std::string api_secret;
    } lastfm;
    struct ListenBrainz {
        bool enabled = true;
        std::string user;
        std::string token;          // empty: not connected
    } listenbrainz;
    bool now_playing = true;        // also say what is playing right now (not stored as a listen by either service)
};
std::string accounts_to_json(const Accounts& a);
Accounts accounts_from_json(const std::string& text);   // a damaged file: nothing connected

// A scrobble waiting to be sent, and to which services.
struct Pending {
    Track track;
    bool lastfm = false;
    bool listenbrainz = false;
};
std::string queue_to_json(const std::vector<Pending>& q);
std::vector<Pending> queue_from_json(const std::string& text);   // entries that are damaged or for no service are left out
// Appends `p` (nothing when it is for no service); beyond kQueueMax the oldest entries go.
void queue_push(std::vector<Pending>& q, const Pending& p);
// Takes `which` (0 Last.fm, 1 ListenBrainz) off the first `n` entries that are waiting for it, and drops entries waiting for nothing.
void queue_done(std::vector<Pending>& q, int which, size_t n);
// The first (at most `max`, at most kBatch) tracks waiting for `which`, oldest first.
std::vector<Track> queue_batch(const std::vector<Pending>& q, int which, size_t max = kBatch);
// Takes Last.fm off the entries that began more than kLastfmMaxAgeSec before `now` (Last.fm ignores them); returns how many.
size_t queue_drop_old_for_lastfm(std::vector<Pending>& q, long long now);
constexpr long long kLastfmMaxAgeSec = 14LL * 24 * 3600;   // Last.fm takes scrobbles up to 14 days old
size_t queue_count(const std::vector<Pending>& q, int which);
// Takes `which` off every entry (a service that was disconnected: its waiting scrobbles are not sent to a later account).
void queue_forget(std::vector<Pending>& q, int which);

// ---- Last.fm (https://www.last.fm/api) ---------------------------------------------------------------------------------------------

constexpr const char* kLastfmApi = "https://ws.audioscrobbler.com/2.0/";
using Params = std::vector<std::pair<std::string, std::string>>;

// api_sig: every parameter but format and callback, sorted by name, name + value one after the other, the secret at the end, MD5.
std::string lastfm_signature(const Params& p, const std::string& secret);
// a value for application/x-www-form-urlencoded (RFC 3986 unreserved characters stay, everything else %XX)
std::string url_encode(const std::string& s);
// The body of a request: the parameters, api_sig and format=json, URL-encoded.
std::string lastfm_body(const Params& p, const std::string& secret);
Params lastfm_get_token(const std::string& api_key);
Params lastfm_get_session(const std::string& api_key, const std::string& token);
Params lastfm_now_playing(const Track& t, const std::string& api_key, const std::string& session_key);
Params lastfm_scrobble(const std::vector<Track>& tracks, const std::string& api_key, const std::string& session_key);
// The page where the user lets Mousiki scrobble to the account (opened in the browser).
std::string lastfm_auth_url(const std::string& api_key, const std::string& token);

// ---- ListenBrainz (https://listenbrainz.readthedocs.io) -------------------------------------------------------------------------------

constexpr const char* kListenBrainzSubmit = "https://api.listenbrainz.org/1/submit-listens";
constexpr const char* kListenBrainzValidate = "https://api.listenbrainz.org/1/validate-token";
// The JSON of a submit-listens request: "playing_now" (one track, no time), "single" (one track) or "import" (several).
std::string listenbrainz_json(const std::string& listen_type, const std::vector<Track>& tracks);

// ---- answers -------------------------------------------------------------------------------------------------------------------------

enum class Outcome {
    Ok,        // done
    Retry,     // the service or the network is down for now: the same request again later
    AuthLost,  // the access is gone (revoked on the site, a wrong token): stop sending, the user connects again
    Rejected,  // the request itself was refused: not sent again
    NotYet,    // auth.getSession: the user has not allowed it in the browser yet
    KeyRefused,  // Last.fm refused the program's API key itself (invalid 10, suspended 26, wrong secret 13): nothing can be sent with it,
                 // the waiting scrobbles are kept until the key is changed
};
struct Reply {
    Outcome outcome = Outcome::Retry;
    int code = 0;          // Last.fm's error number, or the HTTP status
    std::string message;   // for the screen (already screen_text())
    int accepted = 0, ignored = 0;   // track.scrobble
    std::string token;               // auth.getToken
    std::string session_key, user;   // auth.getSession / validate-token
};
// `http`: the HTTP status (0: no answer at all -- the network, a time-out, curl missing).
Reply lastfm_reply(int http, const std::string& body);
Reply listenbrainz_submit_reply(int http, const std::string& body);
Reply listenbrainz_validate_reply(int http, const std::string& body);

// ---- the HTTP request, through curl ---------------------------------------------------------------------------------------------------

struct HttpRequest {
    std::string url;                    // https:// only
    std::vector<std::string> headers;   // "Name: value"
    std::string body;                   // POST when not empty (or `post`)
    bool post = false;
};
struct HttpResult {
    int http = 0;          // 0: no answer
    int curl_exit = -1;    // curl's exit code (-1: curl could not be started)
    std::string body;
};
// A value as a quoted string of a curl config file: \ and " escaped, line breaks as \n / \r / \t, other control characters left out.
std::string curl_quote(const std::string& s);
// The curl config (read from stdin with -K -) for the request: the address, the headers, the body and what curl prints at the end.
// Empty when the address is not https:// or holds a character that does not belong in one.
std::string curl_config(const HttpRequest& r);
// The arguments: the safe settings are here, on the command line, where no config can turn them off (-q: no .curlrc; https only; no
// redirects followed; time and size limits); the request itself comes on stdin.
std::vector<std::string> curl_args();
// Splits what curl printed into the body and the HTTP status (curl_config() asks for the status on a line of its own at the end).
HttpResult curl_result(int exit_code, const std::string& out);

// ---- small checks ----------------------------------------------------------------------------------------------------------------------

// What a server sent, for the screen: printable characters only (no escape sequences, no line breaks), at most `max` bytes.
std::string screen_text(const std::string& s, size_t max);
// A ListenBrainz user token as it is pasted (white space and quotes around it are taken off): letters, digits, '-' and '_', 8 .. 128 of
// them. Anything else is refused before it is sent (it goes into a header).
bool token_ok(const std::string& token);
std::string token_trim(const std::string& pasted);
// A Last.fm API key or secret: 32 hex digits.
bool api_key_ok(const std::string& key);
// For the screen: the last four characters, the rest as dots ("••••3f9a").
std::string masked(const std::string& secret);

}  // namespace mousiki::scrobble

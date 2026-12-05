// Scrobbling, the part that sends (the rules and texts: scrobble.h; the overlay: scrobble_overlay.h). One Scrobbler for the process
// (scrobbler()); the music player tells it when a play begins and how much of it was heard, the overlay connects and disconnects the
// accounts. All network work happens on one worker thread (a task of background_tasks(), task_owner.h), one request at a time.
//
// The safety rules (THREAT_MODEL.md, "Scrobbling"):
//   * nothing is sent before the user connects an account (both are off by default); only artist, title, album, length and the time a
//     play began are sent, and only to the service of the account;
//   * no password is ever asked for or kept: Last.fm is allowed in the browser (the user logs in on last.fm, Mousiki gets a session
//     key), ListenBrainz takes the user token from its settings page;
//   * the session key / token live in scrobble.json in the config folder (owner-only, written atomically), never in config.txt, never
//     in the console log, never in a program's argument list (curl reads them from stdin), and they are shown masked;
//   * https only, the certificate always checked (curl's defaults; -q so no .curlrc can change them), no redirect followed, time
//     and size limits; an answer is parsed defensively and only printable text of it reaches the screen;
//   * disconnecting deletes the key / token from the file at once (the overlay also says where to revoke it on the site);
//   * the command line, the remote app and the settings file cannot reach any of it.
#pragma once
#include <condition_variable>
#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "scrobble.h"

namespace mousiki {
class TaskOwner;
class StopToken;
}

namespace mousiki::scrobble {

// The application's Last.fm API key and secret, when a build puts one in (cmake -DMOUSIKI_LASTFM_API_KEY=... -DMOUSIKI_LASTFM_API_SECRET=...,
// see CONTRIBUTING.md). Empty: the user enters a key of their own in the overlay (https://www.last.fm/api/account/create; creating one
// now needs a Last.fm Pro subscription).
std::string builtin_api_key();
std::string builtin_api_secret();

// What the overlay shows.
struct View {
    // Last.fm
    bool lf_connected = false, lf_enabled = true, lf_lost = false;
    std::string lf_user;
    int lf_stage = 0;          // 0 idle, 1 asking for a token, 2 waiting for the approval in the browser
    std::string lf_auth_url;   // stage 2: the page to approve on
    std::string lf_note;       // the last thing that happened (an error, "connected", ...)
    bool lf_has_key = false;   // an API key is there (built in or one's own)
    bool lf_key_refused = false;   // Last.fm refused that key (invalid, suspended, wrong secret)
    bool lf_own_key = false;
    std::string lf_key_masked;
    size_t lf_pending = 0;
    // ListenBrainz
    bool lb_connected = false, lb_enabled = true, lb_lost = false, lb_checking = false;
    std::string lb_user, lb_note;
    size_t lb_pending = 0;
    bool now_playing = true;
    bool curl_missing = false;
};

class Scrobbler {
public:
    using Transport = std::function<HttpResult(const HttpRequest&)>;
    // `dir`: where scrobble.json and scrobble_queue.json are; `send`: the HTTP request (curl, or a fake one in the tests).
    Scrobbler(std::filesystem::path dir, Transport send);
    ~Scrobbler();
    Scrobbler(const Scrobbler&) = delete;
    Scrobbler& operator=(const Scrobbler&) = delete;

    // Starts the worker on `owner` (once; nothing happens while no account is connected).
    void start(TaskOwner& owner);
    // Runs the worker's loop until the token says stop (start() does this on a thread; the tests call step() instead).
    void run(const StopToken& stop);
    // One round of the worker: at most one request. false when there was nothing to do. `now`: unix seconds (the tests pass their own).
    bool step(long long now);

    // ---- the music player (main thread) ----
    void play_begin(const Track& t);   // a play begins: now playing (if on), and the counting starts
    void play_heard(double seconds);   // seconds heard of it so far: queues the scrobble once it counts
    void play_end();

    // ---- the overlay (main thread) ----
    View view() const;
    void lastfm_connect();      // asks Last.fm for a token, then waits for the approval in the browser
    void lastfm_cancel();
    void listenbrainz_connect(const std::string& token);   // checks the token, then keeps it
    void disconnect(int which);                             // 0 Last.fm, 1 ListenBrainz: deletes the key / token from the file at once
    void set_enabled(int which, bool on);
    void set_now_playing(bool on);
    bool set_own_key(const std::string& key, const std::string& secret); // false: not 32 hex digits each (disconnects Last.fm: another key, another session)
    void clear_own_key();
    // The approval page to open in the browser, once (the main thread opens it: open_url()).
    std::string take_open_url();
    // The overlay's last message about the worker ("connected as ...", an error), once.
    std::string take_note();

    // for the tests
    std::vector<Pending> queue() const;
    Accounts accounts() const;

private:
    struct Job;
    bool pick_job(long long now, Job& job);
    void finish_job(const Job& job, const HttpResult& res, long long now);
    void save_accounts_locked(); // mu_ held
    void save_queue_locked();
    std::string api_key_locked() const;
    std::string api_secret_locked() const;

    const std::filesystem::path dir_;
    Transport send_;
    mutable std::mutex mu_;
    std::condition_variable cv_;
    bool started_ = false;
    Accounts acc_;
    std::vector<Pending> queue_;
    Play play_;
    // Last.fm connecting
    int lf_stage_ = 0;
    std::string lf_token_;
    long long lf_token_at_ = 0, lf_next_poll_ = 0;
    std::string open_url_, note_;
    std::string lf_note_, lb_note_;
    bool lf_lost_ = false, lb_lost_ = false;
    bool lf_key_refused_ = false;   // Last.fm refused the API key itself: nothing goes to Last.fm until the key changes
    // ListenBrainz connecting
    std::string lb_candidate_;
    // now playing (sent once, never again)
    bool np_lastfm_ = false, np_listenbrainz_ = false;
    Track np_track_;
    // the worker's pace
    long long next_request_ = 0;
    long long lf_retry_at_ = 0, lb_retry_at_ = 0;
    int lf_failures_ = 0, lb_failures_ = 0;
    // A refused batch is not dropped: the next batches are half as big, down to one scrobble, so only the one the service does not
    // take is dropped and the others go through (a request that goes through doubles the size again). batch_limit_ is the size of the
    // next batch; refused_singles_ counts single scrobbles refused in a row: at most two are dropped, from the third on the refusal is
    // taken to be about the service, not the scrobble -- kept and tried again later, until a request goes through.
    size_t batch_limit_[2] = {kBatch, kBatch};
    int refused_singles_[2] = {0, 0};
    bool queue_dirty_ = false;
    bool curl_missing_ = false;
};

// The process' Scrobbler (the config folder, curl). Created on first use; start() is called by the music player.
Scrobbler& scrobbler();
// The request through curl (curl_config() on stdin, curl_args()): what scrobbler() sends with.
HttpResult curl_send(const HttpRequest& r);
// How long to wait after `failures` failed attempts in a row: 30 s, 60 s, 2 min, ... at most 30 minutes.
long long backoff_sec(int failures);

} // namespace mousiki::scrobble

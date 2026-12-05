// Scrobbling, the part that sends (scrobble_service.h).
#include "scrobble_service.h"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <fstream>
#include <initializer_list>
#include <sstream>
#include <system_error>

#include "app_dirs.h"
#include "console_log.h"
#include "process_util.h"
#include "settings.h"   // write_text_atomic()
#include "task_owner.h"

#ifndef MOUSIKI_LASTFM_API_KEY
#define MOUSIKI_LASTFM_API_KEY ""
#endif
#ifndef MOUSIKI_LASTFM_API_SECRET
#define MOUSIKI_LASTFM_API_SECRET ""
#endif

namespace mousiki::scrobble {

namespace fs = std::filesystem;

namespace {

constexpr const char* kAccountsFile = "scrobble.json";
constexpr const char* kQueueFile = "scrobble_queue.json";
constexpr long long kPollSec = 5;              // auth.getSession while the user approves in the browser
constexpr long long kApproveWindowSec = 15LL * 60;

std::string read_file(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return "";
    std::ostringstream ss;
    ss << in.rdbuf();
    std::string s = ss.str();
    if (s.size() > size_t{4} * 1024 * 1024) s.clear();   // (not a file Mousiki wrote)
    return s;
}

// One writer per file: the generation keeps an older text from being written after a newer one.
struct FileWriter {
    std::mutex mu;
    unsigned long long written = 0;
    void write(const fs::path& p, const std::string& text, unsigned long long gen) {
        std::lock_guard<std::mutex> lk(mu);
        if (gen <= written) return;
        written = gen;
        std::error_code ec;
        fs::create_directories(p.parent_path(), ec);
        if (!write_text_atomic(p, text, /*binary=*/true)) ConsoleLog::instance().log_basic("scrobbling: could not write " + p.filename().string());
    }
};

void log_line(const std::string& s) { ConsoleLog::instance().log_basic("scrobbling: " + s); }   // (never a key, a token or a body)

const char* service_name(int which) { return which == 0 ? "Last.fm" : "ListenBrainz"; }

}  // namespace

std::string builtin_api_key() {
    const std::string k = MOUSIKI_LASTFM_API_KEY;
    return api_key_ok(k) ? k : std::string();
}
std::string builtin_api_secret() {
    const std::string k = MOUSIKI_LASTFM_API_SECRET;
    return api_key_ok(k) ? k : std::string();
}

long long backoff_sec(int failures) {
    if (failures <= 0) return 0;
    long long s = 30;
    for (int i = 1; i < failures && s < 1800; ++i) s *= 2;
    return std::min(s, 1800LL);
}

HttpResult curl_send(const HttpRequest& r) {
    const std::string config = curl_config(r);
    if (config.empty()) {
        HttpResult bad;
        bad.curl_exit = -2;
        return bad;
    }
    const ProcResult pr = run_capture_input(curl_args(), config, kReplyMax + 16);
    return curl_result(pr.exit_code, pr.out);
}

// ---- the jobs of the worker ----------------------------------------------------------------------------------------------------------

struct Scrobbler::Job {
    enum Kind { None, LfToken, LfSession, LbValidate, LfNowPlaying, LbNowPlaying, LfScrobble, LbScrobble } kind = None;
    HttpRequest req;
    size_t count = 0;        // scrobbles in the request
    std::string credential;  // the session key / token / candidate the request was made with (to see whether it still holds afterwards)
};

Scrobbler::Scrobbler(fs::path dir, Transport send) : dir_(std::move(dir)), send_(std::move(send)) {
    acc_ = accounts_from_json(read_file(dir_ / kAccountsFile));
    queue_ = queue_from_json(read_file(dir_ / kQueueFile));
}

Scrobbler::~Scrobbler() = default;

// ---- files ---------------------------------------------------------------------------------------------------------------------------

void Scrobbler::save_accounts_locked() {
    // (mu_ held) written right here: the accounts change only on a user's action or a connect, and a disconnect must have the key off
    // the disk before anything else happens. (A small file: the flush takes milliseconds.)
    const std::string text = accounts_to_json(acc_);
    static FileWriter* w = new FileWriter();   // (one process-wide writer per file name is enough: one Scrobbler per folder)
    static unsigned long long gen = 0;
    w->write(dir_ / kAccountsFile, text, ++gen);
}

void Scrobbler::save_queue_locked() {
    const std::string text = queue_to_json(queue_);
    static FileWriter* w = new FileWriter();
    static unsigned long long gen = 0;
    w->write(dir_ / kQueueFile, text, ++gen);
    queue_dirty_ = false;
}

std::string Scrobbler::api_key_locked() const { return api_key_ok(acc_.lastfm.api_key) ? acc_.lastfm.api_key : builtin_api_key(); }
std::string Scrobbler::api_secret_locked() const { return api_key_ok(acc_.lastfm.api_key) ? acc_.lastfm.api_secret : builtin_api_secret(); }

// ---- the worker ----------------------------------------------------------------------------------------------------------------------

void Scrobbler::start(TaskOwner& owner) {
    {
        std::lock_guard<std::mutex> lk(mu_);
        if (started_) return;
        started_ = true;
    }
    owner.spawn("scrobbling", [this](const StopToken& stop) { run(stop); });
}

void Scrobbler::run(const StopToken& stop) {
    while (!stop.stop_requested()) {
        const long long now = static_cast<long long>(std::time(nullptr));
        if (step(now)) continue;
        std::unique_lock<std::mutex> lk(mu_);
        if (queue_dirty_) {
            save_queue_locked();
            continue;
        }
        cv_.wait_for(lk, std::chrono::milliseconds(500));   // (woken by new work; the stop is looked at twice a second)
    }
    std::lock_guard<std::mutex> lk(mu_);
    if (queue_dirty_) save_queue_locked();
}

bool Scrobbler::pick_job(long long now, Job& job) {
    if (now < next_request_) return false;
    const bool lf_on = !acc_.lastfm.session_key.empty() && acc_.lastfm.enabled;
    const bool lb_on = !acc_.listenbrainz.token.empty() && acc_.listenbrainz.enabled;
    const std::string key = api_key_locked(), secret = api_secret_locked();
    auto lastfm = [&](const Params& p) {
        job.req.url = kLastfmApi;
        job.req.headers = {"Content-Type: application/x-www-form-urlencoded"};
        job.req.body = lastfm_body(p, secret);
        job.req.post = true;
    };
    auto listenbrainz = [&](const std::string& json) {
        job.req.url = kListenBrainzSubmit;
        job.req.headers = {"Authorization: Token " + acc_.listenbrainz.token, "Content-Type: application/json"};
        job.req.body = json;
        job.req.post = true;
        job.credential = acc_.listenbrainz.token;
    };
    if (lf_stage_ == 1) {
        if (key.empty() || secret.empty()) {
            lf_stage_ = 0;
            lf_note_ = "no Last.fm API key: enter one of your own (row LAST.FM API KEY)";
            return false;
        }
        job.kind = Job::LfToken;
        lastfm(lastfm_get_token(key));
        return true;
    }
    if (lf_stage_ == 2 && now >= lf_next_poll_) {
        if (now - lf_token_at_ > kApproveWindowSec) {
            lf_stage_ = 0;
            lf_token_.clear();
            lf_note_ = "not approved within 15 minutes: [ENTER] to try again";
            note_ = "Last.fm: " + lf_note_;
            return false;
        }
        job.kind = Job::LfSession;
        job.credential = lf_token_;
        lastfm(lastfm_get_session(key, lf_token_));
        return true;
    }
    if (!lb_candidate_.empty()) {
        job.kind = Job::LbValidate;
        job.credential = lb_candidate_;
        job.req.url = kListenBrainzValidate;
        job.req.headers = {"Authorization: Token " + lb_candidate_};
        job.req.post = false;
        return true;
    }
    if (np_lastfm_) {
        np_lastfm_ = false;
        if (lf_on && acc_.now_playing && !key.empty()) {
            job.kind = Job::LfNowPlaying;
            job.credential = acc_.lastfm.session_key;
            lastfm(lastfm_now_playing(np_track_, key, acc_.lastfm.session_key));
            return true;
        }
    }
    if (np_listenbrainz_) {
        np_listenbrainz_ = false;
        if (lb_on && acc_.now_playing) {
            job.kind = Job::LbNowPlaying;
            listenbrainz(listenbrainz_json("playing_now", {np_track_}));
            return true;
        }
    }
    if (lf_on && !key.empty() && !lf_key_refused_ && now >= lf_retry_at_) {
        // Last.fm ignores scrobbles older than 14 days: they are taken off its list here, and the overlay says so
        if (const size_t old = queue_drop_old_for_lastfm(queue_, now)) {
            queue_dirty_ = true;
            lf_note_ = std::to_string(old) + (old == 1 ? " scrobble was" : " scrobbles were") + " older than 14 days: Last.fm does not take them (not sent)";
            log_line("Last.fm: " + std::to_string(old) + " scrobble(s) older than 14 days left out");
        }
        const std::vector<Track> batch = queue_batch(queue_, 0, batch_limit_[0]);
        if (!batch.empty()) {
            job.kind = Job::LfScrobble;
            job.count = batch.size();
            job.credential = acc_.lastfm.session_key;
            lastfm(lastfm_scrobble(batch, key, acc_.lastfm.session_key));
            return true;
        }
    }
    if (lb_on && now >= lb_retry_at_) {
        const std::vector<Track> batch = queue_batch(queue_, 1, batch_limit_[1]);
        if (!batch.empty()) {
            job.kind = Job::LbScrobble;
            job.count = batch.size();
            listenbrainz(listenbrainz_json(batch.size() == 1 ? "single" : "import", batch));
            return true;
        }
    }
    return false;
}

bool Scrobbler::step(long long now) {
    Job job;
    {
        std::lock_guard<std::mutex> lk(mu_);
        if (!pick_job(now, job)) return false;
        next_request_ = now + 1;   // (at most one request a second, as ListenBrainz asks)
    }
    const HttpResult res = send_ ? send_(job.req) : HttpResult{};
    // the job's request held the secrets: gone before anything else happens
    std::fill(job.req.body.begin(), job.req.body.end(), '\0');
    for (std::string& h : job.req.headers) std::fill(h.begin(), h.end(), '\0');
    std::lock_guard<std::mutex> lk(mu_);
    finish_job(job, res, now);
    if (queue_dirty_) save_queue_locked();
    return true;
}

void Scrobbler::finish_job(const Job& job, const HttpResult& res, long long now) {
    curl_missing_ = res.curl_exit == -1;
    const bool lastfm_job = job.kind == Job::LfToken || job.kind == Job::LfSession || job.kind == Job::LfNowPlaying || job.kind == Job::LfScrobble;
    Reply r = lastfm_job              ? lastfm_reply(res.http, res.body)
        : job.kind == Job::LbValidate ? listenbrainz_validate_reply(res.http, res.body)
                                      : listenbrainz_submit_reply(res.http, res.body);
    if (curl_missing_) r.message = "curl is not installed (it sends the scrobbles)";
    else if (res.curl_exit == -2) {   // (curl_config() refused it: the same request can never go out, so it is not tried again)
        r.outcome = Outcome::Rejected;
        r.message = "not sent: the request held a character that does not belong in it";
    } else if (res.http == 0 && res.curl_exit > 0) r.message = "no answer (network, curl error " + std::to_string(res.curl_exit) + ")";
    // a server that repeats a secret in its message: it never reaches the screen or the log
    for (const std::string* secret :
         std::initializer_list<const std::string*>{&job.credential, &acc_.lastfm.session_key, &acc_.listenbrainz.token, &acc_.lastfm.api_secret, &lf_token_}) {
        if (secret->size() < 8) continue;
        for (size_t at = r.message.find(*secret); at != std::string::npos; at = r.message.find(*secret, at)) r.message.replace(at, secret->size(), "***");
    }
    switch (job.kind) {
        case Job::LfToken:
            if (lf_stage_ != 1) return;   // (cancelled meanwhile)
            if (r.outcome == Outcome::Ok && !r.token.empty()) {
                lf_token_ = r.token;
                lf_token_at_ = now;
                lf_next_poll_ = now + kPollSec;
                lf_stage_ = 2;
                open_url_ = lastfm_auth_url(api_key_locked(), lf_token_);
                lf_note_ = "allow Mousiki on the Last.fm page in your browser";
            } else {
                lf_stage_ = 0;
                lf_note_ = "could not connect: " + r.message;
            }
            log_line("Last.fm connect, step 1: " + std::string(r.outcome == Outcome::Ok ? "ok" : r.message));
            return;
        case Job::LfSession:
            if (lf_stage_ != 2 || job.credential != lf_token_) return;
            if (r.outcome == Outcome::Ok && !r.session_key.empty()) {
                acc_.lastfm.session_key = r.session_key;
                lf_key_refused_ = false;
                batch_limit_[0] = kBatch;
                acc_.lastfm.user = r.user;
                acc_.lastfm.enabled = true;
                lf_stage_ = 0;
                lf_lost_ = false;
                lf_token_.clear();
                lf_failures_ = 0;
                lf_retry_at_ = 0;
                save_accounts_locked();
                lf_note_ = "connected" + (r.user.empty() ? std::string() : " as " + r.user);
                note_ = "Last.fm: " + lf_note_;
                log_line("Last.fm connected");
            } else if (r.outcome == Outcome::NotYet || r.outcome == Outcome::Retry) {
                lf_next_poll_ = now + (r.outcome == Outcome::NotYet ? kPollSec : 15);
            } else {
                lf_stage_ = 0;
                lf_token_.clear();
                lf_note_ = r.code == 15 ? "the approval took too long: [ENTER] to try again" : "could not connect: " + r.message;
                note_ = "Last.fm: " + lf_note_;
                log_line("Last.fm connect failed: " + r.message);
            }
            return;
        case Job::LbValidate:
            if (job.credential != lb_candidate_) return;   // (cancelled or replaced meanwhile)
            lb_candidate_.clear();
            if (r.outcome == Outcome::Ok) {
                acc_.listenbrainz.token = job.credential;
                acc_.listenbrainz.user = r.user;
                acc_.listenbrainz.enabled = true;
                lb_lost_ = false;
                lb_failures_ = 0;
                lb_retry_at_ = 0;
                save_accounts_locked();
                lb_note_ = "connected" + (r.user.empty() ? std::string() : " as " + r.user);
                log_line("ListenBrainz connected");
            } else {
                lb_note_ = r.outcome == Outcome::AuthLost ? "ListenBrainz says the token is not valid" : "could not check the token: " + r.message;
                log_line("ListenBrainz connect failed: " + r.message);
            }
            note_ = "ListenBrainz: " + lb_note_;
            return;
        default: break;
    }
    // now playing and the scrobbles
    const int which = (job.kind == Job::LfNowPlaying || job.kind == Job::LfScrobble) ? 0 : 1;
    const bool scrobbles = job.kind == Job::LfScrobble || job.kind == Job::LbScrobble;
    const std::string& current = which == 0 ? acc_.lastfm.session_key : acc_.listenbrainz.token;
    if (job.credential != current) return;   // (disconnected or connected anew meanwhile: the answer is about the old access)
    int& failures = which == 0 ? lf_failures_ : lb_failures_;
    long long& retry_at = which == 0 ? lf_retry_at_ : lb_retry_at_;
    std::string& note = which == 0 ? lf_note_ : lb_note_;
    switch (r.outcome) {
        case Outcome::Ok:
            failures = 0;
            if (scrobbles) {
                refused_singles_[which] = 0;
                batch_limit_[which] = std::min(kBatch, batch_limit_[which] * 2);   // (back to full batches step by step after a split)
                queue_done(queue_, which, job.count);
                queue_dirty_ = true;
                note = std::to_string(job.count) + (job.count == 1 ? " scrobble sent" : " scrobbles sent") +
                    (r.ignored > 0 ? " (" + std::to_string(r.ignored) + " ignored by Last.fm)" : std::string());
            }
            return;
        case Outcome::AuthLost:
            // the access is gone (revoked on the site): the useless key goes; the waiting scrobbles stay for a new connection
            (which == 0 ? lf_lost_ : lb_lost_) = true;
            if (which == 0) acc_.lastfm.session_key.clear();
            else acc_.listenbrainz.token.clear();
            save_accounts_locked();
            note = std::string(service_name(which)) + " refused the access: connect again";
            note_ = note;
            log_line(note);
            return;
        case Outcome::Retry:
        case Outcome::NotYet:
            if (!scrobbles) return;   // (now playing is never sent again)
            ++failures;
            retry_at = now + backoff_sec(failures);
            note = "not sent yet (" + r.message + "), next try in " + std::to_string(backoff_sec(failures)) + " s";
            log_line(std::string(service_name(which)) + ": " + r.message);
            return;
        case Outcome::Rejected:
            if (!scrobbles) return;
            failures = 0;
            if (job.count > 1) {
                // one bad scrobble refuses the whole request: nothing is dropped, the next requests are half as big until the bad one
                // is found alone (the good ones go through on the way)
                batch_limit_[which] = std::max<size_t>(1, job.count / 2);
                note = "refused (" + r.message + "): sending in smaller parts to find the scrobble it does not take";
                log_line(std::string(service_name(which)) + " refused " + std::to_string(job.count) + " scrobbles: " + r.message + " -- splitting");
                return;
            }
            if (refused_singles_[which] >= 2) {
                // two single scrobbles refused in a row already: the refusal is about the service (or this program), not about the
                // scrobbles -- from now on they are kept and tried again later, until a request goes through
                ++refused_singles_[which];
                ++failures;
                retry_at = now + backoff_sec(failures);
                note = "refused again and again (" + r.message + "): the scrobbles are kept, next try in " + std::to_string(backoff_sec(failures)) + " s";
                log_line(std::string(service_name(which)) + ": " + note);
                return;
            }
            ++refused_singles_[which];
            // this one scrobble is what the service does not take: it alone is dropped
            queue_done(queue_, which, 1);
            queue_dirty_ = true;
            batch_limit_[which] = kBatch;
            note = "one scrobble refused and left out: " + r.message;
            log_line(std::string(service_name(which)) + " refused one scrobble: " + r.message);
            return;
        case Outcome::KeyRefused:
            // the program's API key itself: nothing can go to Last.fm with it; the waiting scrobbles stay until the key is changed
            lf_key_refused_ = true;
            note = "Last.fm refused the API key (" + r.message + "): nothing is sent, the scrobbles wait -- see LAST.FM API KEY";
            note_ = "Last.fm: " + note;
            log_line(note);
            return;
    }
}

// ---- the music player ----------------------------------------------------------------------------------------------------------------

void Scrobbler::play_begin(const Track& t) {
    std::lock_guard<std::mutex> lk(mu_);
    play_.begin(t);
    if (!play_.active() || !acc_.now_playing) return;
    np_track_ = play_.track();
    np_lastfm_ = !acc_.lastfm.session_key.empty() && acc_.lastfm.enabled;
    np_listenbrainz_ = !acc_.listenbrainz.token.empty() && acc_.listenbrainz.enabled;
    if (np_lastfm_ || np_listenbrainz_) cv_.notify_all();
}

void Scrobbler::play_heard(double seconds) {
    std::lock_guard<std::mutex> lk(mu_);
    if (!play_.heard(seconds)) return;
    Pending p;
    p.track = play_.track();
    p.lastfm = !acc_.lastfm.session_key.empty() && acc_.lastfm.enabled;
    p.listenbrainz = !acc_.listenbrainz.token.empty() && acc_.listenbrainz.enabled;
    if (!p.lastfm && !p.listenbrainz) return;   // (nothing connected: nothing is kept either)
    queue_push(queue_, p);
    queue_dirty_ = true;
    cv_.notify_all();
}

void Scrobbler::play_end() {
    std::lock_guard<std::mutex> lk(mu_);
    play_.clear();
}

// ---- the overlay ---------------------------------------------------------------------------------------------------------------------

View Scrobbler::view() const {
    std::lock_guard<std::mutex> lk(mu_);
    View v;
    v.lf_connected = !acc_.lastfm.session_key.empty();
    v.lf_enabled = acc_.lastfm.enabled;
    v.lf_lost = lf_lost_;
    v.lf_user = acc_.lastfm.user;
    v.lf_stage = lf_stage_;
    v.lf_auth_url = lf_stage_ == 2 ? lastfm_auth_url(api_key_locked(), lf_token_) : std::string();
    v.lf_note = lf_note_;
    v.lf_own_key = api_key_ok(acc_.lastfm.api_key);
    v.lf_has_key = !api_key_locked().empty() && !api_secret_locked().empty();
    v.lf_key_refused = lf_key_refused_;
    v.lf_key_masked = v.lf_own_key ? masked(acc_.lastfm.api_key) : std::string();
    v.lf_pending = queue_count(queue_, 0);
    v.lb_connected = !acc_.listenbrainz.token.empty();
    v.lb_enabled = acc_.listenbrainz.enabled;
    v.lb_lost = lb_lost_;
    v.lb_checking = !lb_candidate_.empty();
    v.lb_user = acc_.listenbrainz.user;
    v.lb_note = lb_note_;
    v.lb_pending = queue_count(queue_, 1);
    v.now_playing = acc_.now_playing;
    v.curl_missing = curl_missing_;
    return v;
}

void Scrobbler::lastfm_connect() {
    std::lock_guard<std::mutex> lk(mu_);
    if (api_key_locked().empty() || api_secret_locked().empty()) {
        lf_note_ = "no Last.fm API key in this build: enter one of your own in the row LAST.FM API KEY (last.fm/api/account/create; Last.fm now asks for a Pro "
                   "subscription to create one)";
        return;
    }
    lf_stage_ = 1;
    lf_token_.clear();
    lf_note_ = "asking Last.fm ...";
    next_request_ = 0;
    cv_.notify_all();
}

void Scrobbler::lastfm_cancel() {
    std::lock_guard<std::mutex> lk(mu_);
    if (lf_stage_ == 0) return;
    lf_stage_ = 0;
    lf_token_.clear();
    open_url_.clear();
    lf_note_ = "not connected (cancelled)";
}

void Scrobbler::listenbrainz_connect(const std::string& token) {
    std::lock_guard<std::mutex> lk(mu_);
    const std::string t = token_trim(token);
    if (!token_ok(t)) {
        lb_note_ = "that does not look like a ListenBrainz token (letters, digits and dashes)";
        return;
    }
    lb_candidate_ = t;
    lb_note_ = "checking the token ...";
    next_request_ = 0;
    cv_.notify_all();
}

void Scrobbler::disconnect(int which) {
    std::lock_guard<std::mutex> lk(mu_);
    if (which == 0) {
        acc_.lastfm.session_key.clear();
        acc_.lastfm.user.clear();
        lf_stage_ = 0;
        lf_key_refused_ = false;   // (another key, or none: it is tried again)
        batch_limit_[0] = kBatch;
        lf_token_.clear();
        lf_lost_ = false;
        np_lastfm_ = false;
        lf_failures_ = 0;
        lf_retry_at_ = 0;
        lf_note_ = "disconnected: the key is deleted here (revoke it at last.fm/settings/applications)";
    } else {
        acc_.listenbrainz.token.clear();
        acc_.listenbrainz.user.clear();
        lb_candidate_.clear();
        lb_lost_ = false;
        np_listenbrainz_ = false;
        lb_failures_ = 0;
        lb_retry_at_ = 0;
        batch_limit_[1] = kBatch;
        refused_singles_[1] = 0;
        lb_note_ = "disconnected: the token is deleted here (a new one: listenbrainz.org/settings)";
    }
    queue_forget(queue_, which);   // (its waiting scrobbles are not sent to a later account)
    save_accounts_locked();
    save_queue_locked();
    log_line(std::string(service_name(which)) + " disconnected");
}

void Scrobbler::set_enabled(int which, bool on) {
    std::lock_guard<std::mutex> lk(mu_);
    (which == 0 ? acc_.lastfm.enabled : acc_.listenbrainz.enabled) = on;
    save_accounts_locked();
    if (on) cv_.notify_all();
}

void Scrobbler::set_now_playing(bool on) {
    std::lock_guard<std::mutex> lk(mu_);
    acc_.now_playing = on;
    save_accounts_locked();
}

bool Scrobbler::set_own_key(const std::string& key, const std::string& secret) {
    std::lock_guard<std::mutex> lk(mu_);
    if (!api_key_ok(key) || !api_key_ok(secret)) return false;
    // a session belongs to the key it was made with
    acc_.lastfm.session_key.clear();
    acc_.lastfm.user.clear();
    lf_stage_ = 0;
    lf_key_refused_ = false;   // (another key, or none: it is tried again)
    batch_limit_[0] = kBatch;
    lf_token_.clear();
    acc_.lastfm.api_key = key;
    acc_.lastfm.api_secret = secret;
    queue_forget(queue_, 0);
    lf_note_ = "own API key set: [ENTER] on Last.fm connects with it";
    save_accounts_locked();
    save_queue_locked();
    return true;
}

void Scrobbler::clear_own_key() {
    std::lock_guard<std::mutex> lk(mu_);
    if (acc_.lastfm.api_key.empty()) return;
    acc_.lastfm.session_key.clear();
    acc_.lastfm.user.clear();
    lf_stage_ = 0;
    lf_key_refused_ = false;   // (another key, or none: it is tried again)
    batch_limit_[0] = kBatch;
    lf_token_.clear();
    acc_.lastfm.api_key.clear();
    acc_.lastfm.api_secret.clear();
    queue_forget(queue_, 0);
    lf_note_ = "own API key deleted";
    save_accounts_locked();
    save_queue_locked();
}

std::string Scrobbler::take_open_url() {
    std::lock_guard<std::mutex> lk(mu_);
    std::string u;
    u.swap(open_url_);
    return u;
}

std::string Scrobbler::take_note() {
    std::lock_guard<std::mutex> lk(mu_);
    std::string n;
    n.swap(note_);
    return n;
}

std::vector<Pending> Scrobbler::queue() const {
    std::lock_guard<std::mutex> lk(mu_);
    return queue_;
}

Accounts Scrobbler::accounts() const {
    std::lock_guard<std::mutex> lk(mu_);
    return acc_;
}

Scrobbler& scrobbler() {
    static Scrobbler* s = new Scrobbler(app_dirs::config(), curl_send);   // (never destroyed: its worker may still be in a request at the end)
    return *s;
}

}  // namespace mousiki::scrobble

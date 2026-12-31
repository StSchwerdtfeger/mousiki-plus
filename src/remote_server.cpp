// The remote app's web server: a small HTTP server on the local network that serves the phone page,
// takes PIN-protected commands and returns the current screen as text.
#include "remote_server.h"
#include "task_owner.h"
#include "tiny_json.h"
#include "miniz.h"

#include <algorithm>
#include <cctype>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <deque>
#include <condition_variable>
#include <map>
#include <mutex>
#include <random>
#include <thread>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <windows.h>
#include <shellapi.h>
using sock_t = SOCKET;
#define MOUSIKI_BAD_SOCK INVALID_SOCKET
#define mousiki_close_sock closesocket
#else
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
using sock_t = int;
#define MOUSIKI_BAD_SOCK (-1)
#define mousiki_close_sock ::close
#endif

#include "version.h"

namespace mousiki::remote::net {

namespace {

// the remote page (generated from remote_app/web/index.html by tools/web_to_inc.py)
#include "remote_page.inc"

using Clock = std::chrono::steady_clock;

std::mutex g_mu;
Config g_cfg;                       // what is running
std::atomic<bool> g_shared_range{false};   // g_cfg.shared_range, for the accept loop (it does not take g_mu)
std::string g_error;
std::thread g_thread;
std::atomic<bool> g_stop{false};
std::atomic<bool> g_running{false};

std::vector<Command> g_commands;
std::mutex g_reply_mu;                       // the answers of command lines that came in over /api/cli
std::condition_variable g_reply_cv;
std::map<std::string, std::pair<bool, std::string>> g_replies;
Clock::time_point g_screen_asked{};
int g_want_cols = 44, g_want_rows = 30;
std::string g_screen_json;
// The pictures the phone draws over the screen (PNGs, by key): the last few, because a turning cover makes a new one every few
// hundredths of a second and the phone asks for a picture a moment after it saw the screen that names it -- with only the newest kept,
// most of those requests came too late (404) and the disk turned in jerks.
std::deque<std::pair<std::string, std::string>> g_pics;
std::string g_pic_json;            // ,"image":{...} for the screen JSON ("" = none)
std::string g_mode = "player";
long long g_rev = 0;
std::string g_status_json = "{}";

// Wrong PINs are counted per address that sends them: 10 in a row lock THAT address out for a minute, so another device on the
// network cannot lock the phone out by guessing. At most kMaxGuards addresses are remembered (the oldest quiet one goes).
struct PinGuard {
    int bad = 0;
    Clock::time_point locked_until{};
    Clock::time_point last{};
};
std::map<std::string, PinGuard> g_guards;
constexpr size_t kMaxGuards = 256;
PinGuard& guard_for(const std::string& peer, Clock::time_point now) {
    auto it = g_guards.find(peer);
    if (it == g_guards.end() && g_guards.size() >= kMaxGuards) {
        auto oldest = g_guards.begin();
        for (auto i = g_guards.begin(); i != g_guards.end(); ++i)
            if (i->second.locked_until < now && i->second.last < oldest->second.last) oldest = i;
        g_guards.erase(oldest);
    }
    PinGuard& g = g_guards[peer];
    g.last = now;
    return g;
}

// The lock-out above is per address, so someone who has many addresses on the network could still try a PIN a few thousand times an
// hour. A second limit counts the wrong PINs of ALL addresses that have not shown the right PIN yet: kGlobalBad of them within
// kGlobalWindow close the door for every such address until the window is over -- a right PIN gets no answer either, so the door
// is no oracle. An address that did show the right PIN (the phone, Home Assistant) is not affected: an attacker cannot lock the owner out.
constexpr int kGlobalBad = 30;
constexpr auto kGlobalWindow = std::chrono::minutes(10);
int g_global_bad = 0;
Clock::time_point g_global_since{};
// Every time the limit is reached the door stays shut twice as long as the time before (10 minutes, 20, 40 ... up to 12 hours), so a
// short PIN cannot be searched by waiting for the window to pass: the strikes are forgotten after a day without one, when a new device
// shows the right PIN, or with a new PIN set at the computer.
int g_global_strikes = 0;
Clock::time_point g_global_last_strike{}, g_global_locked_until{};
std::map<std::string, Clock::time_point> g_trusted;   // address -> when it last showed the right PIN
constexpr size_t kMaxTrusted = 64;
bool global_locked(Clock::time_point now) { return now < g_global_locked_until; }
void global_count_bad(Clock::time_point now) {
    if (g_global_bad == 0 || now - g_global_since > kGlobalWindow) {
        g_global_bad = 0;
        g_global_since = now;
    }
    if (++g_global_bad < kGlobalBad) return;
    if (g_global_strikes > 0 && now - g_global_last_strike > std::chrono::hours(24)) g_global_strikes = 0;
    ++g_global_strikes;
    g_global_last_strike = now;
    g_global_bad = 0;
    g_global_locked_until = now + global_lockout_for(g_global_strikes);
}
void trust(const std::string& peer, Clock::time_point now) {
    if (g_trusted.find(peer) == g_trusted.end()) g_global_strikes = 0;   // a new device showed the right PIN: it was no guesser
    if (g_trusted.find(peer) == g_trusted.end() && g_trusted.size() >= kMaxTrusted) {
        auto oldest = g_trusted.begin();
        for (auto i = g_trusted.begin(); i != g_trusted.end(); ++i)
            if (i->second < oldest->second) oldest = i;
        g_trusted.erase(oldest);
    }
    g_trusted[peer] = now;
}

std::string page() {
    std::string s;
    for (const char* const* p = kRemotePage; *p; ++p) s += *p;
    return s;
}

int hexval(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

std::string url_decode(const std::string& s) {
    std::string out;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '+') out += ' ';
        else if (s[i] == '%' && i + 2 < s.size() && hexval(s[i + 1]) >= 0 && hexval(s[i + 2]) >= 0) {
            out += static_cast<char>(hexval(s[i + 1]) * 16 + hexval(s[i + 2]));
            i += 2;
        } else out += s[i];
    }
    return out;
}

std::string get(const std::vector<std::pair<std::string, std::string>>& q, const char* key) {
    for (const auto& [k, v] : q)
        if (k == key) return v;
    return std::string();
}

std::string reply(int code, const char* type, const std::string& body, const char* extra_headers = "") {
    const char* text = code == 200 ? "OK"
        : code == 400              ? "Bad Request"
        : code == 403              ? "Forbidden"
        : code == 404              ? "Not Found"
        : code == 429              ? "Too Many Requests"
        : code == 503              ? "Service Unavailable"
                                   : "Error";
    std::string r = "HTTP/1.1 " + std::to_string(code) + " " + text + "\r\n";
    r += std::string("Content-Type: ") + type + "\r\n";
    r += "Content-Length: " + std::to_string(body.size()) + "\r\n";
    r += "Cache-Control: no-store\r\n";
    r +=
        "X-Content-Type-Options: nosniff\r\nX-Frame-Options: DENY\r\nReferrer-Policy: no-referrer\r\n"; // (no other page may frame the remote or guess its types)
    r += extra_headers;
    // (no Access-Control-Allow-Origin: the page and the API come from the same address, and no other web page may read the answers)
    r += "Connection: close\r\n\r\n";
    return r + body;
}

// The page may talk to its own address only (fetch / pictures), load nothing from elsewhere, and cannot be framed, given a <base> or send
// a form away. (Its own script and style are inline, so those two keep 'unsafe-inline'; blob: is the cover, fetched with the PIN header.)
const char* const kPageCsp = "Content-Security-Policy: default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; "
                             "img-src 'self' blob: data:; connect-src 'self'; base-uri 'none'; form-action 'none'; frame-ancestors 'none'\r\n";

// Compares two PINs without stopping at the first different character (a timing side channel, however small on a LAN).
bool pin_equal(const std::string& a, const std::string& b) {
    unsigned diff = static_cast<unsigned>(a.size() ^ b.size());
    const size_t n = std::max(a.size(), b.size());
    for (size_t i = 0; i < n; ++i) diff |= static_cast<unsigned char>(i < a.size() ? a[i] : 0) ^ static_cast<unsigned char>(i < b.size() ? b[i] : 0);
    return diff == 0;
}

std::string json_reply(int code, const std::string& body) { return reply(code, "application/json; charset=utf-8", body); }

std::atomic<int> g_active{0}; // connections being answered right now

} // namespace

ParsedRequest parse_request(const std::string& req) {
    ParsedRequest r;
    const size_t eol = req.find_first_of("\r\n");
    r.line = eol == std::string::npos ? req : req.substr(0, eol);
    auto trim = [](std::string v) {
        while (!v.empty() && (v.front() == ' ' || v.front() == '\t')) v.erase(v.begin());
        while (!v.empty() && (v.back() == ' ' || v.back() == '\t' || v.back() == '\r')) v.pop_back();
        return v;
    };
    for (size_t p = eol == std::string::npos ? std::string::npos : req.find('\n', eol); p != std::string::npos && p + 1 < req.size();) {
        const size_t e = req.find('\n', p + 1);
        const std::string ln = req.substr(p + 1, e == std::string::npos ? std::string::npos : e - p - 1);
        const size_t colon = ln.find(':');
        if (colon != std::string::npos) {
            std::string name = ln.substr(0, colon);
            for (char& ch : name) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            const std::string value = trim(ln.substr(colon + 1));
            if (name == "host") r.host = ln.substr(colon + 1);
            else if (name == "sec-fetch-site") r.hdr.sec_fetch_site = value;
            else if (name == "origin") r.hdr.origin = value;
            else if (name == "x-mousiki-pin") r.hdr.pin = value;
            else if (name == "accept-encoding") r.hdr.accept_encoding = value;
        }
        p = e;
    }
    return r;
}

bool lan_peer(const std::string& ip, bool shared_range) {
    unsigned a = 0, b = 0, c = 0, d = 0;
    if (std::sscanf(ip.c_str(), "%u.%u.%u.%u", &a, &b, &c, &d) != 4 || a > 255 || b > 255) return false;
    if (a == 127) return true; // this computer
    if (a == 10) return true; // private networks (RFC 1918)
    if (a == 172 && b >= 16 && b <= 31) return true;
    if (a == 192 && b == 168) return true;
    if (a == 169 && b == 254) return true; // link-local (a direct cable, no router)
    if (a == 100 && b >= 64 && b <= 127) return shared_range; // shared address space: Tailscale, phone hotspots -- and carrier-grade NAT
    return false;
}

namespace {
std::mutex g_refused_mu;
std::string g_refused_shared;
} // namespace

std::string refused_shared_peer() {
    std::lock_guard<std::mutex> lk(g_refused_mu);
    return g_refused_shared;
}

namespace {

// One connection: read the request line, answer, close. Runs on its own short-lived thread, so a browser's idle
// "preconnect" sockets (opened ahead and never used) cannot hold up the real requests.
// cppcheck-suppress passedByValue ; (a thread's own copy: the caller's string is gone while this runs)
void serve_one(sock_t c, std::string ip) {
#if defined(_WIN32)
    DWORD to = 2000;
    setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&to), sizeof to);
    setsockopt(c, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char*>(&to), sizeof to);
#else
    timeval to{2, 0};
    setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, &to, sizeof to);
    setsockopt(c, SOL_SOCKET, SO_SNDTIMEO, &to, sizeof to);
#if defined(SO_NOSIGPIPE)
    {
        int one = 1;
        setsockopt(c, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof one);
    }   // macOS/BSD: no MSG_NOSIGNAL there
#endif
#endif
    std::string req;
    char buf[2048];
    // one deadline for the whole request (the 2 s above are per read): a client that sends a byte now and then cannot hold
    // one of the few connection slots for long
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (req.size() < 8192 && req.find("\r\n\r\n") == std::string::npos && req.find("\n\n") == std::string::npos &&
           std::chrono::steady_clock::now() < deadline) {
        const int got = static_cast<int>(recv(c, buf, sizeof buf, 0));
        if (got <= 0) break;
        req.append(buf, static_cast<size_t>(got));
    }
    if (!req.empty()) {
        std::string out;
        const ParsedRequest pr = parse_request(req);
        try {
            out = handle_request(pr.line, ip, pr.host, pr.hdr);
        } catch (...) { out = reply(500, "text/plain; charset=utf-8", "internal error"); } // (an exception out of this thread would end the player)
        if (req.compare(0, 5, "HEAD ") == 0) {
            const size_t hend = out.find("\r\n\r\n");
            if (hend != std::string::npos) out.resize(hend + 4);
        } // HEAD: the head of the answer, no body
        size_t sent = 0;
        while (sent < out.size()) {
#if defined(MSG_NOSIGNAL)
            const int send_flags = MSG_NOSIGNAL; // a phone that goes away mid-answer must not kill the player with SIGPIPE
#else
            const int send_flags = 0;              // (macOS: SO_NOSIGPIPE is set on the socket in serve_one; Windows has no SIGPIPE)
#endif
            const int w = static_cast<int>(send(c, out.data() + sent, static_cast<int>(std::min<size_t>(out.size() - sent, 65536)), send_flags));
            if (w <= 0) break;
            sent += static_cast<size_t>(w);
        }
    }
    mousiki_close_sock(c);
    --g_active;
}

// The threads that answer one connection each (at most 24 at a time, each done within its 3 s): owned, so the end of the program
// joins them (shutdown()).
TaskOwner& connections() {
    static TaskOwner* owner = new TaskOwner(); // (never destroyed: a connection may still be answered while the program ends)
    return *owner;
}

void serve_loop(sock_t listener) {
    while (!g_stop.load()) {
        fd_set rd;
        FD_ZERO(&rd);
        FD_SET(listener, &rd);
        timeval tv{0, 200000};
        const int n = select(static_cast<int>(listener) + 1, &rd, nullptr, nullptr, &tv);
        if (n <= 0) continue;
        sockaddr_in peer{};
#if defined(_WIN32)
        int plen = sizeof peer;
#else
        socklen_t plen = sizeof peer;
#endif
        sock_t c = accept(listener, reinterpret_cast<sockaddr*>(&peer), &plen);
        if (c == MOUSIKI_BAD_SOCK) continue;
#if !defined(_WIN32)
        fcntl(c, F_SETFD, FD_CLOEXEC);
#endif
        if (g_active.load() >= 24) {
            mousiki_close_sock(c);
            continue;
        } // a flood: drop it
        char ip[64] = "?";
        inet_ntop(AF_INET, &peer.sin_addr, ip, sizeof ip);
        if (!lan_peer(ip, g_shared_range.load())) { // only the home network (and this computer) may talk to it
            if (lan_peer(ip, true)) {
                std::lock_guard<std::mutex> lk(g_refused_mu);
                g_refused_shared = ip;
            } // (100.64.0.0/10: the overlay says how to let it in)
            mousiki_close_sock(c);
            continue;
        }
        ++g_active;
        bool started = false;
        try {
            started = connections().spawn("a remote app connection", [c, peer = std::string(ip)]() { serve_one(c, peer); });
        } catch (...) {}
        if (!started) {
            --g_active;
            mousiki_close_sock(c);
        }
    }
    mousiki_close_sock(listener);
    // the answers still on their way (each ends within its 2 s timeouts)
    for (int i = 0; i < 60 && g_active.load() > 0; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(50));
    g_running = false;
}

void stop_locked() {
    if (g_thread.joinable()) {
        g_stop = true;
        { std::lock_guard<std::mutex> rl(g_reply_mu); } // (so that a /api/cli that is about to wait sees the stop)
        g_reply_cv.notify_all(); // ... and one that waits for its answer (up to 30 s) ends now
        g_thread.join();
    }
    g_stop = false;
    g_running = false;
}

} // namespace

// ---------------------------------------------------------------------------------------------------------------------------

std::chrono::seconds global_lockout_for(int strikes) {
    using namespace std::chrono;
    if (strikes < 1) strikes = 1;
    seconds t = duration_cast<seconds>(minutes(10));
    for (int i = 1; i < strikes && t < hours(12); ++i) t *= 2;
    return t > hours(12) ? duration_cast<seconds>(hours(12)) : t;
}

bool pin_ok(const std::string& pin) {
    if (pin.size() < 4 || pin.size() > 8) return false;
    return std::all_of(pin.begin(), pin.end(), [](char c) { return c >= '0' && c <= '9'; });
}

std::string make_pin() {
    std::random_device rd;
    std::uniform_int_distribution<int> d(0, 999999);
    char b[8];
    std::snprintf(b, sizeof b, "%06d", d(rd));
    return b;
}

bool parse_request_line(const std::string& line, std::string& path, std::vector<std::pair<std::string, std::string>>& query) {
    path.clear();
    query.clear();
    const size_t sp1 = line.find(' ');
    if (sp1 == std::string::npos) return false;
    const std::string method = line.substr(0, sp1);
    if (method != "GET" && method != "HEAD") return false;
    const size_t sp2 = line.find(' ', sp1 + 1);
    const std::string target = line.substr(sp1 + 1, sp2 == std::string::npos ? std::string::npos : sp2 - sp1 - 1);
    if (target.empty() || target[0] != '/') return false;
    const size_t qm = target.find('?');
    path = url_decode(target.substr(0, qm));
    if (qm != std::string::npos) {
        const std::string qs = target.substr(qm + 1);
        size_t start = 0;
        while (start <= qs.size()) {
            size_t amp = qs.find('&', start);
            if (amp == std::string::npos) amp = qs.size();
            const std::string part = qs.substr(start, amp - start);
            if (!part.empty()) {
                const size_t eq = part.find('=');
                query.emplace_back(url_decode(part.substr(0, eq)), eq == std::string::npos ? std::string() : url_decode(part.substr(eq + 1)));
            }
            start = amp + 1;
        }
    }
    return true;
}

bool host_ok(const std::string& host_in, const std::string& extra) {
    std::string h = host_in;
    while (!h.empty() && (h.front() == ' ' || h.front() == '\t')) h.erase(h.begin());
    while (!h.empty() && (h.back() == ' ' || h.back() == '\t' || h.back() == '\r')) h.pop_back();
    if (h.empty()) return true; // no Host header at all (HTTP/1.0)
    std::string name;
    if (h.front() == '[') { // [::1]:4747 -- an IPv6 literal is an address
        const size_t e = h.find(']');
        if (e == std::string::npos) return false;
        for (size_t i = 1; i < e; ++i)
            if (!(std::isxdigit(static_cast<unsigned char>(h[i])) || h[i] == ':' || h[i] == '.')) return false;
        return true;
    }
    name = h.substr(0, h.find(':'));
    if (name.empty() || name.size() > 253) return false;
    for (char& c : name) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (name == "localhost") return true;
    if (std::all_of(name.begin(), name.end(), [](char c) { return (c >= '0' && c <= '9') || c == '.'; })) {
        int dots = 0;
        for (char c : name) dots += c == '.';
        return dots == 3; // a.b.c.d (the range of each part does not matter here)
    }
    size_t b = 0;
    while (b <= extra.size()) { // the names the owner allowed
        size_t e = extra.find(',', b);
        if (e == std::string::npos) e = extra.size();
        std::string n = extra.substr(b, e - b);
        while (!n.empty() && n.front() == ' ') n.erase(n.begin());
        while (!n.empty() && n.back() == ' ') n.pop_back();
        for (char& c : n) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        if (!n.empty() && n == name) return true;
        b = e + 1;
    }
    return false;
}

std::string handle_request(const std::string& request_line, const std::string& peer, const std::string& host, const Headers& hdr) {
    std::string path;
    std::vector<std::pair<std::string, std::string>> q;
    if (!parse_request_line(request_line, path, q)) return json_reply(400, "{\"error\":\"bad request\"}");
    // configure() holds g_mu while it stops the listener and waits for the answers under way: an answer must not wait for that lock then.
    auto lock_or_stop = [](std::unique_lock<std::mutex>& l) {
        while (!l.try_lock()) {
            if (g_stop.load()) return false;
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
        return true;
    };
    { // the Host check (DNS rebinding): needs g_cfg, so under the lock
        std::unique_lock<std::mutex> lk(g_mu, std::defer_lock);
        if (!lock_or_stop(lk)) return json_reply(503, "{\"error\":\"switched off\"}");
        if (!host_ok(host, g_cfg.hosts))
            return json_reply(400, "{\"error\":\"bad Host: use the computer's address (an IP address), or a name listed in RemoteAppHosts\"}");
    }
    // A web page the owner happens to visit can make the browser send requests to this address (a blind carrier). The browser says
    // so: Sec-Fetch-Site is cross-site / same-site for such a request (the remote's own page sends same-origin, curl and the phone
    // app send nothing), and Origin names the other page. Such a request gets nothing, not even the page.
    if (hdr.sec_fetch_site == "cross-site" || hdr.sec_fetch_site == "same-site") return json_reply(403, "{\"error\":\"not from another web page\"}");
    if (!hdr.origin.empty() && hdr.origin != "null") {
        std::string h = host;
        while (!h.empty() && (h.front() == ' ' || h.front() == '\t')) h.erase(h.begin());
        while (!h.empty() && (h.back() == ' ' || h.back() == '\t' || h.back() == '\r')) h.pop_back();
        if (hdr.origin != "http://" + h) return json_reply(403, "{\"error\":\"not from another web page\"}");
    }
    if (path == "/" || path == "/index.html") return reply(200, "text/html; charset=utf-8", page(), kPageCsp);
    if (path == "/favicon.ico") return reply(404, "text/plain", "");
    if (path.compare(0, 5, "/api/") != 0) return json_reply(404, "{\"error\":\"not found\"}");

    std::unique_lock<std::mutex> lk(g_mu, std::defer_lock); // (unique: /api/cli lets go of it while it waits for the answer)
    if (!lock_or_stop(lk)) return json_reply(503, "{\"error\":\"switched off\"}");
    const auto now = Clock::now();
    // "is this Mousiki?" -- the phone app's network scan asks with no PIN (pin=0). The answer (version, mode) is no secret and
    // does not count as a wrong PIN: the scan must not lock the phone itself out. Only that no-PIN form ("pin=0" or no pin at all;
    // a real PIN is 4 to 8 digits, so it can never be either) passes uncounted -- any other wrong PIN goes through the lock-out below,
    // or this answer ("pin":false or not) would let a guesser try every PIN without ever being locked.
    if (path == "/api/hello" && hdr.pin.empty() && (get(q, "pin").empty() || get(q, "pin") == "0"))
        return json_reply(
            200, "{\"ok\":true,\"pin\":false}"); // (the phone's network scan only needs to know that this is Mousiki; version and mode come with the PIN)
    PinGuard& guard = guard_for(peer, now);
    if (now < guard.locked_until) return json_reply(429, "{\"error\":\"too many wrong PINs, wait a minute\"}");
    const bool known = g_trusted.count(peer) > 0;
    if (!known && global_locked(now))
        return json_reply(429, "{\"error\":\"too many wrong PINs from other devices: wait (a new PIN set at the computer ends it)\"}");
    const std::string given = !hdr.pin.empty() ? hdr.pin : get(q, "pin"); // the header (X-Mousiki-Pin) keeps the PIN out of logs and history
    if (g_cfg.pin.empty() || !pin_equal(given, g_cfg.pin)) {
        if (++guard.bad >= 10) {
            guard.bad = 0;
            guard.locked_until = now + std::chrono::seconds(60);
        }
        if (!known) global_count_bad(now);
        return json_reply(403, "{\"error\":\"wrong PIN\"}");
    }
    guard.bad = 0;
    trust(peer, now);

    if (path == "/api/hello")
        return json_reply(200,
                          std::string("{\"ok\":true,\"version\":\"") + tinyjson::escape(MOUSIKI_VERSION) + "\",\"mode\":\"" + tinyjson::escape(g_mode) + "\"}");
    if (path == "/api/status") return json_reply(200, g_status_json);
    if (path == "/api/screen") {
        auto small = [](const std::string& v) {
            const long n = std::strtol(v.c_str(), nullptr, 10);
            return static_cast<int>(std::clamp(n, 0L, 1000L));
        }; // (atoi of a huge number: undefined)
        const int cols = small(get(q, "cols")), rows = small(get(q, "rows"));
        if (cols > 0) g_want_cols = std::clamp(cols, 36, 80);
        if (rows > 0) g_want_rows = std::clamp(rows, 20, 80);
        g_screen_asked = now;
        if (g_screen_json.empty()) return json_reply(503, "{\"wait\":true}");
        // Screens are text that packs to a fraction: deflated when the browser takes that (they come many times a second).
        if (hdr.accept_encoding.find("deflate") != std::string::npos) {
            size_t n = 0;
            if (void* z = tdefl_compress_mem_to_heap(g_screen_json.data(), g_screen_json.size(), &n, TDEFL_WRITE_ZLIB_HEADER | 32)) {
                const std::string packed(static_cast<const char*>(z), n);
                mz_free(z);
                return reply(200, "application/json; charset=utf-8", packed, "Content-Encoding: deflate\r\n");
            }
        }
        return json_reply(200, g_screen_json);
    }
    if (path == "/api/image") {
        const std::string want = get(q, "key");
        for (const auto& p : g_pics)
            if (p.first == want && !p.second.empty()) return reply(200, "image/png", p.second);
        return json_reply(404, "{\"error\":\"no such picture\"}");
    }
    if (path == "/api/cmd") {
        Command c;
        c.name = get(q, "name");
        c.arg = get(q, "arg");
        bool ok = false;
        for (const std::string& k : known_commands())
            if (k == c.name) ok = true;
        if (!ok) return json_reply(400, "{\"error\":\"unknown command\"}");
        if (c.name == "quit" && get(q, "force") != "1") // as /api/cli: a stray request must not end the program
            return json_reply(403, "{\"error\":\"quit needs force=1\"}");
        if (c.arg.size() > 12 ||
            !std::all_of(c.arg.begin(), c.arg.end(), [](char ch) { return (ch >= '0' && ch <= '9') || ch == '+' || ch == '-' || ch == '.'; }))
            return json_reply(400, "{\"error\":\"bad value\"}");
        if (g_commands.size() < 32) g_commands.push_back(c);
        g_screen_asked = now; // the answer to a tap is the next screen: keep it coming
        return json_reply(200, "{\"ok\":true}");
    }
    if (path == "/api/cli") {
        if (!g_cfg.cli) return json_reply(403, "{\"ok\":false,\"error\":\"the command endpoint is off: set RemoteAppCli=true in config.txt\"}");
        const std::string line = get(q, "line");
        if (line.empty() || line.size() > 400) return json_reply(400, "{\"ok\":false,\"error\":\"line= needs 1 to 400 characters\"}");
        if (std::any_of(line.begin(), line.end(), [](unsigned char ch) { return ch < 32 || ch == 127; }))
            return json_reply(400, "{\"ok\":false,\"error\":\"no control characters\"}");
        if (g_commands.size() >= 32) return json_reply(503, "{\"ok\":false,\"error\":\"busy\"}");
        long wait_s = std::strtol(get(q, "wait").c_str(), nullptr, 10);
        wait_s = std::clamp(wait_s <= 0 ? 4L : wait_s, 1L, 30L);
        static std::atomic<unsigned> serial{0};
        Command c;
        c.name = "cli";
        c.arg = line;
        c.id = "net-" + std::to_string(++serial);
        c.from_net = true;
        g_commands.push_back(c);
        g_screen_asked = now;
        lk.unlock();
        std::unique_lock<std::mutex> rl(g_reply_mu);
        const bool got = g_reply_cv.wait_for(rl, std::chrono::seconds(wait_s), [&] { return g_replies.count(c.id) > 0 || g_stop.load(); });
        if (g_stop.load() && g_replies.count(c.id) == 0)
            return json_reply(503, "{\"ok\":false,\"error\":\"the program is closing\"}"); // (the stop does not wait for a long answer)
        if (!got) return json_reply(504, "{\"ok\":false,\"error\":\"no answer (the program is busy or the line waits: wait=<s> up to 30)\"}");
        const auto it = g_replies.find(c.id);
        const bool ok = it->second.first;
        const std::string text = it->second.second;
        g_replies.erase(it);
        std::string lines = "[";
        size_t b = 0;
        for (bool first = true; b <= text.size(); first = false) {
            size_t e = text.find('\n', b);
            if (e == std::string::npos) e = text.size();
            if (e > b || b < text.size()) { lines += std::string(first ? "" : ",") + "\"" + tinyjson::escape(text.substr(b, e - b)) + "\""; }
            b = e + 1;
        }
        lines += "]";
        return json_reply(200, std::string("{\"ok\":") + (ok ? "true" : "false") + ",\"reply\":\"" + tinyjson::escape(text) + "\",\"lines\":" + lines + "}");
    }
    return json_reply(404, "{\"error\":\"not found\"}");
}

void deliver_reply(const std::string& id, bool ok, const std::string& text) {
    {
        std::lock_guard<std::mutex> lk(g_reply_mu);
        if (g_replies.size() > 64) g_replies.clear(); // (answers nobody waits for any more)
        g_replies[id] = {ok, text};
    }
    g_reply_cv.notify_all();
}

void configure(const Config& c) {
    std::lock_guard<std::mutex> lk(g_mu);
    if (c.pin != g_cfg.pin) {
        g_guards.clear();
        g_trusted.clear();
        g_global_bad = 0;
        g_global_strikes = 0;
        g_global_locked_until = {};
    } // a new PIN (set at the computer) ends every lock-out
    g_shared_range = c.shared_range;
    const bool same = c.enabled == g_cfg.enabled && c.port == g_cfg.port && c.pin == g_cfg.pin && c.cli == g_cfg.cli && c.hosts == g_cfg.hosts &&
        c.shared_range == g_cfg.shared_range;
    if (same && (g_running.load() || !c.enabled || !g_error.empty())) return;
    // the PIN can change while it runs; a new port or on/off needs a new listener
    if (c.enabled && g_running.load() && c.port == g_cfg.port) {
        g_cfg = c;
        return;
    }
    stop_locked();
    g_cfg = c;
    g_error.clear();
    if (!c.enabled) return;
    if (!pin_ok(c.pin)) {
        g_error = "the PIN must be 4 to 8 digits";
        return;
    }
#if defined(_WIN32)
    static bool wsa = false;
    if (!wsa) {
        WSADATA d;
        if (WSAStartup(MAKEWORD(2, 2), &d) != 0) {
            g_error = "WSAStartup failed";
            return;
        }
        wsa = true;
    }
#endif
#if defined(SOCK_CLOEXEC)
    sock_t s = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0); // a child (ffmpeg, yt-dlp) must not inherit the listener and keep the port busy
#else
    sock_t s = socket(AF_INET, SOCK_STREAM, 0);
#if !defined(_WIN32)
    if (s != MOUSIKI_BAD_SOCK) fcntl(s, F_SETFD, FD_CLOEXEC);
#endif
#endif
    if (s == MOUSIKI_BAD_SOCK) {
        g_error = "cannot open a network socket";
        return;
    }
    int yes = 1;
#if defined(_WIN32)
    // (SO_REUSEADDR on Windows would let a second program take a port that is in use)
    setsockopt(s, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, reinterpret_cast<const char*>(&yes), sizeof yes);
#else
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&yes), sizeof yes);
#endif
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_ANY);
    a.sin_port = htons(static_cast<unsigned short>(c.port));
    if (bind(s, reinterpret_cast<sockaddr*>(&a), sizeof a) != 0 || listen(s, 8) != 0) {
        mousiki_close_sock(s);
        g_error = "port " + std::to_string(c.port) + " is in use (another Mousiki?)";
        return;
    }
    g_running = true;
    g_thread = std::thread(serve_loop, s);
}

void shutdown() {
    {
        std::lock_guard<std::mutex> lk(g_mu);
        stop_locked();
        g_cfg.enabled = false;
    }
    (void)connections().join_for(1500); // the answers still on their way (outside g_mu: an answer may need it); a stuck one ends with the process
}

bool running() { return g_running.load(); }

std::string last_error() {
    std::lock_guard<std::mutex> lk(g_mu);
    return g_error;
}

namespace {

// The address the system would use towards the internet ("connecting" a UDP socket sends nothing). With a VPN on this is
// usually the VPN's address, which a phone in the home network cannot reach.
std::string default_route_address() {
    sock_t s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s == MOUSIKI_BAD_SOCK) return "";
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_port = htons(53);
    inet_pton(AF_INET, "192.0.2.1", &a.sin_addr); // TEST-NET-1: never reached
    std::string out;
    if (connect(s, reinterpret_cast<sockaddr*>(&a), sizeof a) == 0) {
        sockaddr_in me{};
#if defined(_WIN32)
        int len = sizeof me;
#else
        socklen_t len = sizeof me;
#endif
        if (getsockname(s, reinterpret_cast<sockaddr*>(&me), &len) == 0) {
            char ip[64];
            if (inet_ntop(AF_INET, &me.sin_addr, ip, sizeof ip) && std::strcmp(ip, "0.0.0.0") != 0) out = ip;
        }
    }
    mousiki_close_sock(s);
    return out;
}

bool contains_ci(const std::string& hay, const char* needle) {
    std::string h = hay, n = needle;
    for (char& c : h) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    for (char& c : n) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return h.find(n) != std::string::npos;
}

bool vpn_like(const std::string& name) {
    for (const char* k : {"vpn",  "tap",    "tun",     "wireguard", "wintun",   "wg",    "utun",     "ppp",        "ipsec", "openvpn",
                          "nord", "proton", "mullvad", "tailscale", "zerotier", "cisco", "fortinet", "anyconnect", "pangp", "hamachi"})
        if (contains_ci(name, k)) return true;
    return false;
}
bool virtual_like(const std::string& name) {
    for (const char* k : {"virtual", "vmware", "virtualbox", "vbox", "hyper-v", "vethernet", "wsl", "docker", "br-", "veth", "virbr", "loopback", "bluetooth"})
        if (contains_ci(name, k)) return true;
    return false;
}

int private_rank(const std::string& ip) { // 0 best: 192.168.x.x, 10.x.x.x, 172.16-31.x.x; 9: not a home network address
    unsigned a = 0, b = 0;
    if (std::sscanf(ip.c_str(), "%u.%u", &a, &b) != 2) return 9;
    if (a == 192 && b == 168) return 0;
    if (a == 10) return 1;
    if (a == 172 && b >= 16 && b <= 31) return 2;
    return 9;
}

} // namespace

std::vector<Interface> lan_interfaces() {
#if defined(_WIN32)
    static bool wsa = false;
    if (!wsa) {
        WSADATA d;
        if (WSAStartup(MAKEWORD(2, 2), &d) == 0) wsa = true;
    }
#endif
    std::vector<Interface> out;
#if defined(_WIN32)
    ULONG size = 16 * 1024;
    std::vector<unsigned char> buf;
    ULONG rc = ERROR_BUFFER_OVERFLOW;
    for (int tries = 0; tries < 3 && rc == ERROR_BUFFER_OVERFLOW; ++tries) {
        buf.resize(size);
        rc = GetAdaptersAddresses(AF_INET, GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER, nullptr,
                                  reinterpret_cast<IP_ADAPTER_ADDRESSES*>(buf.data()), &size);
    }
    if (rc == NO_ERROR) {
        for (auto* ad = reinterpret_cast<IP_ADAPTER_ADDRESSES*>(buf.data()); ad; ad = ad->Next) {
            if (ad->OperStatus != IfOperStatusUp || ad->IfType == IF_TYPE_SOFTWARE_LOOPBACK) continue;
            char name[256] = {};
            WideCharToMultiByte(CP_UTF8, 0, ad->FriendlyName, -1, name, sizeof name - 1, nullptr, nullptr);
            char desc[256] = {};
            WideCharToMultiByte(CP_UTF8, 0, ad->Description, -1, desc, sizeof desc - 1, nullptr, nullptr);
            const std::string label = std::string(name) + " (" + desc + ")";
            const bool tunnel = ad->IfType == IF_TYPE_PPP || ad->IfType == IF_TYPE_TUNNEL || ad->IfType == 53 /* prop. virtual */;
            for (auto* ua = ad->FirstUnicastAddress; ua; ua = ua->Next) {
                if (ua->Address.lpSockaddr->sa_family != AF_INET) continue;
                char ip[64];
                inet_ntop(AF_INET, &reinterpret_cast<sockaddr_in*>(ua->Address.lpSockaddr)->sin_addr, ip, sizeof ip);
                Interface itf{ip, name, tunnel || vpn_like(label), virtual_like(label)};
                out.push_back(itf);
            }
        }
    }
#else
    ifaddrs* list = nullptr;
    if (getifaddrs(&list) == 0) {
        for (ifaddrs* i = list; i; i = i->ifa_next) {
            if (!i->ifa_addr || i->ifa_addr->sa_family != AF_INET || (i->ifa_flags & IFF_LOOPBACK) || !(i->ifa_flags & IFF_UP)) continue;
            char ip[64];
            inet_ntop(AF_INET, &reinterpret_cast<sockaddr_in*>(i->ifa_addr)->sin_addr, ip, sizeof ip);
            const std::string n = i->ifa_name ? i->ifa_name : "";
            out.push_back({ip, n, (i->ifa_flags & IFF_POINTOPOINT) != 0 || vpn_like(n), virtual_like(n)});
        }
        freeifaddrs(list);
    }
#endif
    out.erase(std::remove_if(out.begin(), out.end(), [](const Interface& f) { return f.ip.compare(0, 8, "169.254.") == 0 || f.ip.compare(0, 4, "127.") == 0; }),
              out.end());
    // the best first: a home-network address of a real adapter
    std::stable_sort(out.begin(), out.end(), [](const Interface& a, const Interface& b) {
        auto key = [](const Interface& f) { return (f.vpn ? 100 : 0) + (f.virt ? 50 : 0) + private_rank(f.ip) * 2; };
        return key(a) < key(b);
    });
    return out;
}

std::string lan_address() {
    const std::vector<Interface> all = lan_interfaces();
    if (!all.empty() && !all[0].vpn && !all[0].virt && private_rank(all[0].ip) < 9) return all[0].ip;
    const std::string def = default_route_address();
    if (!all.empty() && private_rank(all[0].ip) < 9) return all[0].ip;
    return def.empty() && !all.empty() ? all[0].ip : def;
}

bool vpn_active() {
    for (const Interface& f : lan_interfaces())
        if (f.vpn) return true;
    return false;
}

std::string open_windows_firewall(int port) {
#if defined(_WIN32)
    // one inbound rule for the port, all network profiles (a network marked "public" blocks the phone otherwise); the old
    // rule of the same name is removed first. Windows asks for administrator rights.
    // cmd.exe and netsh.exe by their full paths in the system folder, started there: this runs with administrator rights, so a
    // cmd.exe / netsh.exe lying in the folder Mousiki was started in must never be the one that runs
    wchar_t dir[MAX_PATH];
    const UINT dn = GetSystemDirectoryW(dir, MAX_PATH);
    if (dn == 0 || dn >= MAX_PATH) return "the firewall rule was not added (the Windows system folder could not be found)";
    const std::wstring sys_dir(dir, dn);
    const std::wstring netsh = L"\"" + sys_dir + L"\\netsh.exe\"";
    const std::wstring cmd = sys_dir + L"\\cmd.exe";
    // (the whole command in one more pair of quotes: cmd /c drops the first and the last quote of a line that starts with one)
    const std::wstring args = L"/c \"" + netsh + L" advfirewall firewall delete rule name=\"Mousiki Remote\" >nul 2>&1 & " + netsh +
        L" advfirewall firewall add rule name=\"Mousiki Remote\" dir=in action=allow protocol=TCP localport=" + std::to_wstring(port) + L" profile=any\"";
    const auto r = reinterpret_cast<intptr_t>(ShellExecuteW(nullptr, L"runas", cmd.c_str(), args.c_str(), sys_dir.c_str(), SW_HIDE));
    if (r <= 32) return "the firewall rule was not added (administrator rights refused?)";
    return "firewall: port " + std::to_string(port) + " allowed for incoming connections (rule \"Mousiki Remote\")";
#else
    (void)port;
    return "only needed on Windows (Linux: e.g. sudo ufw allow " + std::to_string(port) + "/tcp, if a firewall is on)";
#endif
}

std::string url() {
    int port;
    {
        std::lock_guard<std::mutex> lk(g_mu);
        if (!g_cfg.enabled) return "";
        port = g_cfg.port;
    }
    const std::string ip = lan_address();
    return "http://" + (ip.empty() ? std::string("<this computer>") : ip) + ":" + std::to_string(port);
}

std::vector<Command> take_commands() {
    std::lock_guard<std::mutex> lk(g_mu);
    std::vector<Command> out;
    out.swap(g_commands);
    return out;
}

bool screen_wanted(int& cols, int& rows) {
    if (!g_running.load()) return false;
    std::lock_guard<std::mutex> lk(g_mu);
    if (Clock::now() - g_screen_asked > std::chrono::seconds(3)) return false;
    cols = g_want_cols;
    rows = g_want_rows;
    return true;
}

void set_screen(const char* mode, int cols, int rows, const std::vector<std::string>& lines, const std::vector<Zone>& zones, const std::string& text_color,
                bool motion) {
    std::string j = "{\"rev\":";
    std::lock_guard<std::mutex> lk(g_mu);
    g_mode = mode;
    j += std::to_string(++g_rev) + ",\"text\":\"" + tinyjson::escape(text_color) + "\",\"mode\":\"" + tinyjson::escape(mode) +
        "\",\"cols\":" + std::to_string(cols) + ",\"rows\":" + std::to_string(rows) + ",\"lines\":[";
    for (size_t i = 0; i < lines.size(); ++i) j += (i ? ",\"" : "\"") + tinyjson::escape(lines[i]) + "\"";
    j += "],\"zones\":[";
    for (size_t i = 0; i < zones.size(); ++i) {
        const Zone& z = zones[i];
        j += (i ? "," : "") + std::string("{\"x\":") + std::to_string(z.x) + ",\"y\":" + std::to_string(z.y) + ",\"w\":" + std::to_string(z.w) +
            ",\"h\":" + std::to_string(z.h) + ",\"cmd\":\"" + tinyjson::escape(z.cmd) + "\",\"arg\":\"" + tinyjson::escape(z.arg) + "\"}";
    }
    j += std::string("]") + (motion ? ",\"motion\":true" : "") + g_pic_json + "}"; // (motion: a visual is shown, the page asks more often)
    g_pic_json.clear(); // (one screen only: the next one names its picture again)
    g_screen_json.swap(j);
}

bool picture_has(const std::string& key) {
    std::lock_guard<std::mutex> lk(g_mu);
    for (const auto& p : g_pics)
        if (p.first == key && !p.second.empty()) return true;
    return false;
}

void picture_store(const std::string& key, const std::string& png) {
    std::lock_guard<std::mutex> lk(g_mu);
    for (const auto& p : g_pics)
        if (p.first == key) return;
    g_pics.emplace_back(key, png);
    while (g_pics.size() > 10) g_pics.pop_front();
}

void set_picture(bool active, int x, int y, int w, int h, const std::string& key) {
    std::lock_guard<std::mutex> lk(g_mu);
    g_pic_json = active ? ",\"image\":{\"x\":" + std::to_string(x) + ",\"y\":" + std::to_string(y) + ",\"w\":" + std::to_string(w) +
            ",\"h\":" + std::to_string(h) + ",\"key\":\"" + tinyjson::escape(key) + "\"}"
                        : std::string();
}

void set_status(const std::vector<std::pair<std::string, std::string>>& kv) {
    std::string j = "{";
    for (size_t i = 0; i < kv.size(); ++i) j += (i ? ",\"" : "\"") + tinyjson::escape(kv[i].first) + "\":\"" + tinyjson::escape(kv[i].second) + "\"";
    j += "}";
    std::lock_guard<std::mutex> lk(g_mu);
    g_status_json.swap(j);
}

} // namespace mousiki::remote::net

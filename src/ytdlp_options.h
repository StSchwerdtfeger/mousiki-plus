#pragma once
// The yt-dlp switches of Settings -> GENERAL -> YT-DLP. YouTube changes what it hands out to each client every few weeks (SABR-only streams,
// sign-in demands), so a download that worked yesterday can fail today. These switches let the person take an argument out of the commands
// Mousiki starts, or add the browser's cookies. The App copies the settings here every frame; the code that starts yt-dlp (on other threads) reads
// them. Defaults = what Mousiki always did.
#include <atomic>
#include <string>
#include <vector>

namespace mousiki::ytdlp_opts {

struct State {
    std::atomic<bool> android{true};   // --extractor-args youtube:player_client=android;player_skip=webpage,configs,js
    std::atomic<bool> ipv4{true};      // -4
    std::atomic<bool> format{true};    // -f bestaudio/best (audio downloads)
    std::atomic<bool> retry{true};     // a failed download is tried again with yt-dlp's own clients, then without the forced format
    std::atomic<int> cookies{0};       // 0 = none, else the browser of cookie_browser()
};
inline State& state() {
    static State s;
    return s;
}

inline constexpr int kCookieBrowsers = 6;
// 0 = off (no cookies); 1.. = the browsers yt-dlp's --cookies-from-browser knows (the names it takes).
inline const char* cookie_browser(int i) {
    static const char* const names[] = {"off", "firefox", "chrome", "chromium", "edge", "brave", "safari"};
    return names[i < 0 ? 0 : i > kCookieBrowsers ? kCookieBrowsers : i];
}

inline void set(bool android, bool ipv4, bool format, bool retry, int cookies) {
    State& s = state();
    s.android = android;
    s.ipv4 = ipv4;
    s.format = format;
    s.retry = retry;
    s.cookies = cookies < 0 ? 0 : cookies > kCookieBrowsers ? kCookieBrowsers : cookies;
}

// "-4" or nothing: for the commands that have no other switch.
inline std::vector<std::string> ipv4_args() { return state().ipv4.load() ? std::vector<std::string>{"-4"} : std::vector<std::string>{}; }
inline std::vector<std::string> android_args() {
    return state().android.load() ? std::vector<std::string>{"--extractor-args", "youtube:player_client=android;player_skip=webpage,configs,js"}
                                  : std::vector<std::string>{};
}
inline std::vector<std::string> cookie_args() {
    const int c = state().cookies.load();
    return c > 0 ? std::vector<std::string>{"--cookies-from-browser", cookie_browser(c)} : std::vector<std::string>{};
}
inline std::vector<std::string> format_args() { return state().format.load() ? std::vector<std::string>{"-f", "bestaudio/best"} : std::vector<std::string>{}; }
// {"yt-dlp", ["-4"], rest...}
inline std::vector<std::string> command(const std::vector<std::string>& rest) {
    std::vector<std::string> v = {"yt-dlp"};
    for (const std::string& a : ipv4_args()) v.push_back(a);
    v.insert(v.end(), rest.begin(), rest.end());
    return v;
}

} // namespace mousiki::ytdlp_opts

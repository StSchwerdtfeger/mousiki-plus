#include "sys_info.h"

#include "app_dirs.h"
#if !defined(MOUSIKI_RADIO_ONLY)
#include "app_internal.h" // locate_script()
#endif
#include "milkdrop.h"
#include "path_utf8.h"
#include "process_util.h"
#include "scope_sdl.h"
#include "version.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <system_error>
#include <thread>

#if defined(_WIN32)
#include "win_compat.h"
#include <windows.h>
#else
#include <sys/ioctl.h>
#include <sys/utsname.h>
#include <unistd.h>
#endif
#if defined(__APPLE__)
#include <mach-o/dyld.h>
#endif

#ifndef MOUSIKI_MINIAUDIO_VERSION
#define MOUSIKI_MINIAUDIO_VERSION "?"
#endif
#ifndef MOUSIKI_CHROMAPRINT_VERSION
#define MOUSIKI_CHROMAPRINT_VERSION "?"
#endif
#ifndef MOUSIKI_KISSFFT_VERSION
#define MOUSIKI_KISSFFT_VERSION "?"
#endif
#ifndef MOUSIKI_MINIZ_VERSION
#define MOUSIKI_MINIZ_VERSION "?"
#endif
#ifndef MOUSIKI_STB_TRUETYPE_VERSION
#define MOUSIKI_STB_TRUETYPE_VERSION "?"
#endif

namespace mousiki {

namespace fs = std::filesystem;

namespace {

void line(std::string& out, const std::string& label, const std::string& value) {
    out += "  " + label + std::string(label.size() < 16 ? 16 - label.size() : 1, ' ') + value + "\n";
}

// The first line a program prints for its version ("" when it does not run). Not run_capture(): that writes all of it into the log.
std::string first_line(const Args& args) {
    std::unique_ptr<ChildProcess> child = spawn_capture(args, /*merge_stderr=*/true);
    if (!child) return "";
    std::array<char, 1024> buf{};
    std::string out;
    for (std::ptrdiff_t got; (got = child->read(buf.data(), buf.size())) > 0;)
        if (out.size() < 4096) out.append(buf.data(), static_cast<size_t>(got));
    if (child->wait() != 0) return "";
    out = out.substr(0, out.find('\n'));
    while (!out.empty() && (out.back() == '\r' || out.back() == ' ')) out.pop_back();
    if (out.size() > 90) out.resize(90);
    return out;
}

// "version  (path)" of a program on the PATH (or next to Mousiki), "not found" + what is left out without it.
std::string tool(const std::string& name, const std::string& version_arg, const std::string& without) {
    const std::string path = resolve_program(name);
    if (path.empty()) return "not found -- " + without;
    const std::string v = first_line({path, version_arg});
    return (v.empty() ? std::string("does not answer") : v) + "  [" + path + "]";
}

fs::path own_path() {
#if defined(_WIN32)
    const std::string exe = win_executable_path();
    return exe.empty() ? fs::path() : path_from_utf8(exe);
#elif defined(__APPLE__)
    char buf[4096];
    uint32_t size = sizeof buf;
    std::error_code ec;
    return _NSGetExecutablePath(buf, &size) == 0 ? fs::canonical(fs::path(buf), ec) : fs::path();
#else
    std::error_code ec;
    return fs::read_symlink("/proc/self/exe", ec);
#endif
}

std::string os_text() {
#if defined(_WIN32)
    // (RtlGetVersion: GetVersionEx answers "Windows 8" to a program without a manifest entry)
    std::string v = "Windows";
    using Fn = LONG(WINAPI*)(OSVERSIONINFOW*);
    if (HMODULE nt = GetModuleHandleW(L"ntdll.dll"))
        if (auto fn = reinterpret_cast<Fn>(reinterpret_cast<void*>(GetProcAddress(nt, "RtlGetVersion")))) {
            OSVERSIONINFOW o{};
            o.dwOSVersionInfoSize = sizeof o;
            if (fn(&o) == 0)
                v = std::string("Windows ") + (o.dwMajorVersion == 10 && o.dwBuildNumber >= 22000 ? "11" : std::to_string(o.dwMajorVersion)) + " (build " +
                    std::to_string(o.dwBuildNumber) + ")";
        }
    return v;
#else
    utsname u{};
    std::string kernel = uname(&u) == 0 ? std::string(u.sysname) + " " + u.release : std::string("unknown");
#if defined(__APPLE__)
    const std::string mac = first_line({"sw_vers", "-productVersion"});
    return mac.empty() ? kernel : "macOS " + mac + " (" + kernel + ")";
#else
    std::ifstream in("/etc/os-release");
    for (std::string l; std::getline(in, l);)
        if (l.rfind("PRETTY_NAME=", 0) == 0) {
            std::string n = l.substr(12);
            n.erase(std::remove(n.begin(), n.end(), '"'), n.end());
            return n + " (" + kernel + ")";
        }
    return kernel;
#endif
#endif
}

const char* arch_text() {
#if defined(__x86_64__) || defined(_M_X64)
    return "x86_64";
#elif defined(__aarch64__) || defined(_M_ARM64)
    return "arm64";
#elif defined(__i386__) || defined(_M_IX86)
    return "x86";
#else
    return "other";
#endif
}

std::string compiler_text() {
#if defined(__clang__)
    return std::string("Clang ") + __clang_version__;
#elif defined(_MSC_VER)
    return "MSVC " + std::to_string(_MSC_VER / 100) + "." + std::to_string(_MSC_VER % 100);
#elif defined(__GNUC__)
    return std::string("GCC ") + __VERSION__;
#else
    return "unknown";
#endif
}

std::string env_of(const char* name) {
    const char* v = std::getenv(name);
    return v ? std::string(v) : std::string();
}

std::string terminal_text() {
    std::string t;
    if (!env_of("WT_SESSION").empty()) t = "Windows Terminal";
    else if (!env_of("KITTY_WINDOW_ID").empty()) t = "kitty";
    else if (!env_of("TERM_PROGRAM").empty()) t = env_of("TERM_PROGRAM") + (env_of("TERM_PROGRAM_VERSION").empty() ? "" : " " + env_of("TERM_PROGRAM_VERSION"));
    else if (!env_of("KONSOLE_VERSION").empty()) t = "Konsole " + env_of("KONSOLE_VERSION");
    else t = "unknown";
    if (!env_of("TERM").empty()) t += ", TERM=" + env_of("TERM");
    if (!env_of("COLORTERM").empty()) t += ", COLORTERM=" + env_of("COLORTERM");
    if (!env_of("TMUX").empty()) t += ", inside tmux";
    if (!env_of("SSH_CONNECTION").empty()) t += ", over SSH";
    int cols = 0, rows = 0;
#if defined(_WIN32)
    CONSOLE_SCREEN_BUFFER_INFO b{};
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &b)) {
        cols = b.srWindow.Right - b.srWindow.Left + 1;
        rows = b.srWindow.Bottom - b.srWindow.Top + 1;
    }
#else
    winsize w{};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0) {
        cols = w.ws_col;
        rows = w.ws_row;
    }
#endif
    if (cols > 0 && rows > 0) t += ", " + std::to_string(cols) + " x " + std::to_string(rows);
    return t;
}

std::string sdl_text() {
    sdl::Api a;
    std::string err;
    if (!sdl::load(a, &err) || !a.GetVersion) return "not found -- no extra windows (oscilloscope, spectrogram, MilkDrop, Chladni, video)";
    sdl::Version v{};
    a.GetVersion(&v);
    return std::to_string(v.major) + "." + std::to_string(v.minor) + "." + std::to_string(v.patch);
}

#if !defined(MOUSIKI_RADIO_ONLY) // (the radio built on its own has no helper scripts)
std::string script_text(const char* name) {
    const fs::path p = locate_script(name);
    std::error_code ec;
    return !p.empty() && fs::exists(p, ec) ? "found  [" + path_utf8(p.parent_path()) + "]" : std::string("not found");
}
#endif

} // namespace

std::string system_info_text(const std::vector<std::pair<std::string, std::string>>& running) {
    std::string o = std::string("Mousiki Plus v") + MOUSIKI_VERSION + "\n";
#if defined(NDEBUG)
    const char* build = "release";
#else
    const char* build = "debug";
#endif
#if defined(_MSVC_LANG)
    const long standard = _MSVC_LANG; // (__cplusplus stays at C++98 in MSVC without /Zc:__cplusplus)
#else
    const long standard = __cplusplus;
#endif
    line(o, "build", compiler_text() + ", C++" + std::to_string(standard / 100 % 100) + ", " + arch_text() + ", " + build);
    line(o, "program", path_utf8(own_path()));
    line(o, "settings", path_utf8(app_dirs::config()));
    line(o, "cache", path_utf8(app_dirs::cache()));

    o += "\nSystem\n";
    line(o, "system", os_text());
    line(o, "processor", std::to_string(std::thread::hardware_concurrency()) + " threads");
    if (const long long mb = physical_memory_mb(); mb > 0) line(o, "memory", std::to_string(mb) + " MB");
    line(o, "terminal", terminal_text());

    if (!running.empty()) {
        o += "\nThis session\n";
        for (const auto& r : running) line(o, r.first, r.second);
    }

    o += "\nPrograms Mousiki calls\n";
    line(o, "ffmpeg", tool("ffmpeg", "-version", "Opus playback, metadata and conversion need it"));
    line(o, "ffprobe", tool("ffprobe", "-version", "metadata and durations need it"));
    line(o, "yt-dlp", tool("yt-dlp", "--version", "no downloads / YouTube"));
    line(o, "deno", tool("deno", "--version", "yt-dlp may need it for YouTube"));
    const Args py = python_command();
    std::string pv;
    if (!py.empty()) {
        Args a = py;
        a.push_back("--version");
        pv = first_line(a);
    }
    line(o, "python", pv.empty() ? std::string("not found -- no lyrics / meta data lookup") : pv + "  [" + py.front() + "]");
    line(o, "curl", tool("curl", "--version", "no scrobbling"));
    line(o, "sidplayfp", tool("sidplayfp", "-v", "no SID files"));

    o += "\nLibraries loaded when needed\n";
    line(o, "SDL2", sdl_text());
    line(o, "projectM", Milkdrop::library_info());

    o += "\nLibraries built in\n";
    line(o, "miniaudio", MOUSIKI_MINIAUDIO_VERSION);
    line(o, "Chromaprint", MOUSIKI_CHROMAPRINT_VERSION);
    line(o, "KISS FFT", MOUSIKI_KISSFFT_VERSION);
    line(o, "miniz", MOUSIKI_MINIZ_VERSION);
    line(o, "stb_truetype", MOUSIKI_STB_TRUETYPE_VERSION);

#if !defined(MOUSIKI_RADIO_ONLY)
    o += "\nHelper scripts\n";
    line(o, "fetch_meta.py", script_text("fetch_meta.py"));
    line(o, "check_update.py", script_text("check_update.py"));
#endif
    return o;
}

} // namespace mousiki

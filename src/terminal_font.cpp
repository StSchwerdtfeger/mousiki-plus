// Mousiki's own terminal font (see terminal_font.h).
#include "terminal_font.h"
#include "task_owner.h"
#include "path_utf8.h"
#include "process_util.h"
#include "tiny_json.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <atomic>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <future>
#include <iostream>
#include <mutex>
#include <set>
#include <sstream>
#include <thread>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace fs = std::filesystem;

namespace mousiki::terminal_font {

namespace {

#include "corner_font_data.inc"   // kCornerFontData: the font "Mousiki Corners" (see make_corner_font.py)
#include "mono_font_data.inc"     // kMonoFontRegular, kMonoFontBold: the font "Mousiki Mono" (see make_mono_font.py)

std::atomic<bool> g_corner_wanted{false};   // some frame in view asks for the thick round corners
std::atomic<bool> g_corner_ready{false};    // ... and the font file is in place
std::mutex g_corner_mu;                     // guards the install and the two values below
bool g_applied_once = false;                // apply() ran: its font and launcher are kept to run it again
std::string g_last_font, g_last_launcher;

std::string trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

std::string getenv_str(const char* k) {
    const char* v = std::getenv(k);
    return v ? std::string(v) : std::string();
}

// Where the user's own fonts live (no administrator rights needed): "" when unknown.
fs::path corner_font_dir() {
#if defined(_WIN32)
    const std::string base = getenv_str("LOCALAPPDATA");
    return base.empty() ? fs::path() : path_from_utf8(base) / "Microsoft" / "Windows" / "Fonts";
#elif defined(__APPLE__)
    const std::string home = getenv_str("HOME");
    return home.empty() ? fs::path() : path_from_utf8(home) / "Library" / "Fonts";
#else
    const std::string xdg = getenv_str("XDG_DATA_HOME"), home = getenv_str("HOME");
    if (!xdg.empty()) return path_from_utf8(xdg) / "fonts";
    return home.empty() ? fs::path() : path_from_utf8(home) / ".local" / "share" / "fonts";
#endif
}

#if defined(_WIN32) || defined(__APPLE__)
std::mutex g_mu;
#endif
// what restore() has to undo
#if defined(__APPLE__)
bool g_mac_changed = false;            // Terminal.app: the window's font was set ...
std::string g_mac_tty, g_mac_old_name; // ... on this tty, it had this font ...
std::string g_mac_old_size;            // ... at this size
bool g_iterm_switched = false;         // iTerm2: the tab is on the "Mousiki" profile
#endif
#if defined(_WIN32)
bool g_con_changed = false;            // Windows console: the window's font was set, this was the old one
CONSOLE_FONT_INFOEX g_con_old{};
#endif

#if defined(__APPLE__)
// The PostScript name of every monospace family (Terminal.app and iTerm2 want PostScript names): family -> name.
std::vector<std::pair<std::string, std::string>> mac_font_table() {
    static const char* const kScript = "use framework \"AppKit\"\n"
                                       "use scripting additions\n"
                                       "set fm to current application's NSFontManager's sharedFontManager()\n"
                                       "set names to (fm's availableFontNamesWithTraits:1024) as list\n"      // 1024 = NSFixedPitchFontMask
                                       "set out to {}\n"
                                       "repeat with n in names\n"
                                       "  set f to (current application's NSFont's fontWithName:n |size|:12)\n"
                                       "  if f is not missing value then set end of out to ((f's familyName()) as text) & tab & (n as text)\n"
                                       "end repeat\n"
                                       "set AppleScript's text item delimiters to linefeed\n"
                                       "return out as text\n";
    std::vector<std::pair<std::string, std::string>> rows;
    const ProcResult r = run_capture({"/usr/bin/osascript", "-e", kScript});
    if (!r.ok()) return rows;
    std::istringstream in(r.out);
    std::string line;
    while (std::getline(in, line)) {
        const size_t t = line.find('\t');
        if (t == std::string::npos) continue;
        rows.emplace_back(trim(line.substr(0, t)), trim(line.substr(t + 1)));
    }
    return rows;
}

// The PostScript name for a family: its "-Regular" member, else one without a style, else the shortest name; else a guess.
std::string mac_postscript_name(const std::string& family) {
    std::string best;
    for (const auto& [fam, ps] : mac_font_table()) {
        if (fam != family) continue;
        const bool regular = ps.size() > 8 && ps.compare(ps.size() - 8, 8, "-Regular") == 0;
        if (regular) return ps;
        if (best.empty() || (ps.find('-') == std::string::npos && best.find('-') != std::string::npos) || ps.size() < best.size()) best = ps;
    }
    return best.empty() ? guess_postscript_name(family) : best;
}

std::string own_tty() {
    const char* t = ttyname(STDOUT_FILENO);
    if (!t) t = ttyname(STDIN_FILENO);
    return t ? std::string(t) : std::string();
}

// Sets the font of the Terminal.app tab on `tty`; prints "old name<TAB>old size" (empty when the tab was not found).
const char* kMacSetScript = "on run argv\n"
                            "  set ttyName to item 1 of argv\n"
                            "  set fontName to item 2 of argv\n"
                            "  tell application \"Terminal\"\n"
                            "    repeat with w in windows\n"
                            "      repeat with t in tabs of w\n"
                            "        if tty of t is ttyName then\n"
                            "          set oldName to font name of t\n"
                            "          set oldSize to font size of t\n"
                            "          set font name of t to fontName\n"
                            "          return oldName & tab & (oldSize as text)\n"
                            "        end if\n"
                            "      end repeat\n"
                            "    end repeat\n"
                            "  end tell\n"
                            "  return \"\"\n"
                            "end run\n";
const char* kMacRestoreScript = "on run argv\n"
                                "  tell application \"Terminal\"\n"
                                "    repeat with w in windows\n"
                                "      repeat with t in tabs of w\n"
                                "        if tty of t is (item 1 of argv) then\n"
                                "          set font name of t to (item 2 of argv)\n"
                                "          try\n"
                                "            set font size of t to ((item 3 of argv) as number)\n"
                                "          end try\n"
                                "        end if\n"
                                "      end repeat\n"
                                "    end repeat\n"
                                "  end tell\n"
                                "end run\n";

fs::path iterm_profile_file() { return fs::path(getenv_str("HOME")) / "Library" / "Application Support" / "iTerm2" / "DynamicProfiles" / "mousiki.json"; }
#endif

#if defined(_WIN32)
std::wstring widen(const std::string& s) {
    if (s.empty()) return std::wstring();
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
    return w;
}
std::string narrow_w(const std::wstring& w) {
    if (w.empty()) return std::string();
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(static_cast<size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), s.data(), n, nullptr, nullptr);
    return s;
}
int CALLBACK enum_font(const LOGFONTW* lf, const TEXTMETRICW*, DWORD type, LPARAM out) {
    if ((lf->lfPitchAndFamily & 0x3) == FIXED_PITCH && (type & TRUETYPE_FONTTYPE) && lf->lfFaceName[0] != L'@')
        reinterpret_cast<std::set<std::string>*>(out)->insert(narrow_w(lf->lfFaceName));
    return 1;
}
fs::path wt_fragment_file() {
    return fs::path(widen(getenv_str("LOCALAPPDATA"))) / L"Microsoft" / L"Windows Terminal" / L"Fragments" / L"Mousiki" / L"mousiki.json";
}
// The settings.json files of Windows Terminal (Store, Preview, Canary, unpackaged), in the order tried.
std::vector<fs::path> wt_settings_files() {
    const std::wstring base = widen(getenv_str("LOCALAPPDATA"));
    std::vector<fs::path> v;
    if (base.empty()) return v;
    const fs::path root(base);
    v.push_back(root / L"Packages" / L"Microsoft.WindowsTerminal_8wekyb3d8bbwe" / L"LocalState" / L"settings.json");
    v.push_back(root / L"Packages" / L"Microsoft.WindowsTerminalPreview_8wekyb3d8bbwe" / L"LocalState" / L"settings.json");
    v.push_back(root / L"Packages" / L"Microsoft.WindowsTerminalCanary_8wekyb3d8bbwe" / L"LocalState" / L"settings.json");
    v.push_back(root / L"Microsoft" / L"Windows Terminal" / L"settings.json");
    return v;
}
// Windows Terminal reads its fragments (the "Mousiki" profile) only when it loads its settings. It reloads them whenever settings.json
// changes, so after the profile changed this sets the file's "last written" time to now: the running window then reloads, and a
// window on the Mousiki profile takes the new font at once. A bare change of the time is not always reported, so the same bytes are
// written to a new file next to it that then replaces settings.json in one step: the user's settings are never half written, and
// if anything fails the file is left as it is (then only its time is set). Store, Preview, Canary and unpackaged installs.
void wt_poke_reload() {
    for (const fs::path& f : wt_settings_files()) {
        std::error_code ec;
        if (!fs::exists(f, ec)) continue;
        {
            std::string text;
            {
                std::ifstream in(f, std::ios::binary);
                std::ostringstream ss;
                ss << in.rdbuf();
                text = ss.str();
            }
            if (!text.empty() && text.size() < (4u << 20)) {
                fs::path tmp = f;
                tmp += L".mousiki-tmp";
                bool wrote = false;
                {
                    std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
                    if (out) {
                        out << text;
                        out.close();
                        wrote = static_cast<bool>(out);
                    }
                }
                if (wrote && MoveFileExW(tmp.c_str(), f.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) continue;
                fs::remove(tmp, ec);
            }
        }
        HANDLE h = CreateFileW(f.c_str(), FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h == INVALID_HANDLE_VALUE) continue;
        FILETIME ft;
        GetSystemTimeAsFileTime(&ft);
        SetFileTime(h, nullptr, nullptr, &ft);
        CloseHandle(h);
    }
}
// Writes `json` to `f` when it differs ("" removes the file); true if the file changed.
bool wt_sync_file(const fs::path& f, const std::string& json) {
    std::error_code ec;
    std::string old;
    {
        std::ifstream in(f, std::ios::binary);
        std::ostringstream ss;
        ss << in.rdbuf();
        old = ss.str();
    }
    if (json.empty()) {
        if (!fs::exists(f, ec)) return false;
        return fs::remove(f, ec);
    }
    if (old == json) return false;
    fs::create_directories(f.parent_path(), ec);
    std::ofstream out(f, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out << json;
    return true;
}
// The launcher next to the program folder (installed / portable: <dir>\mousiki.cmd, the program in <dir>\app), else the program.
std::string own_launcher() {
    wchar_t buf[MAX_PATH * 2];
    const DWORD n = GetModuleFileNameW(nullptr, buf, static_cast<DWORD>(sizeof buf / sizeof buf[0]));
    if (n == 0) return "";
    const fs::path exe(std::wstring(buf, n));
    std::error_code ec;
    const fs::path cmd = exe.parent_path().parent_path() / L"mousiki.cmd";
    if (fs::exists(cmd, ec)) return path_utf8(cmd);
    return path_utf8(exe);
}
#endif

} // namespace

Host detect_host() {
#if defined(_WIN32)
    return getenv_str("WT_SESSION").empty() ? Host::WinConsole : Host::WindowsTerminal;
#else
    const std::string prog = getenv_str("TERM_PROGRAM");
    if (prog == "Apple_Terminal") return Host::AppleTerminal;
    if (prog == "iTerm.app") return Host::ITerm2;
    if (!getenv_str("WT_SESSION").empty()) return Host::WindowsTerminal;   // WSL inside Windows Terminal
    return Host::Other;
#endif
}

const char* host_name(Host h) {
    switch (h) {
        case Host::AppleTerminal: return "Terminal";
        case Host::ITerm2: return "iTerm2";
        case Host::WindowsTerminal: return "Windows Terminal";
        case Host::WinConsole: return "the console window";
        case Host::Other: break;
    }
    return "this terminal";
}

std::vector<std::string> parse_fc_list(const std::string& out) {
    std::set<std::string> fams;
    std::istringstream in(out);
    std::string line;
    while (std::getline(in, line)) {
        const std::string first = trim(line.substr(0, line.find(',')));   // fc-list gives "Family,Localized Family"
        if (!first.empty()) fams.insert(first);
    }
    return std::vector<std::string>(fams.begin(), fams.end());
}

std::vector<std::string> list_monospace_fonts() {
    std::set<std::string> fams;
#if defined(_WIN32)
    HDC dc = GetDC(nullptr);
    if (dc) {
        LOGFONTW lf{};
        lf.lfCharSet = DEFAULT_CHARSET;
        EnumFontFamiliesExW(dc, &lf, enum_font, reinterpret_cast<LPARAM>(&fams), 0);
        ReleaseDC(nullptr, dc);
    }
#elif defined(__APPLE__)
    for (const auto& row : mac_font_table()) fams.insert(row.first);
#else
    const ProcResult r = run_capture({"fc-list", ":spacing=mono", "family"});
    if (r.ok())
        for (const std::string& f : parse_fc_list(r.out)) fams.insert(f);
#endif
    return std::vector<std::string>(fams.begin(), fams.end());
}

std::string guess_postscript_name(const std::string& family) {
    std::string s;
    for (char c : family)
        if (c != ' ') s += c;
    return s + "-Regular";
}

namespace {
// SHA-1 (RFC 3174) of `data`: 20 bytes.
std::array<unsigned char, 20> sha1(const std::string& data) {
    uint32_t h[5] = {0x67452301u, 0xEFCDAB89u, 0x98BADCFEu, 0x10325476u, 0xC3D2E1F0u};
    std::string m = data;
    const uint64_t bits = static_cast<uint64_t>(data.size()) * 8;
    m += static_cast<char>(0x80);
    while (m.size() % 64 != 56) m += '\0';
    for (int i = 7; i >= 0; --i) m += static_cast<char>((bits >> (i * 8)) & 0xFF);
    auto rol = [](uint32_t v, int n) { return (v << n) | (v >> (32 - n)); };
    for (size_t off = 0; off < m.size(); off += 64) {
        uint32_t w[80];
        for (int i = 0; i < 16; ++i)
            w[i] = (static_cast<uint32_t>(static_cast<unsigned char>(m[off + i * 4])) << 24) |
                (static_cast<uint32_t>(static_cast<unsigned char>(m[off + i * 4 + 1])) << 16) |
                (static_cast<uint32_t>(static_cast<unsigned char>(m[off + i * 4 + 2])) << 8) |
                static_cast<uint32_t>(static_cast<unsigned char>(m[off + i * 4 + 3]));
        for (int i = 16; i < 80; ++i) w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
        for (int i = 0; i < 80; ++i) {
            uint32_t f, k;
            if (i < 20) {
                f = (b & c) | (~b & d);
                k = 0x5A827999u;
            } else if (i < 40) {
                f = b ^ c ^ d;
                k = 0x6ED9EBA1u;
            } else if (i < 60) {
                f = (b & c) | (b & d) | (c & d);
                k = 0x8F1BBCDCu;
            } else {
                f = b ^ c ^ d;
                k = 0xCA62C1D6u;
            }
            const uint32_t t = rol(a, 5) + f + e + k + w[i];
            e = d;
            d = c;
            c = rol(b, 30);
            b = a;
            a = t;
        }
        h[0] += a;
        h[1] += b;
        h[2] += c;
        h[3] += d;
        h[4] += e;
    }
    std::array<unsigned char, 20> out{};
    for (int i = 0; i < 5; ++i)
        for (int j = 0; j < 4; ++j) out[static_cast<size_t>(i * 4 + j)] = static_cast<unsigned char>((h[i] >> (24 - j * 8)) & 0xFF);
    return out;
}
std::string utf16le_ascii(const std::string& s) {   // (names are plain ASCII here: "Mousiki")
    std::string o;
    for (char c : s) {
        o += c;
        o += '\0';
    }
    return o;
}
std::array<unsigned char, 16> uuid5(const std::array<unsigned char, 16>& ns, const std::string& name) {
    std::string in(reinterpret_cast<const char*>(ns.data()), 16);
    in += name;
    const auto d = sha1(in);
    std::array<unsigned char, 16> u{};
    for (size_t i = 0; i < 16; ++i) u[i] = d[i];
    u[6] = static_cast<unsigned char>((u[6] & 0x0F) | 0x50);
    u[8] = static_cast<unsigned char>((u[8] & 0x3F) | 0x80);
    return u;
}
} // namespace

std::string wt_fragment_profile_guid(const std::string& fragment, const std::string& profile) {
    // Windows Terminal's namespace for the profiles of fragments: {f65ddb7e-706b-4499-8a50-40313caf510a}
    const std::array<unsigned char, 16> terminal_ns = {0xf6, 0x5d, 0xdb, 0x7e, 0x70, 0x6b, 0x44, 0x99, 0x8a, 0x50, 0x40, 0x31, 0x3c, 0xaf, 0x51, 0x0a};
    const auto app = uuid5(terminal_ns, utf16le_ascii(fragment));
    const auto u = uuid5(app, utf16le_ascii(profile));
    char b[48];
    std::snprintf(b, sizeof b, "{%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x}", u[0], u[1], u[2], u[3], u[4], u[5], u[6], u[7], u[8],
                  u[9], u[10], u[11], u[12], u[13], u[14], u[15]);
    return b;
}

std::string wt_fragment_json(const std::string& font, const std::string& commandline, const std::string& icon, bool retrowave) {
    std::string j = "{\n  \"profiles\": [\n    {\n      \"name\": \"Mousiki\",\n";
    j += "      \"commandline\": \"" + tinyjson::escape(commandline) + "\",\n";
    if (!icon.empty()) j += "      \"icon\": \"" + tinyjson::escape(icon) + "\",\n";
    if (!font.empty() && font != kTerminalDefault) j += "      \"font\": { \"face\": \"" + tinyjson::escape(font) + "\" },\n";
    if (retrowave) j += std::string("      \"colorScheme\": \"") + kWtSchemeName + "\",\n";
    j += "      \"hidden\": false\n    }\n  ]";
    if (retrowave) {   // (the colours of Mousiki's own look: black, "green" = grey for the status lines)
        j += std::string(",\n  \"schemes\": [\n    {\n      \"name\": \"") + kWtSchemeName +
            "\",\n"
            "      \"background\": \"#000000\", \"foreground\": \"#46BDFF\",\n"
            "      \"cursorColor\": \"#FFFFFF\", \"selectionBackground\": \"#FFFFFF\",\n"
            "      \"black\": \"#181A1F\", \"red\": \"#FF16B0\", \"green\": \"#929292\", \"yellow\": \"#FCEE54\",\n"
            "      \"blue\": \"#46BDFF\", \"purple\": \"#FF92DF\", \"cyan\": \"#DF81FC\", \"white\": \"#FFFFFF\",\n"
            "      \"brightBlack\": \"#FF16B0\", \"brightRed\": \"#F85353\", \"brightGreen\": \"#FCEE54\", \"brightYellow\": \"#FFFFFF\",\n"
            "      \"brightBlue\": \"#46BDFF\", \"brightPurple\": \"#FF92DF\", \"brightCyan\": \"#FF901F\", \"brightWhite\": \"#FFFFFF\"\n"
            "    }\n  ]";
    }
    j += "\n}\n";
    return j;
}

std::string iterm_profile_json(const std::string& ps, int size, const std::string& parent) {
    const std::string f = tinyjson::escape(ps) + " " + std::to_string(size);
    std::string j = "{\n  \"Profiles\": [\n    {\n";
    j += "      \"Name\": \"Mousiki\",\n      \"Guid\": \"io.github.mousiki.font-profile\",\n";
    if (!parent.empty()) j += "      \"Dynamic Profile Parent Name\": \"" + tinyjson::escape(parent) + "\",\n";
    j += "      \"Normal Font\": \"" + f + "\",\n      \"Non Ascii Font\": \"" + f + "\",\n      \"Use Non-ASCII Font\": false\n";
    j += "    }\n  ]\n}\n";
    return j;
}

static std::string apply_impl(const std::string& font_in, const std::string& launcher_in) {
    const std::string font = trim(font_in).empty() ? std::string(kDefaultFont) : trim(font_in);
    const bool none = font == kTerminalDefault;
    const Host host = detect_host();
    if (font == kMonoFontFamily) install_mono_font();   // (the font file is in place before a profile or a window names it)
#if defined(_WIN32)
    bool wt_profile_changed = false;
    {   // the Windows Terminal profile "Mousiki" is kept up to date whatever the window is now: the launchers open it
        const std::string launcher = launcher_in.empty() ? own_launcher() : launcher_in;
        if (!launcher.empty() && !getenv_str("LOCALAPPDATA").empty()) {
            std::error_code ec;
            const fs::path ico = path_from_utf8(launcher).parent_path() / "mousiki.ico";
            // (the thick round corners: the main font, then the small font that holds them; listed only when it is installed, else Windows Terminal complains)
            const std::string face = (g_corner_wanted.load() && g_corner_ready.load() && !none) ? font + ", " + kCornerFontFamily : font;
            const std::string json =
                wt_fragment_json(none ? std::string() : face, "\"" + launcher + "\"", fs::exists(ico, ec) ? path_utf8(ico) : std::string());
            if (wt_sync_file(wt_fragment_file(), json)) wt_profile_changed = true; // (written only when it changed: Windows Terminal reloads on every change)
        }
    }
    if (host == Host::WindowsTerminal) {
        if (wt_profile_changed) wt_poke_reload(); // the running window reloads its settings now (and with them the changed profile)
        return "font: Windows Terminal -- the profile \"Mousiki\" (opened by the Mousiki launchers) uses " + std::string(none ? "its own font" : font);
    }
    { // the console window itself
        std::lock_guard<std::mutex> lk(g_mu);
        HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
        CONSOLE_FONT_INFOEX cur{};
        cur.cbSize = sizeof cur;
        if (!GetCurrentConsoleFontEx(out, FALSE, &cur)) return "font: the console window does not tell its font";
        if (none) {
            if (g_con_changed) {
                SetCurrentConsoleFontEx(out, FALSE, &g_con_old);
                g_con_changed = false;
            }
            return "font: the console window's own font";
        }
        if (!g_con_changed) {
            g_con_old = cur;
            g_con_changed = true;
        }
        CONSOLE_FONT_INFOEX want = cur;
        const std::wstring w = widen(font);
        wcsncpy_s(want.FaceName, LF_FACESIZE, w.c_str(), _TRUNCATE);
        want.FontFamily = FF_DONTCARE;
        want.FontWeight = FW_NORMAL;
        if (!SetCurrentConsoleFontEx(out, FALSE, &want)) return "font: the console window refused " + font;
        return "font: " + font + " for this window";
    }
#else
    (void)launcher_in;
    if (host == Host::AppleTerminal) {
#if defined(__APPLE__)
        const std::string tty = own_tty();
        if (tty.empty()) return "font: Terminal window not found";
        background_tasks().spawn("the Terminal font (osascript)",
                                 [font, none, tty]() {   // in the background: macOS may first ask whether Mousiki may control Terminal
                                     if (none) {
                                         std::string name, size;
                                         {
                                             std::lock_guard<std::mutex> lk(g_mu);
                                             if (!g_mac_changed) return;
                                             name = g_mac_old_name;
                                             size = g_mac_old_size;
                                             g_mac_changed = false;
                                         }
                                         run_capture({"/usr/bin/osascript", "-e", kMacRestoreScript, tty, name, size});
                                         return;
                                     }
                                     const ProcResult r = run_capture({"/usr/bin/osascript", "-e", kMacSetScript, tty, mac_postscript_name(font)});
                                     const std::string out = trim(r.out);
                                     const size_t t = out.find('\t');
                                     std::lock_guard<std::mutex> lk(g_mu);
                                     if (r.ok() && t != std::string::npos && !g_mac_changed) {   // the font the window had before Mousiki's first change
                                         g_mac_old_name = out.substr(0, t);
                                         g_mac_old_size = out.substr(t + 1);
                                         g_mac_tty = tty;
                                         g_mac_changed = true;
                                     }
                                 });
        return none ? "font: Terminal's own font again"
                    : "font: " + font + " for this Terminal window (macOS may ask once whether Mousiki may control Terminal)";
#else
        return "font: not available here";
#endif
    }
    if (host == Host::ITerm2) {
#if defined(__APPLE__)
        std::lock_guard<std::mutex> lk(g_mu);
        const std::string own = getenv_str("ITERM_PROFILE");
        if (none) {
            if (g_iterm_switched) {
                std::cout << "\x1b]1337;SetProfile=" << (own.empty() ? "Default" : own) << "\x07" << std::flush;
                g_iterm_switched = false;
            }
            return "font: iTerm2's own profile again";
        }
        const fs::path f = iterm_profile_file();
        const std::string json = iterm_profile_json(mac_postscript_name(font), 13, own);
        std::string old;
        {
            std::ifstream in(f, std::ios::binary);
            std::ostringstream ss;
            ss << in.rdbuf();
            old = ss.str();
        }
        if (old != json) {
            std::error_code ec;
            fs::create_directories(f.parent_path(), ec);
            std::ofstream out(f, std::ios::binary | std::ios::trunc);
            out << json;
            out.close();
            std::this_thread::sleep_for(std::chrono::milliseconds(700));   // iTerm2 reads the new profile file first
        }
        std::cout << "\x1b]1337;SetProfile=Mousiki\x07" << std::flush;
        g_iterm_switched = true;
        return "font: " + font + " (iTerm2 profile \"Mousiki\" for this tab)";
#else
        return "font: not available here";
#endif
    }
    if (host == Host::WindowsTerminal) return "font: Windows Terminal (WSL) -- choose the font in its profile";
    return none ? "font: the terminal's own font"
                : "font: " + font + " -- this terminal does not let programs set its font; choose it in the terminal's settings";
#endif
}

namespace {
std::mutex g_note_mu;
std::string g_note;
} // namespace

std::string apply(const std::string& font, const std::string& launcher) {
    {
        std::lock_guard<std::mutex> lk(g_corner_mu);
        g_applied_once = true;
        g_last_font = font;
        g_last_launcher = launcher;
    }
    const std::string note = apply_impl(font, launcher);
    std::lock_guard<std::mutex> lk(g_note_mu);
    g_note = note;
    return note;
}

namespace {
std::mutex g_corner_err_mu;
std::string g_corner_err; // why the corner font could not be put in place ("" = no problem so far)
std::string corner_fail(const std::string& why) {
    std::lock_guard<std::mutex> lk(g_corner_err_mu);
    g_corner_err = why;
    return why;
}

std::mutex g_mono_mu;
bool g_mono_ready = false;
std::string g_mono_err; // why the font "Mousiki Mono" could not be put in place ("" = no problem so far); guarded by g_mono_mu

// One font file of Mousiki Mono for the user: the file in the user's fonts folder and, on Windows, the user's registry (no administrator rights).
#if !defined(_WIN32) && !defined(__APPLE__)
// fc-cache can take seconds: it runs beside the start, not in it (restore() waits for it at the end). Never destroyed: a static
// destructor that waited here could run after the list of child processes is gone.
std::vector<std::future<void>>& font_cache_jobs() {
    static auto* jobs = new std::vector<std::future<void>>;
    return *jobs;
}
std::mutex g_font_cache_mu;
void refresh_font_cache(const std::string& dir) {
    std::lock_guard<std::mutex> lk(g_font_cache_mu);
    font_cache_jobs().push_back(std::async(std::launch::async, [dir] { run_capture({"fc-cache", "-f", dir}); }));
}
void wait_for_font_cache() {
    std::lock_guard<std::mutex> lk(g_font_cache_mu);
    font_cache_jobs().clear(); // (a future of std::async waits when it goes)
}
#else
void wait_for_font_cache() {}
#endif

std::string install_font_file(const std::string& filename, const unsigned char* data, size_t size, const std::string& reg_name, bool& wrote) {
    const fs::path dir = corner_font_dir();
    if (dir.empty()) return "font Mousiki Mono: no folder for the user's fonts";
    std::error_code ec;
    fs::create_directories(dir, ec);
    if (ec) return "font Mousiki Mono: could not create " + path_utf8(dir) + " (" + ec.message() + ")";
    const fs::path file = dir / filename;
    const bool there = fs::exists(file, ec) && fs::file_size(file, ec) == size;
    if (!there) {
        wrote = true;
        std::ofstream out(file, std::ios::binary | std::ios::trunc);
        out.write(reinterpret_cast<const char*>(data), static_cast<std::streamsize>(size));
        out.close();
        if (!out) return "font Mousiki Mono: could not write " + path_utf8(file) + " (folder not writable, or blocked by a policy or antivirus)";
    }
#if defined(_WIN32)
    HKEY key = nullptr;
    LONG reg =
        RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows NT\\CurrentVersion\\Fonts", 0, nullptr, 0, KEY_SET_VALUE, nullptr, &key, nullptr);
    if (reg == ERROR_SUCCESS) {
        const std::wstring name = widen(reg_name), value = file.wstring();
        reg = RegSetValueExW(key, name.c_str(), 0, REG_SZ, reinterpret_cast<const BYTE*>(value.c_str()),
                             static_cast<DWORD>((value.size() + 1) * sizeof(wchar_t)));
        RegCloseKey(key);
    }
    const int added = AddFontResourceW(file.c_str());
    if (reg != ERROR_SUCCESS && added == 0)
        return "font Mousiki Mono: Windows did not take " + path_utf8(file) + " as a font (registry error " + std::to_string(static_cast<long>(reg)) +
            "; Windows 10 1809 or newer is needed, or a policy blocks fonts)";
#else
    (void)reg_name;
#endif
    return "";
}
} // namespace

// "Mousiki Mono" (Regular and Bold) for this user, once per run; "" when it is there, else why not.
std::string install_mono_font() {
    std::lock_guard<std::mutex> lk(g_mono_mu);
    if (g_mono_ready) return "";
    bool wrote = false; // a font file was new (or changed) this time
    std::string err = install_font_file("MousikiMono-Regular.ttf", kMonoFontRegular, sizeof kMonoFontRegular, "Mousiki Mono (TrueType)", wrote);
    if (err.empty()) err = install_font_file("MousikiMono-Bold.ttf", kMonoFontBold, sizeof kMonoFontBold, "Mousiki Mono Bold (TrueType)", wrote);
    if (!err.empty()) {
        g_mono_err = err + "; the terminal's font is used (get MousikiMono-Regular.ttf from packaging/fonts on GitHub and install it by hand)";
        return g_mono_err;
    }
#if defined(_WIN32)
    DWORD_PTR result = 0;
    SendMessageTimeoutW(HWND_BROADCAST, WM_FONTCHANGE, 0, 0, SMTO_ABORTIFHUNG, 1000, &result);
#elif !defined(__APPLE__)
    const fs::path dir = corner_font_dir();
    if (wrote && !dir.empty()) refresh_font_cache(path_utf8(dir)); // (not at every start: it can take seconds)
#endif
    g_mono_ready = true;
    g_mono_err.clear();
    return "";
}

std::string corner_font_error() {
    std::string e;
    {
        std::lock_guard<std::mutex> lk(g_corner_err_mu);
        e = g_corner_err;
    }
    std::lock_guard<std::mutex> lk(g_mono_mu);
    if (!g_mono_err.empty()) e += (e.empty() ? "" : "; ") + g_mono_err;
    return e;
}

std::string install_corner_font() {
    std::lock_guard<std::mutex> lk(g_corner_mu);
    if (g_corner_ready.load()) return "";
    const fs::path dir = corner_font_dir();
    if (dir.empty()) return corner_fail("corner font: no folder for the user's fonts (the thick corners are drawn thin)");
    std::error_code ec;
    fs::create_directories(dir, ec);
    if (ec) return corner_fail("corner font: could not create " + path_utf8(dir) + " (" + ec.message() + "); the thick corners are drawn thin");
    const fs::path file = dir / "MousikiCorners.ttf";
    const bool there = fs::exists(file, ec) && fs::file_size(file, ec) == sizeof kCornerFontData;
    if (!there) {
        std::ofstream out(file, std::ios::binary | std::ios::trunc);
        out.write(reinterpret_cast<const char*>(kCornerFontData), static_cast<std::streamsize>(sizeof kCornerFontData));
        out.close();
        if (!out)
            return corner_fail("corner font: could not write " + path_utf8(file) +
                               " (folder not writable, or blocked by a policy or antivirus); the thick corners are drawn thin");
    }
#if defined(_WIN32)
    { // a font of this user: its file in the user's fonts folder and a value in the user's registry (Windows 10 1809 and later)
        HKEY key = nullptr;
        LONG reg =
            RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows NT\\CurrentVersion\\Fonts", 0, nullptr, 0, KEY_SET_VALUE, nullptr, &key, nullptr);
        if (reg == ERROR_SUCCESS) {
            const std::wstring value = file.wstring();
            reg = RegSetValueExW(key, L"Mousiki Corners (TrueType)", 0, REG_SZ, reinterpret_cast<const BYTE*>(value.c_str()),
                                 static_cast<DWORD>((value.size() + 1) * sizeof(wchar_t)));
            RegCloseKey(key);
        }
        const int added = AddFontResourceW(file.c_str());
        if (reg != ERROR_SUCCESS && added == 0)
            return corner_fail("corner font: Windows did not take " + path_utf8(file) + " as a font (registry error " + std::to_string(static_cast<long>(reg)) +
                               "; Windows 10 1809 or newer is needed, or a policy blocks fonts); the thick corners are drawn thin");
        DWORD_PTR result = 0;
        SendMessageTimeoutW(HWND_BROADCAST, WM_FONTCHANGE, 0, 0, SMTO_ABORTIFHUNG, 1000, &result);
    }
#elif !defined(__APPLE__)
    if (!there) refresh_font_cache(path_utf8(dir));   // (fontconfig finds the font by itself later anyway; this is quicker)
#endif
    g_corner_ready = true;
    corner_fail(""); // (an earlier try failed, this one worked)
    return "";
}

bool corner_font_ready() { return g_corner_ready.load(); }

void use_corner_font(bool wanted) {
    if (g_corner_wanted.load() == wanted) return;
    if (wanted) install_corner_font();
    g_corner_wanted = wanted;
    std::string font, launcher;
    bool again = false;
    {
        std::lock_guard<std::mutex> lk(g_corner_mu);
        again = g_applied_once;
        font = g_last_font;
        launcher = g_last_launcher;
    }
    if (again) mousiki::terminal_font::apply(font, launcher); // (Windows Terminal's profile lists the small font now, or not any more)
}

std::string last_note() {
    std::string note;
    {
        std::lock_guard<std::mutex> lk(g_note_mu);
        note = g_note;
    }
    const std::string err = corner_font_error();
    if (!err.empty()) note += (note.empty() ? "" : "; ") + err;
    return note;
}

void restore() {
    wait_for_font_cache();
#if defined(_WIN32)
    std::lock_guard<std::mutex> lk(g_mu);
    if (g_con_changed) {
        SetCurrentConsoleFontEx(GetStdHandle(STD_OUTPUT_HANDLE), FALSE, &g_con_old);
        g_con_changed = false;
    }
#elif defined(__APPLE__)
    std::string tty, name, size;
    bool mac = false, iterm = false;
    {
        std::lock_guard<std::mutex> lk(g_mu);
        mac = g_mac_changed;
        tty = g_mac_tty;
        name = g_mac_old_name;
        size = g_mac_old_size;
        iterm = g_iterm_switched;
        g_mac_changed = false;
        g_iterm_switched = false;
    }
    if (mac) run_capture({"/usr/bin/osascript", "-e", kMacRestoreScript, tty, name, size});
    if (iterm) {
        const std::string own = getenv_str("ITERM_PROFILE");
        std::cout << "\x1b]1337;SetProfile=" << (own.empty() ? "Default" : own) << "\x07" << std::flush;
    }
#endif
}

} // namespace mousiki::terminal_font

// Mousiki's own terminal font: "Mousiki Mono" (Cascadia Mono as in the Nerd Fonts build, reduced; not a setting). The disk and the pictures are braille characters: with a font that has full braille dots they look like the
// screenshots, with one that has none the terminal borrows them from another font and they turn into scattered dots.
//
// The font belongs to the terminal, not to the program in it, so Mousiki can only set it where the terminal offers a way, and
// only for its own window -- the terminal's own settings are never changed:
//   macOS Terminal.app   the font of Mousiki's own window (AppleScript); the old one comes back when Mousiki quits.
//   iTerm2               a profile "Mousiki" (iTerm2 Dynamic Profiles: your profile plus the font) that Mousiki's tab switches
//                        to, and back to its own profile when Mousiki quits.
//   Windows Terminal     a profile "Mousiki" (a Windows Terminal profile fragment) that the Mousiki launchers open; a tab that
//                        was opened another way keeps its font.
//   Windows console      the font of this console window only, restored when Mousiki quits.
//   anything else        not possible from inside: the font has to be chosen in the terminal itself (apply() says so).
#pragma once
#include <string>
#include <vector>

namespace mousiki::terminal_font {

inline constexpr const char* kMonoFontFamily = "Mousiki Mono";
inline constexpr const char* kDefaultFont =
    kMonoFontFamily; // the default: Cascadia Mono in the build of the Nerd Fonts, reduced (packaging/fonts, tools/make_mono_font.py)
inline constexpr const char* kTerminalDefault = "Terminal Default"; // = leave the terminal's font alone

enum class Host { AppleTerminal, ITerm2, WindowsTerminal, WinConsole, Other };
Host detect_host();
const char* host_name(Host h);

// The monospace fonts installed on this computer (family names, sorted, without duplicates; Windows: TrueType ones). Can take
// a moment (macOS asks the font manager through osascript, Linux runs fc-list): call it when the list is wanted.
std::vector<std::string> list_monospace_fonts();

// Sets `font` for Mousiki's window where this terminal allows it (kTerminalDefault: puts the terminal's own font back). The
// answer is one line for the status bar: what was done, or why nothing could be done. `launcher` is the command the Windows
// Terminal profile starts ("" = this program).
std::string apply(const std::string& font, const std::string& launcher = "");
// Thick round frame corners (Settings -> Thick Borders = thick round): Unicode has none, so the frames use four private-use code points
// (U+E1C0 ... U+E1C3) that the small font "Mousiki Corners" draws (packaging/fonts, tools/make_corner_font.py). The program carries that
// 1.5 KB font and installs it for the user (no administrator rights): Windows the user's fonts folder and registry, Linux ~/.local/share/fonts
// (fc-cache), macOS ~/Library/Fonts. Windows Terminal's profile "Mousiki" lists it after the main font; other terminals take the glyphs from it
// by themselves (font fallback). Idempotent and cheap when nothing changed: the frame drawing calls it with the mode in force.
inline constexpr const char* kCornerFontFamily = "Mousiki Corners";
void use_corner_font(bool wanted);
// The font file is in place (the frames may use mode 2 of thicken_borders(); else they fall back to mode 1).
bool corner_font_ready();
// Puts the font file in place (once per run); "" when it is there, else why not. Exposed for the tests.
std::string install_corner_font();
// Why the last install_corner_font() failed ("" when it did not): shown once in the status line, and in the FONT overlay.
std::string corner_font_error();
// Puts the font "Mousiki Mono" (Regular and Bold, carried by the program) in the user's fonts (once per run); "" when it is there, else why not
// (also part of corner_font_error()). No administrator rights: Windows the user's fonts folder and registry, Linux ~/.local/share/fonts, macOS ~/Library/Fonts.
std::string install_mono_font();
// The terminal's own font again (at exit). Safe to call when apply() did nothing.
void restore();
// The answer of the last apply() ("" before the first): shown in the FONT overlay.
std::string last_note();

// ---- helpers (exposed for the tests) -------------------------------------------------------------------------------------
std::vector<std::string> parse_fc_list(const std::string& fc_list_output); // "Fam A,Fam A Loc\nFam B\n" -> {"Fam A","Fam B"}
// The GUID Windows Terminal gives a profile of a fragment (a version 5 UUID: the fragment's folder name, then the profile's name, both as UTF-16LE),
// as "{xxxxxxxx-xxxx-5xxx-xxxx-xxxxxxxxxxxx}" in lower case. A tab of Windows Terminal says which profile it runs in WT_PROFILE_ID.
std::string wt_fragment_profile_guid(const std::string& fragment, const std::string& profile);
inline constexpr const char* kWtSchemeName = "Mousiki Retrowave";
// The fragment of the profile "Mousiki": its font (none = the terminal's), and the colour scheme "Mousiki Retrowave" (black background, grey
// for ANSI green) that is part of the same fragment.
std::string wt_fragment_json(const std::string& font, const std::string& commandline, const std::string& icon, bool retrowave = true);
std::string iterm_profile_json(const std::string& postscript_font, int size, const std::string& parent_profile);
std::string guess_postscript_name(const std::string& family); // "Cascadia Mono" -> "CascadiaMono-Regular"

} // namespace mousiki::terminal_font

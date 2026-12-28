// The table of the GENERAL and ANIMA/VIZ rows that follow a common pattern (declared in app.h, App::SettingsRowDef):
//
//   * a switch:      shows true / false, offers true / false, takes "true" or "false" (anything else leaves it alone);
//   * a pick:        a number stored in the settings that stands for one of a list of words; the row shows the word, offers the
//                    words, and takes a word (any case) -- a word that is not in the list stores `unknown` (or leaves the value);
//   * a percentage:  0 .. hi in steps of 5, shown and offered as "n%", typed as a number (a trailing % is allowed);
//   * a vividness:   a percentage 0 .. 150 that can also be "as disk" (-1: the value of Disk Gradient Vividness).
//
// One entry holds everything about such a row: its key in config.txt, where its value lives, its words, what a change sets in motion (`after`) and what
// the status line says after a change made by cycling (`status`). The code that used to be spread over settings_get_value(),
// settings_options_for(), settings_commit_edit_impl() and settings_cycle() is here, unchanged; rows with rules of their own stay
// there. Adding a switch, a pick or a percentage = one entry here plus its line in the layout (app_settings_tables.cpp).
// (tests: tests/test_settings_screen.cpp drives every row of both tabs.)
#include "app.h"
#include "ytdlp_options.h"

#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

#include "app_settings_rows.h"
#include "app_settings_tables.h"
#include "lyrics_fetcher.h"
#include "milkdrop.h"
#include "terminal_ui.h"
#include "translit.h"
#include "string_util.h"

namespace mousiki {


namespace {

using AfterFn = void (*)(App&, bool);
using StatusFn = void (*)(App&, int, const std::string&);

std::string info_legend_name(int m) { return m == 2 ? "on (perm.)" : m == 1 ? "on (temp.)" : "off"; }
std::string lower_ascii(std::string v) {
    for (char& c : v) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return v;
}
std::string percent_text(int v, int hi) { return std::to_string(std::clamp(v, 0, hi)) + "%"; }
std::vector<std::string> percent_choices(int hi) {
    std::vector<std::string> o;
    for (int i = 0; i <= hi; i += 5) o.push_back(std::to_string(i) + "%");
    return o;
}
// "55%" / "55" -> 55, rounded to steps of 5 and kept in 0 .. hi
int percent_from(const std::string& v, int hi) {
    std::string d = v;
    if (!d.empty() && d.back() == '%') d.pop_back();
    return std::clamp((atoi_safe(d.c_str()) + 2) / 5 * 5, 0, hi);
}

}  // namespace

#define FLAG(m) [](Settings& s) -> bool& { return s.m; }
#define NUM(m) [](Settings& s) -> int& { return s.m; }

const App::SettingsRowDef* App::settings_row_def(int wanted) {
    // (built in here: SettingsRowDef is App's own type)
    using Def = SettingsRowDef;
    auto flag_row = [](int row_id, const char* key, bool& (*acc)(Settings&), AfterFn after = nullptr, StatusFn status = nullptr) {
        Def d;
        d.id = row_id;
        d.key = key;
        d.kind = Def::kFlag;
        d.flag = acc;
        d.after = after;
        d.status = status;
        return d;
    };
    auto choice_row = [](int row_id, const char* key, int& (*acc)(Settings&), std::vector<const char*> names, std::vector<int> order, int shown_else,
                         int unknown, AfterFn after = nullptr, StatusFn status = nullptr) {
        Def d;
        d.id = row_id;
        d.key = key;
        d.kind = Def::kChoice;
        d.num = acc;
        d.names = std::move(names);
        d.order = std::move(order);
        d.shown_else = shown_else;
        d.unknown = unknown;
        d.after = after;
        d.status = status;
        return d;
    };
    auto percent_row = [](int row_id, const char* key, int& (*acc)(Settings&), int hi, AfterFn after = nullptr, StatusFn status = nullptr) {
        Def d;
        d.id = row_id;
        d.key = key;
        d.kind = Def::kPercent;
        d.num = acc;
        d.hi = hi;
        d.after = after;
        d.status = status;
        return d;
    };
    auto vivid_row = [](int row_id, const char* key, int& (*acc)(Settings&), StatusFn status) {
        Def d;
        d.id = row_id;
        d.key = key;
        d.kind = Def::kVivid;
        d.num = acc;
        d.hi = 150;
        d.status = status;
        return d;
    };
    // shared by several rows
    static const AfterFn redraw = [](App& a, bool) { a.force_redraw_ = true; };
    static const AfterFn ytdlp_apply = [](App& a, bool) {
        ytdlp_opts::set(a.settings_.ytdlp_android, a.settings_.ytdlp_ipv4, a.settings_.ytdlp_format, a.settings_.ytdlp_retry, a.settings_.ytdlp_cookies);
    };
    static const AfterFn video_pic = [](App& a, bool) { a.video_pic_key_.clear(); };
    static const AfterFn milkdrop_pic = [](App& a, bool) { a.milkdrop_pic_key_.clear(); };
    static const AfterFn fades = [](App& a, bool) { a.apply_fade_options(); };
    static const AfterFn translit_style = [](App& a, bool) {
        translit_set_style(a.settings_.latin_macrons, a.settings_.latin_wo);
        a.force_redraw_ = true;
    };
    static const StatusFn use_view = [](App& a, int id, const std::string& note) {   // Use Lyrics Engine / Oscilloscope / Spectrogram / Sphere
        static const char* const names[4] = {"lyrics", "oscilloscope", "spectrogram", "sphere"};
        const int r = id - kSidUseLyrics;
        const bool on = id == kSidUseLyrics ? a.settings_.use_lyrics
            : id == kSidUseOsci             ? a.settings_.use_osci
            : id == kSidUseSpectro          ? a.settings_.use_spectro
                                            : a.settings_.use_sphere;
        a.status_line_ = std::string(names[r]) +
            (on ? ": in the \".\" cycle"
                : ": switched off (not in the \".\" cycle; full screen and the windows " + a.hotkey_text("HKeySpectroWindow", "(") + " / " +
                     a.hotkey_text("HKeyScopeWindow", ")") + " still work)") +
            note;
    };
    static const StatusFn element_vivid = [](App& a, int id, const std::string& note) {   // the vividness of the scope, spectrogram, bars, volume bar
        const int own = id == kSidScopeVivid ? a.settings_.scope_vivid
            : id == kSidSpectroVivid         ? a.settings_.spectro_vivid
            : id == kSidBarsVivid            ? a.settings_.bars_vivid
                                             : a.settings_.volume_vivid;
        a.status_line_ = std::string("gradient vividness of the ") +
            (id == kSidScopeVivid         ? "braille oscilloscope"
                 : id == kSidSpectroVivid ? "braille spectrogram"
                 : id == kSidBarsVivid    ? "spectrum bars"
                                          : "volume bar") +
            ": " + (own < 0 ? "as disk (" + std::to_string(a.settings_.disk_vivid) + "%, Disk Gradient Vividness)" : std::to_string(own) + "%") +
            " -- fuller and brighter gradient colours (0 = as before)" + note;
    };
    static const StatusFn book_cover_tail = [](App& a, int, const std::string&) {
        if (a.settings_.book_cover) a.status_line_ += " | " + a.book_cover_report();
    };

    static const std::vector<Def> table = {
        // ---- switches ----------------------------------------------------------------------------------------------------------
        flag_row(kSidDummy, "ElimentDummyButtons", FLAG(element_dummy_buttons)),
        flag_row(kSidDiskBorder, "ElimentDiskBorder", FLAG(disk_border)),
        flag_row(kSidSharpCorners, "SharpCorners", FLAG(sharp_corners), redraw),
        flag_row(kSidFocusHighlight, "FocusHighlight", FLAG(focus_highlight), redraw),
        flag_row(kSidQueue, "ElimentQueue", FLAG(element_queue)),
        choice_row(kSidInfoBar, "InfoBar", NUM(info_bar), {"off", "info row", "status bar"}, {1, 2, 0}, 0, 1, nullptr,
                   [](App& a, int, const std::string&) {
                       a.status_line_ = a.settings_.info_bar == 2 ? "bottom row: status bar -- status messages show in the last line, then the info row again"
                           : a.settings_.info_bar == 1            ? "bottom row: info row -- the highlighted track, the track that starts, the search hints"
                                                                  : "bottom row: off -- the library and queue panes use the last line";
                   }),
        flag_row(kSidWave, "ElimentWaveForm", FLAG(element_waveform)),
        flag_row(kSidVizField, "VizLyricsField", FLAG(element_vizfield), nullptr,
                 [](App& a, int, const std::string& note) {
                     a.status_line_ = a.settings_.element_vizfield ? "viz/lyrics field: on" + note
                                                                   : "viz/lyrics field: off -- the meta data take its place, no lyrics are fetched for it";
                 }),
        flag_row(kSidLyricsEngine, "ElimentLyrics", FLAG(element_lyrics)),
        flag_row(kSidVisualizer, "Visualizer", FLAG(element_visualizer)),
        flag_row(
            kSidStereo, "StereoPlayback", FLAG(stereo),
            [](App& a, bool on) {
                a.player_.set_stereo(on); /* audible immediately for a stereo-decoded track */
            },
            [](App& a, int, const std::string&) {
            // A track that was decoded as mono can't become stereo without being decoded again, so switching stereo ON only applies
            // from the next track. Switching it OFF is immediate.
                if (a.settings_.stereo && a.has_track_ && a.current_.pcm && a.current_.pcm->channels == 1)
                    a.status_line_ = "stereo: on -- applies from the next track";
                else a.status_line_ = a.settings_.stereo ? "stereo: on" : "stereo: off";
            }),
        flag_row(
            kSidPauseFade, "PauseFade", FLAG(pause_fade), [](App& a, bool on) { a.player_.set_pause_fade(on); },
            [](App& a, int, const std::string&) {
                a.status_line_ = a.settings_.pause_fade ? "pause fade: on -- pause and resume fade over about 8 ms (no click)"
                                                        : "pause fade: off -- pause cuts the sound at once (a click is possible)";
            }),
        flag_row(
            kSidAutoPlay, "AutoPlay", FLAG(auto_play), nullptr,
            [](App& a, int, const std::string&) {
                a.status_line_ = a.settings_.auto_play
                    ? "auto-play: on -- the track the music player opens with starts playing at once (next start)"
                    : "auto-play: off -- the track the music player opens with stands paused at its place (the play / pause key (p) starts it; next start)";
            }),
        // ---- YT-DLP: one switch per argument of the yt-dlp commands (ytdlp_options.h) ----
        flag_row(kSidYtAndroid, "YtDlpAndroidClient", FLAG(ytdlp_android), ytdlp_apply,
                 [](App& a, int, const std::string&) {
                     a.status_line_ = a.settings_.ytdlp_android
                         ? "android client: on -- YouTube downloads ask for the android client (--extractor-args youtube:player_client=android;...), as before"
                         : "android client: off -- yt-dlp chooses its clients itself (slower, may need Deno / Node for the JavaScript of the page)";
                 }),
        flag_row(kSidYtIpv4, "YtDlpForceIpv4", FLAG(ytdlp_ipv4), ytdlp_apply,
                 [](App& a, int, const std::string&) {
                     a.status_line_ = a.settings_.ytdlp_ipv4 ? "force IPv4: on -- yt-dlp is started with -4 (searches, audio and video downloads)"
                                                             : "force IPv4: off -- yt-dlp may use IPv6";
                 }),
        flag_row(kSidYtFormat, "YtDlpForceFormat", FLAG(ytdlp_format), ytdlp_apply,
                 [](App& a, int, const std::string&) {
                     a.status_line_ = a.settings_.ytdlp_format ? "force audio format: on -- audio downloads ask for -f bestaudio/best"
                                                               : "force audio format: off -- yt-dlp picks the format itself, the audio is taken out of it";
                 }),
        flag_row(kSidYtRetry, "YtDlpRetry", FLAG(ytdlp_retry), ytdlp_apply,
                 [](App& a, int, const std::string&) {
                     a.status_line_ = a.settings_.ytdlp_retry
                         ? "retry with defaults: on -- a failed download is tried again with yt-dlp's own clients, then without the forced format"
                         : "retry with defaults: off -- one try per download";
                 }),
        choice_row(
            kSidYtCookies, "YtDlpCookies", NUM(ytdlp_cookies), {"off", "firefox", "chrome", "chromium", "edge", "brave", "safari"}, {}, 0, 0, ytdlp_apply,
            [](App& a, int, const std::string&) {
                a.status_line_ = a.settings_.ytdlp_cookies == 0
                    ? "cookies from browser: off -- yt-dlp starts without cookies"
                    : std::string("cookies from browser: ") + ytdlp_opts::cookie_browser(a.settings_.ytdlp_cookies) +
                        " -- yt-dlp reads that browser's YouTube cookies (the browser may ask for permission; Safari needs full disk access for the terminal)";
            }),
        flag_row(kSidYtNightly, "YtDlpNightly", FLAG(ytdlp_nightly), nullptr,
                 [](App& a, int, const std::string&) {
                     a.status_line_ = a.settings_.ytdlp_nightly
                         ? "nightly builds: on -- Update yt-dlp installs the nightly build (YouTube fixes arrive days earlier)"
                         : "nightly builds: off -- Update yt-dlp installs the stable release";
                 }),
        flag_row(kSidPauseSphere, "PauseSphere", FLAG(pause_sphere), nullptr,
                 [](App& a, int, const std::string&) {
                     a.status_line_ = a.settings_.pause_sphere ? "pause sphere: on -- the sphere stops turning while the track is paused"
                                                               : "pause sphere: off -- the sphere goes on turning while the track is paused";
                 }),
        flag_row(kSidMultiViz, "MultiViz", FLAG(multiviz), redraw,
                 [](App& a, int, const std::string& note) {
                     a.status_line_ = a.settings_.multiviz ? "Multi-Viz: on -- on a wide screen the field shows up to three visuals side by side (about 40 "
                                                             "columns each; narrower: only as many as fit)" +
                             note
                                                           : "Multi-Viz: off -- the field shows one view" + note;
                 }),
        flag_row(kSidWideSpectrum, "TopPaneWideSpectrum", FLAG(wide_spectrum), redraw,
                 [](App& a, int, const std::string&) {
                     a.status_line_ = a.settings_.wide_spectrum ? "wide spectrum bar: on -- meta data and spectrum bar are as wide as the viz field (1:1)"
                                                                : "wide spectrum bar: off -- the meta data column is at most 42 columns wide";
                 }),
        flag_row(
            kSidUseMilkdrop, "UseMilkDrop", FLAG(use_milkdrop),
            [](App& a, bool on) {
                if (!on && a.settings_.milkdrop_view) a.settings_.milkdrop_view = false;
            },
            [](App& a, int, const std::string&) {
                std::string why;
                a.status_line_ = !a.settings_.use_milkdrop ? "milkdrop: left out of the \".\" cycle"
                    : Milkdrop::instance().available(&why) ? "milkdrop: in the \".\" cycle (" + a.visuals_key_text() + " opens its options)"
                                                           : "milkdrop: in the \".\" cycle once it can run here -- " + why;
            }),
        flag_row(kSidMdShuffle, "MilkDropShuffle", FLAG(milkdrop_shuffle)),
        flag_row(kSidMdFavShuffle, "MilkDropShuffleFavourites", FLAG(milkdrop_fav_shuffle)),
        flag_row(kSidMdHardCuts, "MilkDropHardCuts", FLAG(milkdrop_hard_cuts)),
        flag_row(kSidMdAspect, "MilkDropAspectCorrection", FLAG(milkdrop_aspect)),
        flag_row(kSidMdLock, "MilkDropLockPreset", FLAG(milkdrop_lock), [](App&, bool on) { Milkdrop::instance().set_locked(on); }),
        flag_row(kSidMdClean, "MilkDropCleanStart", FLAG(milkdrop_clean)),
        flag_row(kSidMdShowName, "MilkDropShowName", FLAG(milkdrop_show_name)),
        flag_row(kSidMdUseFx, "MilkDropEffectOn", FLAG(milkdrop_fx_on), milkdrop_pic),
        flag_row(kSidVideoFxOn, "VideoEffectOn", FLAG(video_fx_on), video_pic,
                 [](App& a, int, const std::string&) {
                     a.status_line_ = a.settings_.video_fx_on
                         ? "video effect toggle: on -- the effect (Video Effect) is on the video"
                         : "video effect toggle: off -- no effect on the video (the choice stays; a track's own effect is not touched)";
                 }),
        flag_row(kSidBlackBg, "BlackBackground", FLAG(black_background), nullptr,
                 [](App& a, int, const std::string&) {   // (the render loop applies it)
                     a.status_line_ = a.settings_.black_background ? "black background: on -- the terminal is black while Mousiki runs (given back on exit)"
                                                                   : "black background: off -- the terminal keeps its own background";
                 }),
        flag_row(kSidShareProfiles, "ShareProfiles", FLAG(share_profiles), nullptr,
                 [](App& a, int, const std::string&) {   // (the radio reads it when it starts)
                     a.status_line_ = a.settings_.share_profiles
                         ? "modes share settings: on -- the radio uses these oscilloscope / spectrogram settings (its own come back when this is off)"
                         : "modes share settings: off -- the radio keeps its own oscilloscope / spectrogram settings";
                 }),
        flag_row(kSidSpectroHistory, "SpectroHistory", FLAG(spectro_history), nullptr,
                 [](App& a, int, const std::string&) {   // (the main loop acts on it every frame, app.cpp)
                     a.status_line_ = a.settings_.spectro_history ? "keep spectrogram history: on -- the spectrogram analyses the sound while a track plays, "
                                                                    "shown or not (a complete picture when opened; about 11 MB of RAM)"
                                                                  : "keep spectrogram history: off -- it analyses only while a spectrogram is shown and gives "
                                                                    "its memory back after 10 s without one (less RAM; it starts empty when opened)";
                 }),
        flag_row(kSidBookAsk, "BookmarkAsk", FLAG(book_ask_bookmark), nullptr,
                 [](App& a, int, const std::string&) {
                     a.status_line_ = a.settings_.book_ask_bookmark
                         ? "ask for bookmark: on -- leaving a chapter, the mode or the program asks first (the audio pauses meanwhile)"
                         : "ask for bookmark: off -- only SHIFT+b sets a bookmark";
                 }),
        flag_row(kSidAlbumCover, "AlbumCover", FLAG(album_cover)),
        flag_row(kSidBookCover, "BookCover", FLAG(book_cover), nullptr,
                 [](App& a, int id, const std::string& note) {
                     a.status_line_ = a.settings_.book_cover ? "book cover: on" : "book cover: off -- the standard picture";
                     book_cover_tail(a, id, note);
                 }),
        flag_row(kSidBookCoverWave, "BookCoverWave", FLAG(book_cover_wave), nullptr,
                 [](App& a, int id, const std::string& note) {
                     a.status_line_ = a.settings_.book_cover_wave ? "book gradient wave: true -- colour wave over the cover"
                                                                  : "book gradient wave: false -- the cover in its own colours";
                     book_cover_tail(a, id, note);
                 }),
        flag_row(kSidUpdateCheck, "UpdateCheck", FLAG(update_check), nullptr,
                 [](App& a, int, const std::string&) {   // (read at the next start)
                     a.status_line_ = a.settings_.update_check
                         ? "update notice: on -- at start-up Mousiki looks once a day for a newer release and tells you once (nothing is installed)"
                         : "update notice: off -- no check for a newer release";
                 }),
        flag_row(kSidMediaKeys, "MediaKeys", FLAG(media_keys), nullptr,
                 [](App& a, int, const std::string&) {   // (read at the next start)
                     a.status_line_ = a.settings_.media_keys
                         ? "media keys: on -- Mousiki shows in the system's now-playing and answers its media keys (from the next start)"
                         : "media keys: off -- Mousiki stays out of the system's media controls (from the next start)";
                 }),
        flag_row(kSidRateCap, "RateCap96", FLAG(rate_cap_96), nullptr,
                 [](App& a, int, const std::string&) {   // (the next track that is loaded uses it)
                     a.status_line_ = a.settings_.rate_cap_96
                         ? "rate cap at 96 kHz: on -- a track above 96 kHz is brought down to 96 kHz (the next track that is loaded)"
                         : "rate cap at 96 kHz: off -- a track plays at its own rate: more RAM, and the audio device has to accept it (the next track that is "
                           "loaded)";
                 }),
        flag_row(kSidReduceMotion, "ReduceMotionWhenPaused", FLAG(reduce_motion_paused), nullptr,
                 [](App& a, int, const std::string&) {
                     a.status_line_ = a.settings_.reduce_motion_paused ? "reduce motion when paused: on -- paused (or nothing playing) and untouched for 3 "
                                                                         "seconds: about 10 pictures a second, 4 when nothing moves"
                                                                       : std::string("reduce motion when paused: off") +
                             (a.settings_.low_resource ? " (Low Resource Mode keeps it on)" : " -- the screen keeps its full frame rate while paused");
                 }),
        flag_row(kSidReduceUnfocused, "ReduceMotionUnfocused", FLAG(reduce_motion_unfocused), nullptr,
                 [](App& a, int, const std::string&) {
                     a.status_line_ = a.settings_.reduce_motion_unfocused
                         ? "reduce motion when unfocused: on -- another window has the focus and nothing was touched for " +
                             std::to_string(a.settings_.effective_reduce_delay()) + " s: about 10 pictures a second (a video keeps its rate)"
                         : std::string("reduce motion when unfocused: off") +
                             (a.settings_.low_resource ? " (Low Resource Mode keeps it on)"
                                                       : " -- the screen keeps its frame rate while the window is behind another");
                 }),
        flag_row(kSidLowResource, "LowResourceMode", FLAG(low_resource), redraw,
                 [](App& a, int, const std::string&) {
                     a.status_line_ = a.settings_.low_resource
                         ? "low resource mode: on -- Track Buffer at most 8 MB (the next track), no spectrogram history, at most 15 pictures a second, Reduce "
                           "Motion When Paused on"
                         : "low resource mode: off -- the Track Buffer, Keep Spectrogram History and Reduce Motion When Paused count as they are set";
                 }),
        flag_row(
            kSidLatinLookup, "LatinNameLookup", FLAG(latin_lookup), [](App& a, bool) { a.name_lookup_broken_ = false; },
            [](App& a, int, const std::string&) {
                a.status_line_ = a.settings_.latin_lookup ? "latin name lookup: on -- artists written in Chinese characters are looked up on MusicBrainz in "
                                                            "the background (their name is sent to musicbrainz.org, one at a time)"
                                                          : "latin name lookup: off -- nothing is sent anywhere";
            }),
        flag_row(kSidLatinMacrons, "LatinMacrons", FLAG(latin_macrons), translit_style,
                 [](App& a, int, const std::string&) {
                     a.status_line_ = a.settings_.latin_macrons ? "latin macrons: on -- Japanese long vowels as macrons (koohii -> kōhī, ou -> ō)"
                                                                : "latin macrons: off -- Japanese long vowels spelled out (ou, uu, koohii)";
                 }),
        flag_row(kSidLatinWo, "LatinWo", FLAG(latin_wo), translit_style,
                 [](App& a, int, const std::string&) {
                     a.status_line_ =
                         a.settings_.latin_wo ? "latin wo: on -- the particle を is written \"wo\"" : "latin wo: off -- the particle を is written \"o\"";
                 }),
        flag_row(
            kSidModeText, "ShowModeText", FLAG(show_mode_text), [](App& a, bool) { a.mode_flash_until_ = {}; },
            [](App& a, int, const std::string&) {
                a.status_line_ = a.settings_.show_mode_text ? "show outwritten mode: on -- for 2.5 s after the play mode changes, the mode box grows and "
                                                              "spells it out (\"Shuffle Library List\", \"Queue (locked) List\" ...)"
                                                            : "show outwritten mode: off -- the mode box shows only its letter (L, LQ, R, S, SQ, O, Q)";
            }),
        flag_row(kSidLeaveOut, "LeaveOutDeletedFiles", FLAG(leave_out_deleted), nullptr,
                 [](App& a, int, const std::string&) {
                     a.status_line_ = a.settings_.leave_out_deleted
                         ? "leave out deleted files: on -- the memory of size and length (it finds renamed / moved files) forgets a file that has been missing "
                           "for 60 days; a drive that is not connected never counts"
                         : "leave out deleted files: off -- the memory of missing files is kept for ever";
                 }),
        flag_row(
            kSidLyricsVariants, "LyricsNameVariants", FLAG(lyrics_name_variants), [](App&, bool on) { set_lyrics_name_variants(on); },
            [](App& a, int, const std::string&) {
                a.status_line_ = a.settings_.lyrics_name_variants ? "lyrics name variants: on -- a search that finds nothing also tries the Latin spelling, "
                                                                    "the title / artist without their Latin or Japanese part, and the title alone"
                                                                  : "lyrics name variants: off -- only the title and artist as they are";
            }),
        flag_row(
            kSidNormalize, "NormalizeVolume", FLAG(normalize),
            [](App& a, bool) {
                a.player_.set_normalization(a.settings_.normalize, static_cast<float>(a.settings_.normalize_target_lufs),
                                            static_cast<float>(a.settings_.normalize_max_boost_db));
            },
            [](App& a, int, const std::string&) { a.status_line_ = a.settings_.normalize ? "normalize: on" : "normalize: off"; }),
        flag_row(
            kSidBigMdNoVideo, "BigVideoMilkdropNoVideo", FLAG(vfull_md_novideo),
            [](App& a, bool) {
                a.vfull_user_path_.clear();
                a.video_pic_key_.clear();
                a.milkdrop_pic_key_.clear();
            },
            [](App& a, int, const std::string&) {
                a.status_line_ = a.settings_.vfull_md_novideo
                    ? "big video overlay: a track without a video shows the MilkDrop visuals (a track set to \"never\" keeps the video view)"
                    : "big video overlay: it opens on the video, or on what the field shows";
            }),
        flag_row(
            kSidFadeIn, "FadeIn", FLAG(fade_in), fades,
            [](App& a, int, const std::string&) { a.status_line_ = a.settings_.fade_in ? "fade in: on -- a track fades in at its start" : "fade in: off"; }),
        flag_row(
            kSidFadeOut, "FadeOut", FLAG(fade_out), fades,
            [](App& a, int, const std::string&) { a.status_line_ = a.settings_.fade_out ? "fade out: on -- a track fades out at its end" : "fade out: off"; }),
        flag_row(
            kSidFadeCross, "Crossfade", FLAG(fade_cross),
            [](App& a, bool) {
                a.apply_fade_options();
                a.gap_.last_why.clear();
            },
            [](App& a, int, const std::string&) {
                a.status_line_ = a.settings_.fade_cross
                    ? "crossfade: on -- the end of a track and the start of the next one overlap (the next track is loaded early, as for gapless full)"
                    : "crossfade: off";
            }),
        flag_row(kSidFadeTrim, "TrimSilence", FLAG(fade_trim), fades,
                 [](App& a, int, const std::string&) {
                     a.status_line_ =
                         a.settings_.fade_trim ? "cut silence: on -- the silence at the start and the end of a track is not played" : "cut silence: off";
                 }),
        flag_row(kSidMetaOnly, "MetaDataOnly", FLAG(meta_only), nullptr,
                 [](App& a, int, const std::string&) {
                     a.status_line_ = a.settings_.meta_only ? "lists: metadata only (no filename)" : "lists: filename + metadata";
                     a.resort_local_view_keep_selection();
                 }),
        flag_row(kSidMarquee, "MarqueeScrolling", FLAG(marquee), nullptr,
                 [](App& a, int, const std::string&) {
                     a.status_line_ = a.settings_.marquee ? "marquee: long titles scroll" : "marquee: off, long titles are cut with ...";
                 }),
        flag_row(kSidUseLyrics, "UseLyrics", FLAG(use_lyrics), nullptr, use_view),
        flag_row(kSidBookForceNote, "BookForceNote", FLAG(book_force_note), nullptr,
                 [](App& a, int, const std::string& note) {
                     a.status_line_ = a.settings_.book_force_note ? "force note: on -- a note in the field shows alone, without a picture behind it" + note
                                                                  : "force note: off -- a shown note is not displayed while MilkDrop fills the field" + note;
                 }),
        flag_row(kSidUseOsci, "UseOscilloscope", FLAG(use_osci), nullptr, use_view),
        flag_row(kSidUseSpectro, "UseSpectrogram", FLAG(use_spectro), nullptr, use_view),
        flag_row(kSidUseChladni, "UseChladni", FLAG(use_chladni), nullptr,
                 [](App& a, int, const std::string& note) {
                     a.status_line_ = a.settings_.use_chladni ? "chladni: in the \".\" cycle" + note
                                                              : "chladni: switched off (not in the \".\" cycle; full screen and the window still work)" + note;
                 }),
        flag_row(kSidUseSphere, "UseSphere", FLAG(use_sphere), nullptr, use_view),

        // ---- picks: names of the stored values, the order they are offered in, the name shown for another value, what an unknown word stores
        choice_row(kSidVideoLyrics, "VideoLyrics", NUM(video_lyrics), {"none", "lyrics", "lyrics+transl.", "transl."}, {}, 0, 0, video_pic,
                   [](App& a, int, const std::string&) {
                       a.status_line_ = std::string("include lyrics: ") + lyr_mode_name(a.settings_.video_lyrics) +
                           " (under the video picture of the lyrics field; the last row under the picture is used for the translation first)";
                   }),
        choice_row(kSidVideoSize, "VideoSize", NUM(video_size), {"regular", "cropped", "full", "framed"}, {}, 0, 0, video_pic,
                   [](App& a, int, const std::string& note) {
                       a.status_line_ = std::string("video size: ") +
                           (a.settings_.video_size == 1       ? "cropped -- two columns are cut off each side of the picture"
                                : a.settings_.video_size == 2 ? "full -- the picture fills the field, cropped to fit, the lyric line as a small box over it"
                                : a.settings_.video_size == 3 ? "framed -- like full, one row and two columns smaller on every side"
                                                              : "regular -- the whole picture") +
                           note;
                   }),
        choice_row(kSidVideoClap, "VideoClap", NUM(video_clap), {"text note", "clap", "none"}, {}, 1, 1, video_pic,
                   [](App& a, int, const std::string&) {
                       a.status_line_ = a.settings_.video_clap == 1 ? "show clap loading: clap -- a small clapperboard shows while a video loads"
                           : a.settings_.video_clap == 0 ? "show clap loading: text note -- the text \"video: starting ...\" shows while a video loads"
                                                         : "show clap loading: none -- nothing shows while a video loads";
                   }),
        choice_row(
            kSidVideoCover, "VideoCover", NUM(video_cover), {"cover", "thumbnail", "disk", "thumbnail fallback"}, {}, 0, 0,
            [](App& a, bool) {
                if ((a.settings_.video_cover == 1 || a.settings_.video_cover == 3) && !a.settings_.album_cover)
                    a.settings_.album_cover = true;   // (the Album Cover look draws the picture)
                ++a.video_rev_;
                a.snap_track_.clear();
                a.video_pic_key_.clear();
            },
            [](App& a, int, const std::string&) {
                a.status_line_ = a.settings_.video_cover == 2
                    ? "disk/cover/thumbnail: the plain disk for a track with a video -- no cover, no thumbnail (a track without a video keeps its cover)"
                    : a.settings_.video_cover == 1
                    ? "cover or thumbnail: a frame of the track's video, else its cover (needs the Video mode; turns Album Cover on)"
                    : a.settings_.video_cover == 3
                    ? "cover or thumbnail: the track's cover, a frame of its video only when there is no cover (needs the Video mode; turns Album Cover on)"
                    : "cover or thumbnail: the track's cover";
            }),
        choice_row(kSidGapless, "Gapless", NUM(gapless), {"off", "album", "full"}, {}, 0, 0, nullptr,
                   [](App& a, int, const std::string&) {
                       a.status_line_ = a.settings_.gapless == 2
                           ? "gapless: full -- every automatic change to the next local track goes on without a gap (another sample rate is resampled)"
                           : a.settings_.gapless == 1
                           ? "gapless: album -- the next track of the same album (same sample rate and channels) follows without a gap"
                           : "gapless: off -- the audio device is opened anew for every track";
                   }),
        choice_row(kSidInfoLegend, "InfoLegend", NUM(info_legend), {"off", "on (temp.)", "on (perm.)"}, {1, 2, 0}, 0, 1, nullptr,
                   [](App& a, int, const std::string&) {
                       a.status_line_ = "info legend: " + info_legend_name(a.settings_.info_legend) +
                           (a.settings_.info_legend == 2       ? " -- the legend of the basic commands shows whenever the info row has nothing else to say"
                                : a.settings_.info_legend == 1 ? " -- the legend shows for 5 seconds after the other texts"
                                                               : " -- no legend");
                   }),
        // Chinese characters that could be Japanese or Chinese (東京): leave / pinyin / kanji reading
        choice_row(
            kSidLatinHanzi, "LatinHanziDefault", NUM(latin_hanzi), {"Leave", "Chin.", "Jap."}, {}, 0, -1,
            [](App& a, bool) {
                translit_set_default_hanzi(a.settings_.latin_hanzi);
                a.force_redraw_ = true;
            },
            [](App& a, int, const std::string&) {
                a.status_line_ = a.settings_.latin_hanzi == 1
                    ? "translit. kanji: Chin. -- Chinese characters that could be Japanese or Chinese (東京) are read as Chinese (pinyin)"
                    : a.settings_.latin_hanzi == 2
                    ? "translit. kanji: Jap. -- such characters are read as Japanese (they stay as they are unless the optional kanji reader knows their "
                      "reading)"
                    : "translit. kanji: Leave -- such characters are left as they are (Japanese kana and Korean are still converted)";
            }),
        // Off / Safe (keep plain emoji, "?" for the risky ones) / All; every width calculation follows from the next frame on
        choice_row(
            kSidEmoji, "ReplaceEmoji", NUM(emoji_mode), {"Off", "Safe", "All"}, {}, 0, -1,
            [](App& a, bool) {
                set_emoji_mode(a.settings_.emoji_mode);
                a.force_redraw_ = true;
            },
            [](App& a, int, const std::string&) {
                a.status_line_ = a.settings_.emoji_mode == 2 ? "emoji: all drawn as a single ? (layout stays aligned)"
                    : a.settings_.emoji_mode == 1            ? "emoji: plain ones are kept, joined / flag / skin-tone / keycap ones drawn as a single ?"
                                                             : "emoji: drawn as they are (alignment depends on your terminal)";
            }),
        choice_row(kSidCoverMode, "CoverMode", NUM(cover_mode),
                   {"Just Cover", "Cover with Gradient", "Cover behind Disk", "Cover behind Disk v2", "Cover behind Disk (Full Anima)", "Cover ASCII",
                    "Cover ASCII with Gradient"},
                   {}, 2, -1),
        choice_row(kSidCoverSearch, "CoverSearch", NUM(cover_search),
                   {"Default", "Folder First", "Within File First", "Image in Folder Only", "Within File Only"}, {}, -1, -1),
        choice_row(kSidHifiRes, "HifiResolution", NUM(hifi_resolution), {"fine", "rough"}, {}, 0, 0),
        choice_row(kSidHifiChan, "HifiChannels", NUM(hifi_channels), {"stereo", "mono"}, {}, 0, 0),
        choice_row(kSidHifiColor, "HifiColor", NUM(hifi_color), {"gradient", "corresponding"}, {}, 0, 0),
        choice_row(kSidHifiScale, "HifiScale", NUM(hifi_scale), {"full", "medium", "low", "very low"}, {}, 1, 1),
        choice_row(kSidHifiAdapt, "HifiAdapt", NUM(hifi_adapt), {"off", "on"}, {}, 0, 0),
        choice_row(kSidHifiSplit, "HifiSplit", NUM(hifi_split), {"remove", "add"}, {1, 0}, 1, 1),
        choice_row(kSidHifiFScale, "HifiFrequencyScale", NUM(hifi_fscale), {"linear", "logarithmic", "mel", "bark", "erb"}, {}, -1, 2),
        choice_row(kSidBarStyle, "VisualizerStyle", NUM(bars_style), {"classic", "hi-fi"}, {}, 0, 0,
                   [](App& a, bool) { a.sscreen_.view.hifi = a.settings_.bars_style == 1; }),
        choice_row(kSidPaneStyle, "TopPaneStyle", NUM(top_pane_style),
                   {"one box", "three panes I", "three panes II", "three panes III", "two panes", "gap", "three panes T"}, {}, -1, -1),
        // (the ratios first; the stored number 0 is the last one)
        choice_row(
            kSidTopPaneRatio, "TopPaneRatio", NUM(top_pane_ratio), {"(Keep top pane row size)", "1:2", "1:1", "3:2", "2:1"}, {1, 2, 3, 4, 0}, -1, -1, redraw,
            [](App& a, int, const std::string& note) {
                static const char* const n[] = {"keep top pane row size", "1:2", "1:1", "3:2", "2:1"};
                const int r = std::clamp(a.settings_.top_pane_ratio, 0, 4);
                a.status_line_ = r == 0 ? "top pane ratio: keep the row size -- the top pane is as tall as the disk"
                                        : std::string("top pane ratio: ") + n[r] +
                        " -- the top pane and the list below it share the rows like this (never smaller than the disk)" + note;
            }),
        choice_row(kSidMvRatio, "MultiVizRatio", NUM(mv_ratio), {"off", "1:2", "1:1", "3:2", "2:1"}, {}, -1, -1, redraw,
                   [](App& a, int, const std::string& note) {
                       static const char* const n[] = {"off", "1:2", "1:1", "3:2", "2:1"};
                       const int r = std::clamp(a.settings_.mv_ratio, 0, 4);
                       a.status_line_ = r == 0
                           ? "multi-viz ratio override: off -- Top Pane Ratio is used"
                           : std::string("multi-viz ratio override: ") + n[r] + " -- used instead of Top Pane Ratio while two or more Multi-Viz panes fit" +
                               (a.settings_.multiviz ? std::string() : "  (Multi-Viz is off)") + note;
                   }),
        choice_row(kSidThickBorders, "ThickBorders", NUM(thick_borders), {"off", "thick"}, {}, -1, -1, redraw),
        choice_row(kSidLyrAlign, "LyricsAlignment", NUM(lyrics_alignment), {"center", "left", "right"}, {1, 0, 2}, 0, 0),
        choice_row(kSidLyrAnim, "LyricsAnimation", NUM(lyrics_animation),
                   {"full", "word by word", "letter by letter", "active line only", "active word only", "line by line"}, {0, 1, 5, 2, 3, 4}, -1, 0),

        // ---- percentages ------------------------------------------------------------------------------------------------------
        percent_row(kSidVideoContrast, "VideoContrast", NUM(video_contrast), 100, video_pic,
                    [](App& a, int, const std::string& note) {
                        a.status_line_ = "video contrast: " + std::to_string(a.settings_.video_contrast) +
                            "% -- more contrast for the video's picture (0 = as it is)" + note;
                    }),
        percent_row(kSidVideoBrightness, "VideoBrightness", NUM(video_brightness), 100, video_pic,
                    [](App& a, int, const std::string& note) {
                        a.status_line_ = "video brightness: " + std::to_string(a.settings_.video_brightness) +
                            "% -- 50 = as it is, lower = darker, higher = brighter" + note;
                    }),
        percent_row(kSidVideoColors, "VideoColors", NUM(video_colors), 100, video_pic,
                    [](App& a, int, const std::string& note) {
                        a.status_line_ =
                            "video colors: " + std::to_string(a.settings_.video_colors) + "% -- 0 = greyscale, 100 = the video's own colours" + note;
                    }),
        percent_row(kSidVideoGradSat, "VideoGradientSaturation", NUM(video_grad_sat), 100, video_pic,
                    [](App& a, int, const std::string& note) {
                        a.status_line_ = "video gradient saturation: " + std::to_string(a.settings_.video_grad_sat) +
                            "% -- how saturated the colours of the gradient looks (Gradient, Dither Gradient, Neon Edge Gradient, Game Boy gradient) are (100 "
                            "= as they are, 0 = grey)" +
                            note;
                    }),
        percent_row(kSidVideoGradVivid, "VideoGradientVividness", NUM(video_grad_vivid), 100, video_pic,
                    [](App& a, int, const std::string& note) {
                        a.status_line_ = "video gradient vividness: " + std::to_string(a.settings_.video_grad_vivid) +
                            "% -- makes the colours of the gradient looks (Gradient, Dither Gradient, Neon Edge Gradient, Game Boy gradient) fuller and "
                            "brighter (0 = as before)" +
                            note;
                    }),
        percent_row(kSidDiskVivid, "DiskVividness", NUM(disk_vivid), 150, video_pic,
                    [](App& a, int, const std::string& note) {
                        a.status_line_ = "disk gradient vividness: " + std::to_string(a.settings_.disk_vivid) +
                            "% -- makes the gradient colours of the plain disk fuller and brighter, like the neon edge looks of the video (0 = as before)" +
                            note;
                    }),
        percent_row(kSidWaveVivid, "WaveformVividness", NUM(wave_vivid), 150, video_pic,
                    [](App& a, int, const std::string& note) {
                        a.status_line_ = "progress waveform vividness: " + std::to_string(a.settings_.wave_vivid) +
                            "% -- fuller, brighter played / remaining colours of the waveform (its own value, separate from the others; 0 = as before)" + note;
                    }),
        percent_row(kSidMdBright, "MilkDropBrightness", NUM(milkdrop_bright), 100, milkdrop_pic),
        percent_row(kSidMdSat, "MilkDropSaturation", NUM(milkdrop_sat), 100, milkdrop_pic),
        percent_row(kSidMdContrast, "MilkDropContrast", NUM(milkdrop_contrast), 100, milkdrop_pic),
        // behind the disk: brightness floor / the cover's own colours / the gradient's saturation
        percent_row(kSidCoverBrightness, "CoverBrightness", NUM(cover_brightness), 100),
        percent_row(kSidCoverColors, "CoverColors", NUM(cover_colors), 100),
        percent_row(kSidCoverGradSat, "CoverGradientSaturation", NUM(cover_grad_sat), 100, nullptr,
                    [](App& a, int, const std::string& note) {
                        a.status_line_ = "cover gradient saturation: " + std::to_string(a.settings_.cover_grad_sat) +
                            "% -- how vivid the disk's gradient is between its two colours (0 = the plain blend, which fades to grey in the middle); the "
                            "picture itself stays as it is" +
                            note;
                    }),
        percent_row(kSidCoverContrast, "CoverContrast", NUM(cover_contrast), 200),

        // ---- vividness that can be "as disk" ----------------------------------------------------------------------------------
        vivid_row(kSidScopeVivid, "ScopeVividness", NUM(scope_vivid), element_vivid),
        vivid_row(kSidSpectroVivid, "SpectrogramVividness", NUM(spectro_vivid), element_vivid),
        vivid_row(kSidBarsVivid, "BarsVividness", NUM(bars_vivid), element_vivid),
        vivid_row(kSidVolVivid, "VolumeBarVividness", NUM(volume_vivid), element_vivid),
        vivid_row(kSidCoverVivid, "CoverVividness", NUM(cover_vivid),
                  [](App& a, int, const std::string& note) {
                      a.status_line_ = "cover gradient vividness: " +
                          (a.settings_.cover_vivid < 0 ? "as disk (" + std::to_string(a.settings_.disk_vivid) + "%)"
                                                       : std::to_string(a.settings_.cover_vivid) + "%") +
                          " -- lifts the dots of the disk and the cover behind it towards the full colours of the disk gradient and away from grey, like the "
                          "neon edge looks of the video and MilkDrop (0 = as before); the effect itself is not applied to the cover" +
                          note;
                  }),
    };
    static const std::vector<const Def*> by_id = [] {
        int top = 0;
        for (const Def& d : table) top = std::max(top, d.id);
        std::vector<const Def*> v(static_cast<size_t>(top) + 1, nullptr);
        for (const Def& d : table) v[static_cast<size_t>(d.id)] = &d;
        return v;
    }();
    return wanted >= 0 && wanted < static_cast<int>(by_id.size()) ? by_id[static_cast<size_t>(wanted)] : nullptr;
}

#undef FLAG
#undef NUM

bool App::settings_row_value(int id, std::string& out) const {
    const SettingsRowDef* d = settings_row_def(id);
    if (!d) return false;
    Settings& s = settings_;   // (the accessors hand out a reference; it is only read here)
    switch (d->kind) {
        case SettingsRowDef::kFlag: out = d->flag(s) ? "true" : "false"; break;
        case SettingsRowDef::kChoice: {
            const int v = d->num(s), n = static_cast<int>(d->names.size());
            out = (v >= 0 && v < n) ? d->names[static_cast<size_t>(v)]
                                    : d->names[static_cast<size_t>(d->shown_else >= 0 ? d->shown_else : std::clamp(v, 0, n - 1))];
            break;
        }
        case SettingsRowDef::kPercent: out = percent_text(d->num(s), d->hi); break;
        case SettingsRowDef::kVivid: {
            const int v = d->num(s);
            out = v < 0 ? std::string("as disk") : percent_text(v, 150);
            break;
        }
    }
    return true;
}

bool App::settings_row_options(int id, std::vector<std::string>& out) const {
    const SettingsRowDef* d = settings_row_def(id);
    if (!d) return false;
    out.clear();
    switch (d->kind) {
        case SettingsRowDef::kFlag: out = {"true", "false"}; break;
        case SettingsRowDef::kChoice:
            if (d->order.empty())
                for (const char* n : d->names) out.push_back(n);
            else
                for (int i : d->order) out.push_back(d->names[static_cast<size_t>(i)]);
            break;
        case SettingsRowDef::kPercent: out = percent_choices(d->hi); break;
        case SettingsRowDef::kVivid:
            out = percent_choices(150);
            out.insert(out.begin(), "as disk");
            break;
    }
    return true;
}

bool App::settings_row_commit(int id, const std::string& v) {
    const SettingsRowDef* d = settings_row_def(id);
    if (!d) return false;
    switch (d->kind) {
        case SettingsRowDef::kFlag: {
            if (v != "true" && v != "false") return true;   // (a switch takes nothing else)
            d->flag(settings_) = v == "true";
            if (d->after) d->after(*this, v == "true");
            return true;
        }
        case SettingsRowDef::kChoice: {
            int pick = -1;
            for (size_t i = 0; i < d->names.size(); ++i)
                if (lower_ascii(d->names[i]) == v) pick = static_cast<int>(i);
            if (pick < 0) pick = d->unknown;
            if (pick >= 0) d->num(settings_) = pick;
            break;
        }
        case SettingsRowDef::kPercent: d->num(settings_) = percent_from(v, d->hi); break;
        case SettingsRowDef::kVivid: d->num(settings_) = v.rfind("as", 0) == 0 ? -1 : percent_from(v, 150); break;
    }
    if (d->after) d->after(*this, true);
    return true;
}

bool App::settings_row_status(int id, const std::string& note) {
    const SettingsRowDef* d = settings_row_def(id);
    if (!d) return false;
    if (d->status) d->status(*this, id, note);
    return true;
}

}  // namespace mousiki

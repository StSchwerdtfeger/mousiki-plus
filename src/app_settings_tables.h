#pragma once
// The row ids (SetId) and the layouts of the GENERAL and ANIMA/VIZ tabs of the Settings screen. The layouts themselves are built
// in app_settings_tables.cpp; the REFERENCE tab's hotkey rows are in app_settings_ref.h. Nothing here is part of the program's interface.
#include <string>
#include <utility>
#include <vector>

namespace mousiki {

struct Settings;
// The short DESCRIPTION text of a GENERAL / ANIMA/VIZ row ("" when it has a live preview instead; settings_preview.cpp).
std::string settings_row_description(int id, const Settings& s);

// The GENERAL tab (tab 1, formerly ON/OFF) and the ANIMA/VIZ tab (tab 2) are laid out as categories: a header line, then its rows. Every
// selectable row has an id (SetId, the same numbers on both tabs); sscreen_.row counts the selectable rows of the tab
// only, so settings_item_id() turns it into the id that settings_get_value() / settings_options_for() /
// settings_commit_edit() / settings_cycle() and the renderer work with. Adding a row = one id + one line in a layout.
enum SetId {
    kSidVizField,
    kSidDisk,
    kSidDummy,
    kSidQueue,
    kSidInfoBar,
    kSidInfoLegend,
    kSidWave,
    kSidLyricsEngine,
    kSidLyricViz,
    kSidVisualizer,
    kSidNoLyricsViz,
    kSidStereo,
    kSidNormalize,
    kSidMetaOnly,
    kSidEmoji,
    kSidMarquee,
    kSidUseLyrics,
    kSidUseOsci,
    kSidUseSpectro,
    kSidUseSphere,
    kSidOrder1,
    kSidOrder2,
    kSidOrder3,
    kSidOrder4,
    kSidOrder5,
    kSidOrder6,
    kSidUseVideo,
    kSidNoVideoViz,
    kSidVideoSize,
    kSidVideoFx,
    kSidVideoFxOn,
    kSidVideoContrast,
    kSidVideoBrightness,
    kSidVideoColors,
    kSidVideoChroma,
    kSidVideoDither,
    kSidVideoBase,
    kSidVideoFxContrast,
    kSidVideoGradSat,
    kSidVideoGradVivid,
    kSidVideoRound,
    kSidVideoClap,
    kSidVideoCover,
    kSidVideoRes,
    kSidVideoFps,
    kSidVideoHw,
    kSidProcThreads,
    kSidWindowBar,
    kSidVideoBuffer,
    kSidVideoMp3,
    kSidCoverChroma,
    kSidPlayback,
    kSidModeText,
    kSidStartMode,
    kSidBlackBg,
    kSidShareProfiles,
    kSidRemoteApp,
    kSidUpdateCheck,
    kSidMediaKeys,
    kSidUseTermSettings,
    kSidTermSize,
    kSidFullScreen,
    kSidLatinLookup,
    kSidLatinMacrons,
    kSidLatinWo,
    kSidLatinHanzi,
    kSidLyricsVariants,
    kSidRateCap,
    kSidTrackBuffer,
    kSidVisFluidity,
    kSidWaveStyle,
    kSidDiskSpeed,
    kSidVisDegr,
    kSidVisVisc,
    kSidLyrAlign,
    kSidLyrAnim,
    kSidVolIndicator,
    kSidUseModePlayer,
    kSidUseModeRadio,
    kSidUseModeBook,
    kSidModeOrder1,
    kSidModeOrder2,
    kSidModeOrder3,
    kSidBookAsk,
    kSidBookCover,
    kSidBookCoverWave,
    kSidAlbumCover,
    kSidCoverMode,
    kSidCoverContrast,
    kSidCoverSearch,
    kSidCoverBrightness,
    kSidCoverColors,
    kSidCoverGradSat,
    kSidCoverVivid,
    kSidDiskVivid,
    kSidWaveVivid,
    kSidScopeVivid,
    kSidSpectroVivid,
    kSidBarsVivid,
    kSidVolVivid,
    kSidTermDefaultFont, // TEXT AND TRANSLITERATION: leave the terminal's own font alone (terminal_font.h)
    kSidVideoLyrics,   // Include Lyrics (the lines under the video: none / lyrics / lyrics + translation / translation)
    kSidCheckUpdate,   // [ENTER] checks for a newer release now (an action row, no value to switch)
    kSidBookSpeed,     // audio book player: the playback speed (0.5x - 3.0x, the pitch stays)
    kSidBarStyle,
    kSidHifiRes,
    kSidHifiChan,
    kSidHifiColor,
    kSidHifiScale,
    kSidHifiAdapt,
    kSidHifiSplit,
    kSidHifiFScale,
    kSidHifiGain,
    kSidHifiRange,
    kSidBarBehavior,   // SPECTRUM BARS: classic / Hi-Fi and the three rows only Hi-Fi shows
    kSidReduceMotion,  // RESOURCES: a low frame rate while paused and untouched
    kSidThickBorders,  // MAIN UI PANE STYLE: heavy line glyphs for all frames
    kSidSharpCorners,  // MAIN UI PANE STYLE: sharp corners for all frames (not in the Settings screen)
    kSidDiskBorder,    // DISK: the ":  :" column between the disk and the meta data on / off
    kSidPauseFade,     // AUDIO: pause / resume fade over about 8 ms (no click)
    kSidCliScripts,    // CLI / REMOTE / UPDATES: [ENTER] opens the script overlay
    kSidAudioDevice,   // the sound output: shows the device in use, [ENTER] opens the CHOOSE AUDIO DEVICE overlay
    kSidSpectroHistory, // OSCI/SPECTRO SETTINGS: keep analysing the sound while no spectrogram is shown (true, default) or only while one is (false: less RAM)
    kSidAutoPlay, // AUDIO: the track the music player opens with starts playing (true) or stands paused (false, default)
    kSidGapless, // AUDIO: Gapless Playback off / album / full
    kSidFadeIn,
    kSidFadeOut,
    kSidFadeCross,
    kSidFadeLen,
    kSidFadeCurve,
    kSidFadeTrim,
    kSidFadeThr,
    kSidVideoAuto,
    kSidBigMdNoVideo, // AUDIO FADE OPTIONS (music player only)
    // MILKDROP (ANIMA/VIZ): the MilkDrop visuals (milkdrop.h)
    kSidUseMilkdrop,
    kSidMdFps,
    kSidMdRes,
    kSidMdDuration,
    kSidMdShuffle,
    kSidMdFolder,
    kSidMdFavShuffle,
    kSidMdCutSens,
    kSidMdHardCuts,
    kSidMdTransition,
    kSidMdFx,
    kSidMdColors,
    kSidMdShowName,
    kSidMdAuto,
    kSidMdUseFx,
    kSidMdPreset,
    kSidMdBrowse,
    kSidMdGpu,
    kSidMdHcd,
    kSidMdAspect,
    kSidMdRatio,
    kSidMdMesh,
    kSidMdVar,
    kSidMdBright,
    kSidMdSat,
    kSidMdContrast,
    kSidMdClean,
    kSidMdLock,
    kSidMdRandom,
    kSidBookForceNote, // (Use Effect on / off; Default Preset: the preset the visuals start with; Preset Overlay: [ENTER] chooses it)
    kSidPaneStyle, // MAIN UI PANE STYLE: one box / three panes I-III round disk | meta data | lyrics / viz field
    kSidMultiViz,
    kSidMvMain,
    kSidMvSecond,
    kSidMvThird,
    kSidTopPaneRatio,
    kSidMvRatio,
    kSidWideSpectrum, // WIDE SCREEN OPTIONS (was MULTI-VIZ): several visuals side by side in the field on a wide screen
    kSidLibReport,
    kSidLibDups,
    kSidLeaveOut, // MESSY LIBRARY?: [ENTER] opens the library report / the duplicates clean-up (app_libcheck.cpp)
    kSidPauseSphere, // SPHERE: the sphere stops turning while the track is paused
    kSidLowResource, // RESOURCES: Low Resource Mode (a small Track Buffer, no spectrogram history, at most 15 pictures a second, Reduce Motion on)
    kSidReduceUnfocused,
    kSidReduceDelay, // RESOURCES: the focus-based Reduce Motion and the idle delay
    kSidMdDither, // MILKDROP: the dither pattern of the MilkDrop pictures (its own; the video's is Video Dither Pattern)
    kSidOrder7,
    kSidUseChladni, // Viz Order 7 (Chladni), Use Chladni
    // CHLADNI (ANIMA/VIZ): the rows of the Chladni overlay, in the order of ChladniRow (chladni.h): kSidChStyle + (row - kChStyle)
    kSidChStyle,
    kSidChShape,
    kSidChGrains,
    kSidChVoices,
    kSidChMorph,
    kSidChAgit,
    kSidChLineW,
    kSidChGlow,
    kSidChPersist,
    kSidChMinF,
    kSidChMaxF,
    kSidChComplex,
    kSidChLayout,
    kSidChPalette,
    kSidChFps,
    kSidChThresh,
    kSidChUseFx,
    kSidChFx,
    kSidChDither,
    kSidChWinRes,
    kSidScrobbleLastfm,
    kSidYtAndroid, // YT-DLP (GENERAL): one switch per argument of the yt-dlp commands (ytdlp_options.h)
    kSidYtIpv4,
    kSidYtFormat,
    kSidYtRetry,
    kSidYtCookies,
    kSidYtReset, // [ENTER] sets the YT-DLP rows back to their defaults (an action row)
    kSidYtUpdate, // [ENTER] updates yt-dlp now (an action row)
    kSidYtNightly,
    kSidScrobbleLb, // SCROBBLING (GENERAL, music player): [ENTER] opens the SCROBBLING overlay (scrobble_overlay.h)
    kSidFocusHighlight, // PANE FOCUS
};
// Which rows the GENERAL and ANIMA/VIZ tabs list -- part of the App that shows them (App::sscreen_.view), passed to every function
// below (it was two global flags, which the music player's and the audio book's App, both alive at once, shared).
struct SettingsView {
    bool book = false; // the audio book player: its tabs leave out what only belongs to the music player and name the lyrics view "notes"
    bool hifi = false; // the bars style is Hi-Fi: only then the Hi-Fi rows of SPECTRUM BARS are listed
};
struct SetLine {
    bool header;
    int id;
    const char* text;
}; // a category header, or a row (id + label)
// The layout of tab 1 (GENERAL) / 2 (ANIMA/VIZ): categories and rows (defined in app_settings_tables.cpp).
const std::vector<SetLine>& settings_layout(const SettingsView& v, int tab);
inline int settings_item_count(const SettingsView& v, int tab) {
    int n = 0;
    for (const auto& l : settings_layout(v, tab))
        if (!l.header) ++n;
    return n;
}
// The id of the row-th selectable row of tab 1 / 2 (-1 when there is none).
inline int settings_item_id(const SettingsView& v, int tab, int row) {
    int n = 0;
    for (const auto& l : settings_layout(v, tab))
        if (!l.header && n++ == row) return l.id;
    return -1;
}
// The line (headers counted) the row-th selectable row is drawn on.
inline int settings_item_line(const SettingsView& v, int tab, int row) {
    int n = 0, line = 0;
    for (const auto& l : settings_layout(v, tab)) {
        if (!l.header && n++ == row) return line;
        ++line;
    }
    return 0;
}
inline const char* const kVizNames[7] = {"sphere", "osci", "spectro", "lyrics", "video", "milkdrop", "chladni"}; // viz_order values, row values
// The name of mode `m` (0 music player, 1 radio, 2 audio books) on a row: the words of config.txt.
inline const char* mode_row_name(int m) { return m == 1 ? "radio" : m == 2 ? "audiobook" : "player"; }
// The values of the Start Mode row (config.txt keeps StartMode=player / radio / audiobook; mode_index() reads both spellings).
inline const char* start_mode_row_name(int m) { return m == 1 ? "radio" : m == 2 ? "audiobook" : "music player"; }
// The name of view `i` on a row: the audio book player calls the lyrics view "notes".
// The place in the six-place order a "Viz Order n" row (0-based) stands for: the audio book has no video view, so its rows skip the place
// the video holds (Viz Order 1..5 there: sphere, osci, spectro, notes, milkdrop in some order).
inline int viz_order_slot(const SettingsView& v, const int (&order)[7], int row_idx) {
    if (!v.book) return row_idx;
    int n = -1;
    for (int i = 0; i < 7; ++i)
        if (order[i] != 4 && ++n == row_idx) return i;
    return row_idx;
}
// Multi-Viz picks (Settings.mv_main / mv_2 / mv_3): 0 = the field as the Lyrics/Viz settings show it (first pane) or off (the others).
inline const char* mv_pick_name(int pick, bool main_pane) {
    static const char* const kNames[7] = {"off", "sphere", "osci", "spectro", "video", "milkdrop", "chladni"};
    return pick == 0 && main_pane ? "as field" : kNames[pick < 0 ? 0 : pick > 6 ? 6 : pick];
}
inline const char* viz_row_name(const SettingsView& v, int i) { return (v.book && i == 3) ? "notes" : kVizNames[i < 0 ? 0 : i > 6 ? 6 : i]; }

} // namespace mousiki

// The rules of the VIDEO SETTINGS / VIDEO OPTIONS menus (video_menu_rules.h).
#include "video_menu_rules.h"

#include <algorithm>

#include "settings.h"
#include "video_fx.h"

namespace mousiki {

int percent_ring(int v, int dir) { return (((std::clamp(v, 0, 100) / 5) + (dir < 0 ? 20 : 1)) % 21) * 5; }
int choice_ring(int v, int n, int dir) { return (std::clamp(v, 0, n - 1) + (dir < 0 ? n - 1 : 1)) % n; }

int video_row_step(const std::vector<int>& rows, int sel, int by, bool wrap) {
    if (rows.empty()) return sel;
    const int n = static_cast<int>(rows.size());
    int i = static_cast<int>(std::find(rows.begin(), rows.end(), sel) - rows.begin());
    if (i >= n) return rows[static_cast<size_t>(by < 0 ? n - 1 : 0)];
    i = wrap ? ((i + by) % n + n) % n : std::clamp(i + by, 0, n - 1);
    return rows[static_cast<size_t>(i)];
}

const char* video_row_label(int id) {
    switch (id) {
        case kVmVideoMode: return "Use Video in Lyrics Field";
        case kVmLyrics: return "Include Lyrics";
        case kVmAutoVideo: return "Auto Video";
        case kVmCover: return "Disk/Cover/Thumbnail";
        case kVmCoverSat: return "Cover Gradient Saturation";
        case kVmSize: return "Video Size";
        case kVmRounded: return "Rounded Corners";
        case kVmEffect: return "Effect";
        case kVmEffToggle: return "Effect Toggle";
        case kVmBase: return "Base Layer";
        case kVmFxContrast: return "Effect Contrast";
        case kVmContrast: return "Contrast";
        case kVmBrightness: return "Brightness";
        case kVmColors: return "Colors";
        case kVmChroma: return "Chromatic Aberration";
        case kVmDither: return "Dither Pattern";
        case kVmGradSat: return "Gradient Saturation";
        case kVmGradVivid: return "Gradient Vividness";
        case kVmResolution: return "Resolution";
        case kVmFrameRate: return "Frame Rate";
        case kVmBuffer: return "Buffer";
        case kVmClap: return "Show Clap Loading";
        case kVmIndSet: return "Set current values as individual settings";
        case kVmIndRevert: return "Reset to last track settings";
        case kVmIndReset: return "Reset individual values to default settings";
        case kVmIndCopy: return "Set individual settings as default settings";
        case kVmUndo: return "Undo change";
        case kVmIndOn: return "Use individual settings for this track";
        case kVmMp4AudioRow: return "Use mp4 audio for this track";
        case kVmFullScreen: return "Full Screen Video";
        case kVmCouple: return "Manually Couple Local Files";
        case kVmQuickSearch: return "Quick Search/Down. YT";
        case kVmFetchMenu: return "General Fetch Videos Menu";
        case kVmDeleteVideo: return "Delete Current Video";
        case kVmRefetchVideo: return "Refetch this Video";
        default: return "";
    }
}

std::vector<int> video_rows(bool has_video, bool restricted, bool big, bool pair) {
    auto visible = [&](int id) {
        switch (id) {
            case kVmCouple:
            case kVmQuickSearch:
            case kVmFetchMenu: return true;   // (Videos for songs: always -- with a video only the other groups are there too)
            case kVmDeleteVideo:
            case kVmRefetchVideo: return has_video;           // (This track's video)
            case kVmFullScreen: return !big && !restricted;
            case kVmMp4AudioRow: return has_video && pair;                         // (a song paired with a video)
            default: return !restricted;
        }
    };
    std::vector<int> v;
    for (int id = 0; id < kVmRowCount; ++id) {
        if (visible(id)) v.push_back(id);
        if (id == kVmIndOn && visible(kVmMp4AudioRow)) v.push_back(kVmMp4AudioRow);
    }
    return v;
}

bool video_row_per_track(int row) {
    return row == kVmLyrics || row == kVmSize || row == kVmRounded || row == kVmEffect || row == kVmEffToggle || row == kVmBase || row == kVmFxContrast ||
        row == kVmContrast || row == kVmBrightness || row == kVmColors || row == kVmChroma || row == kVmDither || row == kVmGradSat || row == kVmGradVivid ||
        row == kVmResolution;
}

bool video_track_any(const VideoTrackOpts& o) {
    return o.on >= 0 || o.size >= 0 || o.fx >= 0 || o.contrast >= 0 || o.colors >= 0 || o.chroma >= 0 || o.res >= 0 || o.round >= 0 || o.lyrics >= 0 ||
        o.brightness >= 0 || o.dither >= 0 || o.gsat >= 0 || o.gvivid >= 0 || o.base >= 0 || o.fxc >= 0;
}

bool video_values_default(const VideoTrackOpts& L, const Settings& s) {
    auto d = [](int own, int gen) { return own < 0 || own == gen; };
    return d(L.lyrics, s.video_lyrics) && d(L.size, s.video_size) && d(L.round, s.video_round ? 1 : 0) &&
        (L.fx < 0 || video_fx_canon(L.fx) == video_fx_canon(s.video_fx)) && d(L.base, s.video_base) && d(L.fxc, s.video_fxc) &&
        d(L.contrast, s.video_contrast) && d(L.brightness, s.video_brightness) && d(L.colors, s.video_colors) && d(L.chroma, s.video_chroma) &&
        d(L.dither, s.video_dither) && d(L.gsat, s.video_grad_sat) && d(L.gvivid, s.video_grad_vivid) && d(L.res, s.video_res);
}

VideoTrackOpts video_in_force(const VideoTrackOpts& L, const Settings& s) {
    VideoTrackOpts v = L;
    auto f = [](int& own, int gen) {
        if (own < 0) own = gen;
    };
    f(v.lyrics, s.video_lyrics);
    f(v.size, s.video_size);
    f(v.round, s.video_round ? 1 : 0);
    v.fx = L.fx >= 0 ? video_fx_canon(L.fx) : (s.video_fx_on ? video_fx_canon(s.video_fx) : 0);
    f(v.base, s.video_base);
    f(v.fxc, s.video_fxc);
    f(v.contrast, s.video_contrast);
    f(v.brightness, s.video_brightness);
    f(v.colors, s.video_colors);
    f(v.chroma, s.video_chroma);
    f(v.dither, s.video_dither);
    f(v.gsat, s.video_grad_sat);
    f(v.gvivid, s.video_grad_vivid);
    f(v.res, s.video_res);
    v.mp4audio = -1; // (not a value of the menus' rows)
    return v;
}

bool video_same_in_force(const VideoTrackOpts& a, const VideoTrackOpts& b, const Settings& s) { return video_in_force(a, s) == video_in_force(b, s); }

bool video_temp_row_step(VideoTrackOpts& o, int row, int dir, bool reset, const Settings& s) {
    auto pct = [&](int cur, int gen) { return percent_ring(cur >= 0 ? cur : gen, dir); };
    auto cyc = [&](int cur, int gen, int n) { return choice_ring(cur >= 0 ? cur : gen, n, dir); };
    switch (row) {
        case kVmLyrics: o.lyrics = reset ? -1 : cyc(o.lyrics, s.video_lyrics, 4); break;
        case kVmSize: o.size = reset ? -1 : cyc(o.size, s.video_size, 4); break;
        case kVmRounded: o.round = reset ? -1 : ((o.round >= 0 ? o.round == 1 : s.video_round) ? 0 : 1); break;
        case kVmEffect: o.fx = reset ? -1 : video_fx_canon(video_fx_step(o.fx >= 0 ? o.fx : s.video_fx, dir)); break;
        case kVmEffToggle: {   // (the track's own effect: none <-> the general one, or the first effect when that is none)
            const int cur = o.fx >= 0 ? o.fx : (s.video_fx_on ? s.video_fx : 0);
            o.fx = reset ? -1 : cur != 0 ? 0 : (s.video_fx != 0 ? video_fx_canon(s.video_fx) : video_fx_canon(video_fx_step(0, 1)));
            break;
        }
        case kVmBase: o.base = reset ? -1 : cyc(o.base, s.video_base, kBaseLayers); break;
        case kVmFxContrast: o.fxc = reset ? -1 : cyc(o.fxc, s.video_fxc, kFxContrasts); break;
        case kVmContrast: o.contrast = reset ? -1 : pct(o.contrast, s.video_contrast); break;
        case kVmBrightness: o.brightness = reset ? -1 : pct(o.brightness, s.video_brightness); break;
        case kVmColors: o.colors = reset ? -1 : pct(o.colors, s.video_colors); break;
        case kVmChroma: o.chroma = reset ? -1 : cyc(o.chroma, s.video_chroma, kChromaLevels); break;
        case kVmDither: o.dither = reset ? -1 : cyc(o.dither, s.video_dither, kDitherPatterns); break;
        case kVmGradSat: o.gsat = reset ? -1 : pct(o.gsat, s.video_grad_sat); break;
        case kVmGradVivid: o.gvivid = reset ? -1 : pct(o.gvivid, s.video_grad_vivid); break;
        case kVmResolution: o.res = reset ? -1 : cyc(o.res, s.video_res, 3); break;
        default: return false;
    }
    return true;
}

std::string video_row_text(int row, const VideoTrackOpts& L, bool act, const Settings& s, bool sixel) {
    auto pick = [&](int own, int gen) { return own >= 0 ? own : gen; };
    auto tag = [&](int own, int gen) { return act && (own < 0 || own == gen) ? std::string("  (default)") : std::string(); };
    auto pct = [&](int own, int gen) { return std::to_string(std::clamp(pick(own, gen), 0, 100)) + " %" + tag(own, gen); };
    switch (row) {
        case kVmLyrics: return std::string(lyr_mode_name(std::clamp(pick(L.lyrics, s.video_lyrics), 0, 3))) + tag(L.lyrics, s.video_lyrics);
        case kVmSize: {
            const int v = pick(L.size, s.video_size);
            return std::string(v == 1 ? "cropped" : v == 2 ? "full" : v == 3 ? "framed" : "regular") + tag(L.size, s.video_size);
        }
        case kVmRounded: return std::string((L.round >= 0 ? L.round == 1 : s.video_round) ? "on" : "off") + tag(L.round, s.video_round ? 1 : 0);
        case kVmEffect:
            return std::string(video_fx_name(video_fx_canon(pick(L.fx, s.video_fx)))) + tag(L.fx >= 0 ? video_fx_canon(L.fx) : -1, video_fx_canon(s.video_fx));
        case kVmEffToggle: {
            const int fx = L.fx >= 0 ? video_fx_canon(L.fx) : (s.video_fx_on ? video_fx_canon(s.video_fx) : 0);
            return std::string(fx != 0 ? "on" : "off") + tag(L.fx >= 0 ? (fx != 0 ? 1 : 0) : -1, 1);
        }
        case kVmBase: return std::string(base_name(std::clamp(pick(L.base, s.video_base), 0, kBaseLayers - 1))) + tag(L.base, s.video_base);
        case kVmFxContrast: return std::string(fxc_name(std::clamp(pick(L.fxc, s.video_fxc), 0, kFxContrasts - 1))) + tag(L.fxc, s.video_fxc);
        case kVmContrast: return pct(L.contrast, s.video_contrast);
        case kVmBrightness: return pct(L.brightness, s.video_brightness);
        case kVmColors: return pct(L.colors, s.video_colors);
        case kVmChroma: return std::string(chroma_name(std::clamp(pick(L.chroma, s.video_chroma), 0, kChromaLevels - 1))) + tag(L.chroma, s.video_chroma);
        case kVmDither: return std::string(dither_name(std::clamp(pick(L.dither, s.video_dither), 0, kDitherPatterns - 1))) + tag(L.dither, s.video_dither);
        case kVmGradSat: return pct(L.gsat, s.video_grad_sat);
        case kVmGradVivid: return pct(L.gvivid, s.video_grad_vivid);
        case kVmResolution: return video_res_label(std::clamp(pick(L.res, s.video_res), 0, 2), sixel) + tag(L.res, s.video_res);
        case kVmVideoMode: return s.video_mode ? "true" : "false";
        case kVmAutoVideo: return s.video_auto ? "true" : "false";
        case kVmCover: return s.video_cover == 1 ? "thumbnail" : s.video_cover == 2 ? "disk" : s.video_cover == 3 ? "thumbnail fallback" : "cover";
        case kVmCoverSat: return std::to_string(std::clamp(s.cover_grad_sat, 0, 100)) + " %";
        case kVmFrameRate: return s.video_fps >= 60 ? "60" : "25";
        case kVmBuffer: return std::to_string(s.video_buffer) + " MB";
        case kVmClap: return s.video_clap == 2 ? "none" : s.video_clap == 0 ? "text note" : "clap";
        default: return std::string();
    }
}

void video_copy_defaults(VideoTrackOpts& o, const Settings& s) {
    o.fx = video_fx_canon(s.video_fx);
    o.base = s.video_base;
    o.fxc = s.video_fxc;
    o.contrast = s.video_contrast;
    o.brightness = s.video_brightness;
    o.colors = s.video_colors;
    o.chroma = s.video_chroma;
    o.dither = s.video_dither;
    o.gsat = s.video_grad_sat;
    o.gvivid = s.video_grad_vivid;
    o.res = s.video_res;
    o.round = s.video_round ? 1 : 0;
    o.size = s.video_size;
    o.lyrics = s.video_lyrics;
}

void video_make_default(const VideoTrackOpts& L, Settings& s) {
    if (L.fx >= 0) s.video_fx = video_fx_canon(L.fx);
    if (L.base >= 0) s.video_base = L.base;
    if (L.fxc >= 0) s.video_fxc = L.fxc;
    if (L.contrast >= 0) s.video_contrast = L.contrast;
    if (L.brightness >= 0) s.video_brightness = L.brightness;
    if (L.colors >= 0) s.video_colors = L.colors;
    if (L.chroma >= 0) s.video_chroma = L.chroma;
    if (L.dither >= 0) s.video_dither = L.dither;
    if (L.gsat >= 0) s.video_grad_sat = L.gsat;
    if (L.gvivid >= 0) s.video_grad_vivid = L.gvivid;
    if (L.res >= 0) s.video_res = L.res;
    if (L.round >= 0) s.video_round = L.round == 1;
    if (L.size >= 0) s.video_size = L.size;
    if (L.lyrics >= 0) s.video_lyrics = L.lyrics;
}

void vm_take_settings(VmSnap& v, const Settings& s) {
    v.lyrics = s.video_lyrics;
    v.size = s.video_size;
    v.round = s.video_round;
    v.fx = s.video_fx;
    v.base_l = s.video_base;
    v.fxc = s.video_fxc;
    v.contrast = s.video_contrast;
    v.brightness = s.video_brightness;
    v.colors = s.video_colors;
    v.chroma = s.video_chroma;
    v.dither = s.video_dither;
    v.gsat = s.video_grad_sat;
    v.gvivid = s.video_grad_vivid;
    v.res = s.video_res;
    v.fps = s.video_fps;
    v.buffer = s.video_buffer;
    v.clap = s.video_clap;
    v.cover_sat = s.cover_grad_sat;
}

void vm_restore_settings(const VmSnap& v, Settings& s) {
    s.video_lyrics = v.lyrics;
    s.video_size = v.size;
    s.video_round = v.round;
    s.video_fx = v.fx;
    s.video_base = v.base_l;
    s.video_fxc = v.fxc;
    s.video_contrast = v.contrast;
    s.video_brightness = v.brightness;
    s.video_colors = v.colors;
    s.video_chroma = v.chroma;
    s.video_dither = v.dither;
    s.video_grad_sat = v.gsat;
    s.video_grad_vivid = v.gvivid;
    s.video_res = v.res;
    s.video_fps = v.fps;
    s.video_buffer = v.buffer;
    s.video_clap = v.clap;
    s.cover_grad_sat = v.cover_sat;
}

bool vm_same(const VmSnap& a, const VmSnap& b) {
    return a.tmp == b.tmp && a.base == b.base && a.tmp_on == b.tmp_on && a.lyrics == b.lyrics && a.size == b.size && a.round == b.round && a.fx == b.fx &&
        a.base_l == b.base_l && a.fxc == b.fxc && a.contrast == b.contrast && a.brightness == b.brightness && a.colors == b.colors && a.chroma == b.chroma &&
        a.dither == b.dither && a.gsat == b.gsat && a.gvivid == b.gvivid && a.res == b.res && a.fps == b.fps && a.buffer == b.buffer && a.clap == b.clap &&
        a.cover_sat == b.cover_sat;
}

bool vm_same_in_force(const VmSnap& a, const VmSnap& b, const Settings& now) {
    Settings sa = now, sb = now;
    vm_restore_settings(a, sa);
    vm_restore_settings(b, sb);
    VmSnap x = a, y = b;
    x.tmp = video_in_force(a.tmp, sa);
    x.base = video_in_force(a.base, sa);
    y.tmp = video_in_force(b.tmp, sb);
    y.base = video_in_force(b.base, sb);
    return vm_same(x, y);
}

}  // namespace mousiki

// The rules of the STYLE overlay (cover_style_edit.h).
#include "cover_style_edit.h"

#include "settings.h"
#include "video_fx.h"

namespace muisc {

int cover_style_step(int cur, int dir, int max_value, int step) {
    const int count = max_value / step + 2;   // the values and "as in Settings"
    int idx = cur < 0 ? 0 : cur / step + 1;
    idx = ((idx + dir) % count + count) % count;
    return idx == 0 ? -1 : (idx - 1) * step;
}

void cover_style_row_step(CoverStyle& st, StyleRow row, int dir, bool reset) {
    switch (row) {
        case kStLook: st.look = reset ? -1 : cover_style_step(st.look, dir, kCoverLookCount - 1, 1); break;
        case kStCoverContrast: st.contrast = reset ? -1 : cover_style_step(st.contrast, dir, 200, 5); break;
        case kStCoverBrightness: st.brightness = reset ? -1 : cover_style_step(st.brightness, dir, 100, 5); break;
        case kStCoverColors: st.colors = reset ? -1 : cover_style_step(st.colors, dir, 100, 5); break;
        case kStCoverGradSat: st.gsat = reset ? -1 : cover_style_step(st.gsat, dir, 100, 5); break;
        case kStCoverVivid: st.vivid = reset ? -1 : cover_style_step(st.vivid, dir, 150, 5); break;
        case kStCoverChroma: st.chroma = reset ? -1 : cover_style_step(st.chroma, dir, kChromaLevels - 1, 1); break;
        default: break;
    }
}

void video_opts_row_step(VideoTrackOpts& o, StyleRow row, int dir, bool reset) {
    switch (row) {
        case kStVideoOn: o.on = reset ? -1 : (o.on == 0 ? -1 : 0); break;
        case kStVideoLyrics: o.lyrics = reset ? -1 : cover_style_step(o.lyrics, dir, 3, 1); break;   // as in the VIDEO SETTINGS, none, lyrics, lyrics + translation, translation
        case kStVideoSize: o.size = reset ? -1 : (o.size + 1 + (dir > 0 ? 1 : 4)) % 5 - 1; break;   // -1, 0, 1, 2, 3 round
        case kStVideoEffect: o.fx = reset ? -1 : video_fx_step(o.fx, dir, true); break;   // "as in the VIDEO SETTINGS", then the effects in the order of the list
        case kStVideoContrast: o.contrast = reset ? -1 : cover_style_step(o.contrast, dir, 100, 5); break;
        case kStVideoBrightness: o.brightness = reset ? -1 : cover_style_step(o.brightness, dir, 100, 5); break;
        case kStVideoColors: o.colors = reset ? -1 : cover_style_step(o.colors, dir, 100, 5); break;
        case kStVideoChroma: o.chroma = reset ? -1 : cover_style_step(o.chroma, dir, kChromaLevels - 1, 1); break;
        case kStVideoBase: o.base = reset ? -1 : cover_style_step(o.base, dir, kBaseLayers - 1, 1); break;
        case kStVideoFxContrast: o.fxc = reset ? -1 : cover_style_step(o.fxc, dir, kFxContrasts - 1, 1); break;
        case kStVideoDither: o.dither = reset ? -1 : cover_style_step(o.dither, dir, kDitherPatterns - 1, 1); break;
        case kStVideoGradSat: o.gsat = reset ? -1 : cover_style_step(o.gsat, dir, 100, 5); break;
        case kStVideoResolution: o.res = reset ? -1 : cover_style_step(o.res, dir, 2, 1); break;
        default: o.round = reset ? -1 : cover_style_step(o.round, dir, 1, 1); break;
    }
}

bool cover_style_any(const CoverStyle& st) {
    return !(st.look < 0 && st.contrast < 0 && st.brightness < 0 && st.colors < 0 && st.chroma < 0 && st.gsat < 0 && st.vivid < 0);
}

bool cover_style_differs(const CoverStyle& st, const Settings& s) {
    return (st.look >= 0 && st.look != s.cover_mode) || (st.contrast >= 0 && st.contrast != s.cover_contrast) || (st.brightness >= 0 && st.brightness != s.cover_brightness) ||
           (st.colors >= 0 && st.colors != s.cover_colors) || (st.chroma >= 0 && st.chroma != s.cover_chroma) || (st.gsat >= 0 && st.gsat != s.cover_grad_sat) ||
           (st.vivid >= 0 && st.vivid != s.cover_vivid_eff());
}

bool cover_style_all_zero(const CoverStyle& st) {
    return st.contrast == 0 && st.brightness == 0 && st.colors == 0 && st.chroma == 0 && st.gsat == 0 && st.vivid == 0;
}

void cover_style_zero(CoverStyle& st) { st.contrast = st.brightness = st.colors = st.chroma = st.gsat = st.vivid = 0; }

void cover_style_make_default(const CoverStyle& st, Settings& s) {
    if (st.look >= 0) s.cover_mode = st.look;
    if (st.contrast >= 0) s.cover_contrast = st.contrast;
    if (st.brightness >= 0) s.cover_brightness = st.brightness;
    if (st.colors >= 0) s.cover_colors = st.colors;
    if (st.chroma >= 0) s.cover_chroma = st.chroma;
    if (st.gsat >= 0) s.cover_grad_sat = st.gsat;
    if (st.vivid >= 0) s.cover_vivid = st.vivid;
}

void cover_undo_take_settings(CoverUndo& u, const Settings& s) {
    u.mode = s.cover_mode; u.contrast = s.cover_contrast; u.brightness = s.cover_brightness; u.colors = s.cover_colors;
    u.chroma = s.cover_chroma; u.gsat = s.cover_grad_sat; u.vivid = s.cover_vivid;
}

void cover_undo_restore_settings(const CoverUndo& u, Settings& s) {
    s.cover_mode = u.mode; s.cover_contrast = u.contrast; s.cover_brightness = u.brightness; s.cover_colors = u.colors;
    s.cover_chroma = u.chroma; s.cover_grad_sat = u.gsat; s.cover_vivid = u.vivid;
}

bool cover_undo_same(const CoverUndo& a, const CoverUndo& b) {
    return a.st.look == b.st.look && a.st.contrast == b.st.contrast && a.st.brightness == b.st.brightness && a.st.colors == b.st.colors && a.st.chroma == b.st.chroma &&
           a.st.gsat == b.st.gsat && a.st.vivid == b.st.vivid && a.album_look == b.album_look && a.mode == b.mode && a.contrast == b.contrast && a.brightness == b.brightness &&
           a.colors == b.colors && a.chroma == b.chroma && a.gsat == b.gsat && a.vivid == b.vivid;
}

}  // namespace muisc

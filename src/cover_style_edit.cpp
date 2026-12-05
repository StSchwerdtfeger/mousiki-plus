// The rules of the STYLE overlay (cover_style_edit.h).
#include "cover_style_edit.h"

#include "settings.h"
#include "video_fx.h"

namespace mousiki {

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

bool cover_style_any(const CoverStyle& st) {
    return !(st.look < 0 && st.contrast < 0 && st.brightness < 0 && st.colors < 0 && st.chroma < 0 && st.gsat < 0 && st.vivid < 0);
}

bool cover_style_differs(const CoverStyle& st, const Settings& s) {
    return (st.look >= 0 && st.look != s.cover_mode) || (st.contrast >= 0 && st.contrast != s.cover_contrast) ||
        (st.brightness >= 0 && st.brightness != s.cover_brightness) || (st.colors >= 0 && st.colors != s.cover_colors) ||
        (st.chroma >= 0 && st.chroma != s.cover_chroma) || (st.gsat >= 0 && st.gsat != s.cover_grad_sat) || (st.vivid >= 0 && st.vivid != s.cover_vivid_eff());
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
    u.mode = s.cover_mode;
    u.contrast = s.cover_contrast;
    u.brightness = s.cover_brightness;
    u.colors = s.cover_colors;
    u.chroma = s.cover_chroma;
    u.gsat = s.cover_grad_sat;
    u.vivid = s.cover_vivid;
}

void cover_undo_restore_settings(const CoverUndo& u, Settings& s) {
    s.cover_mode = u.mode;
    s.cover_contrast = u.contrast;
    s.cover_brightness = u.brightness;
    s.cover_colors = u.colors;
    s.cover_chroma = u.chroma;
    s.cover_grad_sat = u.gsat;
    s.cover_vivid = u.vivid;
}

bool cover_undo_same(const CoverUndo& a, const CoverUndo& b) {
    return a.st.look == b.st.look && a.st.contrast == b.st.contrast && a.st.brightness == b.st.brightness && a.st.colors == b.st.colors &&
        a.st.chroma == b.st.chroma && a.st.gsat == b.st.gsat && a.st.vivid == b.st.vivid && a.album_look == b.album_look && a.mode == b.mode &&
        a.contrast == b.contrast && a.brightness == b.brightness && a.colors == b.colors && a.chroma == b.chroma && a.gsat == b.gsat && a.vivid == b.vivid;
}

}  // namespace mousiki

// The rules of the visuals overlay (milkdrop_menu_rules.h).
#include "milkdrop_menu_rules.h"

#include "settings.h"
#include "video_fx.h"

namespace mousiki {

namespace mdmenu {

const char* md_label(int row, bool ts) {
    switch (row) {
        case kMdPreset: return "Preset";
        case kMdBrowse: return "Preset Overlay";
        case kMdRandom: return "Random Preset";
        case kMdLock: return "Lock Preset";
        case kMdName: return "Show Preset Name";
        case kMdUseFx: return "Use Effect";
        case kMdFx: return "Effect";
        case kMdView: return ts ? "MilkDrop (this track)" : "Auto MilkDrop";
        case kMdIndSet: return "Set current values as individual settings";
        case kMdIndRevert: return "Reset to last track settings";
        case kMdIndReset: return "Reset individual values to default settings";
        case kMdIndCopy: return "Set individual settings as default settings";
        case kMdUndo: return "Undo change";
        case kMdIndOn: return "Use individual settings for this track";
        case kMdBright: return "Brightness";
        case kMdSat: return "Saturation";
        case kMdContrast: return "Contrast";
        case kMdDither: return "Dither Pattern";
        case kMdDuration: return "Preset Duration";
        case kMdShuffle: return "Shuffle All Presets";
        case kMdFolder: return "Shuffle Folder";
        case kMdFavShuffle: return "Shuffle Favourites";
        case kMdHardCuts: return "Hard Cuts";
        case kMdCutSens: return "Hard Cut Sensitivity";
        case kMdTransition: return "Preset Transition";
        case kMdHcd: return "Hard Cut Interval";
        case kMdVar: return "Duration Variance";
        case kMdFps: return "Frame Rate";
        case kMdRes: return "Resolution";
        case kMdGpu: return "GPU";
        case kMdColors: return "Sixel Colours";
        case kMdMesh: return "Mesh Detail";
        case kMdAspect: return "Aspect Correction";
        case kMdRatio: return "Aspect Ratio";
        case kMdClean: return "Clean Start";
        default: return "";
    }
}

const char* md_category(int row) {
    return row < kMdIndSet  ? "GENERAL"
        : row < kMdBright   ? "INDIVIDUAL TRACK SETTINGS MANAGEMENT"
        : row < kMdDuration ? "PICTURE"
        : row < kMdFps      ? "SHUFFLE / TRANSITION"
                            : "GRAPHICS / PERFORMANCE";
}

bool md_action_row(int row) { return row >= kMdIndSet && row <= kMdUndo; }

bool md_rec_row(int row) {
    return row == kMdPreset || row == kMdLock || row == kMdName || row == kMdUseFx || row == kMdFx || row == kMdDuration || row == kMdShuffle ||
        row == kMdFavShuffle || row == kMdHardCuts || row == kMdCutSens || row == kMdTransition;
}

bool md_global_row(int row) {
    return row == kMdFolder || row == kMdBright || row == kMdSat || row == kMdContrast || row == kMdDither || row == kMdFps || row == kMdRes || row == kMdGpu ||
        row == kMdColors || row == kMdHcd || row == kMdVar || row == kMdMesh || row == kMdAspect || row == kMdRatio || row == kMdClean;
}

}  // namespace mdmenu

using namespace mdmenu;

MdEff md_eff(const MilkdropTrackOpts& t, const Settings& s) {
    MdEff e;
    e.dur = t.dur >= 0 ? t.dur : std::max(0, s.milkdrop_preset_secs);
    e.shuffle = t.shuf >= 0 ? t.shuf == 1 : s.milkdrop_shuffle;
    e.favs = t.favs >= 0 ? t.favs == 1 : s.milkdrop_fav_shuffle;
    e.cuts = t.cuts >= 0 ? t.cuts == 1 : s.milkdrop_hard_cuts;
    e.fx_on = t.fxon >= 0 ? t.fxon == 1 : s.milkdrop_fx_on;
    e.name = t.name >= 0 ? t.name == 1 : s.milkdrop_show_name;
    e.cut_sens = std::clamp(t.hcs >= 0 ? t.hcs : s.milkdrop_cut_sens, 5, 60);
    e.trans = std::clamp(t.trans >= 0 ? t.trans : s.milkdrop_transition, 0, 10);
    return e;
}

bool md_track_wants_lock(const MilkdropTrackOpts& mo) { return (!mo.preset.empty() && mo.keep != 0) || mo.keep == 1; }

bool md_track_has(int i, const MilkdropTrackOpts& t) {
    return (i == kMdDuration && t.dur >= 0) || (i == kMdShuffle && t.shuf >= 0) || (i == kMdFavShuffle && t.favs >= 0) || (i == kMdCutSens && t.hcs >= 0) ||
        (i == kMdHardCuts && t.cuts >= 0) || (i == kMdTransition && t.trans >= 0) || (i == kMdUseFx && t.fxon >= 0) || (i == kMdFx && t.fx >= 0) ||
        (i == kMdName && t.name >= 0) || (i == kMdPreset && !t.preset.empty()) || (i == kMdLock && t.keep >= 0);
}

bool md_track_any(const MilkdropTrackOpts& t) {
    for (int i = 0; i < kMdRows; ++i)
        if (md_track_has(i, t)) return true;
    return t.on >= 0;
}

bool md_values_default(const MilkdropTrackOpts& r, const Settings& s) {
    const MdEff e = md_eff(r, s), g = md_eff(MilkdropTrackOpts{}, s);
    return e.dur == g.dur && e.shuffle == g.shuffle && e.favs == g.favs && e.cuts == g.cuts && e.fx_on == g.fx_on && e.name == g.name &&
        e.cut_sens == g.cut_sens && e.trans == g.trans && (r.fx < 0 || video_fx_canon(r.fx) == video_fx_canon(s.milkdrop_fx)) &&
        (r.keep < 0 || (r.keep == 1) == s.milkdrop_lock) && r.preset.empty();
}

bool md_edit_record(MilkdropTrackOpts& mo, int row, int dir, bool reset, const Settings& s) {
    const MdEff e = md_eff(mo, s);
    auto flag = [&](int& f, bool eff_now) { f = reset ? -1 : eff_now ? 0 : 1; };
    switch (row) {
        case kMdLock: mo.keep = reset ? -1 : md_track_wants_lock(mo) ? 0 : 1; return true;
        case kMdDuration: mo.dur = reset ? -1 : md_step(kMdDurSteps, e.dur, dir); return true;
        case kMdShuffle: flag(mo.shuf, e.shuffle); return true;
        case kMdFavShuffle: flag(mo.favs, e.favs); return true;
        case kMdCutSens: mo.hcs = reset ? -1 : md_step(kMdCutSensSteps, e.cut_sens, dir); return true;
        case kMdHardCuts: flag(mo.cuts, e.cuts); return true;
        case kMdTransition: mo.trans = reset ? -1 : std::clamp(e.trans + dir, 0, 10); return true;
        case kMdUseFx: flag(mo.fxon, e.fx_on); return true;
        case kMdFx:
            if (reset) mo.fx = -1;
            else mo.fx = video_fx_step(mo.fx >= 0 ? mo.fx : video_fx_canon(s.milkdrop_fx), dir);
            return true;
        case kMdName: flag(mo.name, e.name); return true;
        default: return false;
    }
}

void md_copy_defaults(MilkdropTrackOpts& mo, const Settings& s) {
    const MdEff e = md_eff(MilkdropTrackOpts{}, s);
    mo.dur = e.dur;
    mo.shuf = e.shuffle ? 1 : 0;
    mo.favs = e.favs ? 1 : 0;
    mo.cuts = e.cuts ? 1 : 0;
    mo.hcs = e.cut_sens;
    mo.trans = e.trans;
    mo.fxon = e.fx_on ? 1 : 0;
    mo.name = e.name ? 1 : 0;
    mo.fx = video_fx_canon(s.milkdrop_fx);
}

void md_make_default(const MilkdropTrackOpts& src, Settings& s) {
    if (src.dur >= 0) s.milkdrop_preset_secs = src.dur;
    if (src.shuf >= 0) s.milkdrop_shuffle = src.shuf == 1;
    if (src.favs >= 0) s.milkdrop_fav_shuffle = src.favs == 1;
    if (src.cuts >= 0) s.milkdrop_hard_cuts = src.cuts == 1;
    if (src.hcs >= 0) s.milkdrop_cut_sens = src.hcs;
    if (src.trans >= 0) s.milkdrop_transition = src.trans;
    if (src.fxon >= 0) s.milkdrop_fx_on = src.fxon == 1;
    if (src.name >= 0) s.milkdrop_show_name = src.name == 1;
    if (src.fx >= 0) s.milkdrop_fx = video_fx_canon(src.fx);
    if (src.keep >= 0) s.milkdrop_lock = src.keep == 1;
}

void md_take_settings(MdSnap& v, const Settings& s) {
    v.secs = s.milkdrop_preset_secs;
    v.cut_sens = s.milkdrop_cut_sens;
    v.trans = s.milkdrop_transition;
    v.fps = s.milkdrop_fps;
    v.res = s.milkdrop_res;
    v.bright = s.milkdrop_bright;
    v.sat = s.milkdrop_sat;
    v.contrast = s.milkdrop_contrast;
    v.dither = s.milkdrop_dither;
    v.hcd = s.milkdrop_hcd;
    v.var = s.milkdrop_var;
    v.mesh = s.milkdrop_mesh;
    v.ratio = s.milkdrop_ratio;
    v.fx = s.milkdrop_fx;
    v.shuffle = s.milkdrop_shuffle;
    v.fav = s.milkdrop_fav_shuffle;
    v.cuts = s.milkdrop_hard_cuts;
    v.aspect = s.milkdrop_aspect;
    v.clean = s.milkdrop_clean;
    v.fx_on = s.milkdrop_fx_on;
    v.fixed = s.milkdrop_fixed_colors;
    v.name = s.milkdrop_show_name;
    v.autom = s.milkdrop_auto;
    v.lock_setting = s.milkdrop_lock;
    v.folder = s.milkdrop_shuffle_folder;
    v.gpu = s.milkdrop_gpu;
    v.defpreset = s.milkdrop_default_preset;
}

void md_restore_settings(const MdSnap& v, Settings& s) {
    s.milkdrop_preset_secs = v.secs;
    s.milkdrop_cut_sens = v.cut_sens;
    s.milkdrop_transition = v.trans;
    s.milkdrop_fps = v.fps;
    s.milkdrop_res = v.res;
    s.milkdrop_bright = v.bright;
    s.milkdrop_sat = v.sat;
    s.milkdrop_contrast = v.contrast;
    s.milkdrop_dither = v.dither;
    s.milkdrop_hcd = v.hcd;
    s.milkdrop_var = v.var;
    s.milkdrop_mesh = v.mesh;
    s.milkdrop_ratio = v.ratio;
    s.milkdrop_fx = v.fx;
    s.milkdrop_shuffle = v.shuffle;
    s.milkdrop_fav_shuffle = v.fav;
    s.milkdrop_hard_cuts = v.cuts;
    s.milkdrop_aspect = v.aspect;
    s.milkdrop_clean = v.clean;
    s.milkdrop_fx_on = v.fx_on;
    s.milkdrop_fixed_colors = v.fixed;
    s.milkdrop_show_name = v.name;
    s.milkdrop_lock = v.lock_setting;
    s.milkdrop_shuffle_folder = v.folder;
    s.milkdrop_gpu = v.gpu;
    s.milkdrop_default_preset = v.defpreset;
}

bool md_same(const MdSnap& a, const MdSnap& b) {
    return a.trk == b.trk && a.preset_changed == b.preset_changed && a.preset == b.preset && a.locked == b.locked && a.secs == b.secs &&
        a.cut_sens == b.cut_sens && a.trans == b.trans && a.fps == b.fps && a.res == b.res && a.bright == b.bright && a.sat == b.sat &&
        a.contrast == b.contrast && a.dither == b.dither && a.hcd == b.hcd && a.var == b.var && a.mesh == b.mesh && a.ratio == b.ratio && a.fx == b.fx &&
        a.shuffle == b.shuffle && a.fav == b.fav && a.cuts == b.cuts && a.aspect == b.aspect && a.clean == b.clean && a.fx_on == b.fx_on &&
        a.fixed == b.fixed && a.name == b.name && a.autom == b.autom && a.lock_setting == b.lock_setting && a.folder == b.folder && a.gpu == b.gpu &&
        a.defpreset == b.defpreset;
}

}  // namespace mousiki

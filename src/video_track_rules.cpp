// How a video is shown (video_track_rules.h).
#include "video_track_rules.h"

#include <algorithm>

#include "settings.h"

namespace mousiki {

int video_size_of(const VideoTrackOpts& own, const Settings& s) { return std::clamp(own.size >= 0 ? own.size : s.video_size, 0, 3); }
bool video_lyrics_of(const VideoTrackOpts& own, const Settings& s) { return own.lyrics >= 0 ? own.lyrics != 0 : s.video_lyrics; }
bool video_round_of(const VideoTrackOpts& own, const Settings& s) { return own.round >= 0 ? own.round != 0 : s.video_round; }
int video_res_of(const VideoTrackOpts& own, const Settings& s) { return std::clamp(own.res >= 0 ? own.res : s.video_res, 0, 2); }

int video_fx_of(const VideoTrackOpts& own, const Settings& s) {
    if (own.fx < 0 && !s.video_fx_on) return 0;   // (Effect Toggle off: none; a track's own effect is always in force)
    return video_fx_canon(std::clamp(own.fx >= 0 ? own.fx : s.video_fx, 0, kVideoFxCount - 1));
}

VideoLook video_look_of(const VideoTrackOpts& o, const Settings& s) {
    VideoLook l;
    l.fx = video_fx_of(o, s);
    l.contrast = o.contrast >= 0 ? o.contrast : s.video_contrast;
    l.brightness = o.brightness >= 0 ? o.brightness : s.video_brightness;
    l.colors = o.colors >= 0 ? o.colors : s.video_colors;
    l.chroma = o.chroma >= 0 ? o.chroma : s.video_chroma;
    l.dither = o.dither >= 0 ? o.dither : s.video_dither;
    l.base = o.base >= 0 ? o.base : s.video_base;
    l.fxc = o.fxc >= 0 ? o.fxc : s.video_fxc;
    if (video_fx_uses_gradient(l.fx)) {
        l.grad = video_fx_gradient(s);
        if (o.gsat >= 0) l.grad.sat = o.gsat;
        if (o.gvivid >= 0) l.grad.vivid = o.gvivid;
    }
    return l;
}

VideoLook milkdrop_look_of(const Settings& s, bool fx_on, int track_fx) {
    VideoLook l;
    l.fx = !fx_on ? 0 : video_fx_canon(std::clamp(track_fx >= 0 ? track_fx : s.milkdrop_fx, 0, kVideoFxCount - 1));
    l.dither = s.milkdrop_dither;   // (its own: MilkDropDither=)
    l.base = s.video_base;
    l.fxc = s.video_fxc;
    l.brightness = std::clamp(s.milkdrop_bright, 0, 100);   // the grade: MilkDrop's own Brightness / Saturation / Contrast
    l.colors = std::clamp(s.milkdrop_sat, 0, 100);
    l.contrast = std::clamp(s.milkdrop_contrast, 0, 100);
    l.black = 14;   // MilkDrop's dark parts are never quite black (about 5-12 of 255), and an effect's glow lifts them more: a black point makes them black
    if (video_fx_uses_gradient(l.fx)) l.grad = video_fx_gradient(s);
    return l;
}

VideoLook chladni_look_of(const Settings& s) {
    VideoLook l;
    l.fx = !s.chladni.fx_on ? 0 : video_fx_canon(std::clamp(s.chladni.fx, 0, kVideoFxCount - 1));
    l.dither = s.chladni.dither;
    l.base = s.video_base;
    l.fxc = s.video_fxc;
    l.black = 0;
    if (video_fx_uses_gradient(l.fx)) l.grad = video_fx_gradient(s);
    return l;
}

int video_pic_width_of(int res, bool sixel, int source_w, int sixel_pct) {
    int w = video_res_width(res, sixel);
    if (res > 0 && source_w >= 0) w = std::min(w, std::max(640, source_w));   // (no point in decoding wider than the video itself)
    if (sixel && sixel_pct < 100) w = std::max(320, (w * sixel_pct / 100) & ~7);   // (the terminal is too slow for this width)
    return w;
}

VideoFullLayout video_full_layout(int video_layout, int milkdrop_layout, bool md_ok, bool wants_md) {
    VideoFullLayout l;
    l.md_ok = md_ok;
    int L = std::clamp(video_layout, 0, 4);
    if (L == 4 && !md_ok) L = 3;   // (the quartet needs MilkDrop: without it the video + both)
    l.video_l = L;
    if (wants_md && md_ok) {
        l.source_md = true;
        switch (std::clamp(milkdrop_layout, 0, 4)) {
            case 0: l.main_md = true; break;
            case 1:
                l.main_md = true;
                l.has_o = true;
                break;
            case 2:
                l.main_md = true;
                l.has_o = l.has_s = true;
                break;
            case 3:
                l.kind = 1;
                l.has_o = l.has_s = true;
                break;
            default: l.kind = 2; break;
        }
    } else if (L == 4) {
        l.kind = 1;
        l.has_o = l.has_s = true;
    } else {
        l.has_o = video_layout_has_osci(L);
        l.has_s = video_layout_has_spectro(L);
    }
    return l;
}

}  // namespace mousiki

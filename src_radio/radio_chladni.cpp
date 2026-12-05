// radio_chladni.cpp
// The Chladni figures (src/chladni.h) in the radio: the sixth view of the scope block (OsciSphere=chladni, the "." cycle), drawn as a
// picture (Kitty: true colour; Sixel: up to 240 colours per picture) or as coloured braille dots, with the video effects of the other
// visuals over it. The sound comes from the radio's scope ring (the same samples the oscilloscope draws).
#include "radio_ui_internal.h"
#include "chladni.h"
#include "scope_window.h"
#include "settings.h"
#include "video_fx.h"
#include "video_pipe.h"
#include "video_player.h"
#include <chrono>

namespace mousiki::radio::detail {

namespace {
ChladniEngine& eng() {
    static ChladniEngine e;
    return e;
}
struct ChPic {
    std::string key;
};
ChPic& ch_pic() {
    static ChPic p;
    return p;
}
std::chrono::steady_clock::time_point& last_t() {
    static std::chrono::steady_clock::time_point t;
    return t;
}

VideoLook ch_look(const RadioSettings& c) { return radio_chladni_look(c); }

// The newest audio into the engine; returns the seconds since the last call.
double feed(RadioEngine& engine, const RadioSettings& c) {
    static std::vector<float> mono(8192);
    const size_t n = engine.scope().recent_mono(mono.data(), mono.size());
    const auto now = std::chrono::steady_clock::now();
    const double dt =
        std::clamp(last_t() == std::chrono::steady_clock::time_point() ? 1.0 / 30.0 : std::chrono::duration<double>(now - last_t()).count(), 0.004, 0.25);
    last_t() = now;
    const int rate = std::max(8000, engine.status().info.sample_rate);
    eng().analyse(mono.data(), n, rate, c.chladni, dt);
    return dt;
}
} // namespace

VideoLook radio_chladni_look(const RadioSettings& c) {
    static const Settings dflt;
    VideoLook l;
    l.fx = c.chladni.fx_on ? video_fx_canon(std::clamp(c.chladni.fx, 0, kVideoFxCount - 1)) : 0;
    l.dither = std::clamp(c.chladni.dither, 0, kDitherPatterns - 1);
    l.base = dflt.video_base;
    l.fxc = dflt.video_fxc;
    l.black = 0;
    if (video_fx_uses_gradient(l.fx)) {
        int r0, g0, b0, r1, g1, b1;
        l.grad.sat = std::clamp(dflt.video_grad_sat, 0, 100);
        if (color_rgb(c.osci_left, r0, g0, b0) && color_rgb(c.osci_right, r1, g1, b1)) {
            const int v[3][3] = {{r0, g0, b0}, {(r0 + r1) / 2, (g0 + g1) / 2, (b0 + b1) / 2}, {r1, g1, b1}};
            for (int i = 0; i < 3; ++i)
                for (int k = 0; k < 3; ++k) l.grad.c[i][k] = static_cast<unsigned char>(std::clamp(v[i][k], 0, 255));
        }
    }
    return l;
}

ChladniEngine& radio_chladni_engine() { return eng(); }

namespace {
RadioEngine* g_engine = nullptr;
}
void radio_chladni_set_engine(RadioEngine* e) { g_engine = e; }
bool build_chladni_preview(const Style& s, const UiModel& m, int w, int h, std::vector<std::string>& rows) {
    if (!g_engine) return false;
    return build_chladni_block(s, m, *g_engine, w, rows, h);
}

// The picture: w x h RGB from the engine's brightness and colour index (palette 0 = the VIZ gradient from left to right).
void radio_chladni_picture(const Style& s, RadioEngine& engine, int w, int h, std::vector<uint8_t>& rgb, double* dt_out) {
    const double dt = feed(engine, s.c);
    if (dt_out) *dt_out = dt;
    w = std::max(8, w);
    h = std::max(8, h);
    static std::vector<uint8_t> level, hue;
    eng().render_image(w, h, s.c.chladni, dt, level, hue);
    std::array<std::array<uint8_t, 3>, 256> pal{};
    for (int i = 0; i < 256; ++i) {
        int r = 255, g = 255, b = 255;
        palette_rgb(s, s.c.chladni.palette, static_cast<float>(i) / 255.0f, r, g, b);
        pal[static_cast<size_t>(i)] = {static_cast<uint8_t>(std::clamp(r, 0, 255)), static_cast<uint8_t>(std::clamp(g, 0, 255)),
                                       static_cast<uint8_t>(std::clamp(b, 0, 255))};
    }
    const bool by_x = s.c.chladni.palette == 0;
    rgb.resize(static_cast<size_t>(w) * h * 3);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const size_t i = static_cast<size_t>(y) * w + x;
            const float v = level[i] * (1.0f / 255.0f);
            const auto& c = pal[by_x ? static_cast<size_t>(x * 255 / std::max(1, w - 1)) : hue[i]];
            const float hot = std::max(0.0f, v - 0.80f) * 1.6f;
            uint8_t* o = &rgb[i * 3];
            for (int k = 0; k < 3; ++k)
                o[k] = static_cast<uint8_t>(std::min(255.0f, c[static_cast<size_t>(k)] * v + (255.0f - c[static_cast<size_t>(k)] * v) * hot * 0.5f + 0.5f));
        }
    if (const VideoLook look = ch_look(s.c); look.active()) {
        VideoFrame vf;
        vf.w = w;
        vf.h = h;
        vf.rgb.swap(rgb);
        static const auto t0 = std::chrono::steady_clock::now();
        VideoPlayer::apply_look(vf, look, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(), false, nullptr);
        rgb.swap(vf.rgb);
    }
}

// The braille rows: the dots coloured like the oscilloscope's (palette 0 = the gradient from left to right).
std::vector<std::string> radio_chladni_braille(const Style& s, RadioEngine& engine, int cols, int rows) {
    const double dt = feed(engine, s.c);
    const int pal = s.c.chladni.palette;
    auto cells = eng().render(std::max(1, cols), std::max(1, rows), s.c.chladni, dt);
    std::vector<std::string> out;
    for (int i = 0; i < rows; ++i) {
        std::string line, last;
        for (int cell = 0; cell < cols; ++cell) {
            if (i >= static_cast<int>(cells.size())) {
                line += ' ';
                continue;
            }
            const auto& c = cells[static_cast<size_t>(i)][static_cast<size_t>(cell)];
            if (c.braille == 0) {
                line += ' ';
                continue;
            }
            const float t = cols > 1 ? static_cast<float>(cell) / static_cast<float>(cols - 1) : 0.0f;
            const float lvl = std::round(c.level / 255.0f * 7.0f) / 7.0f;
            const float k = 0.30f + 0.70f * lvl;
            std::string ansi;
            if (pal == 0) ansi = dim_ansi(s.osci_vivid_at(t), k);
            else {
                int r = 255, g = 255, b = 255;
                palette_rgb(s, pal, c.hue / 255.0f, r, g, b);
                ansi = rgb_seq(r, g, b, k);
            }
            if (ansi != last) {
                line += ansi;
                last = ansi;
            }
            const int cp = 0x2800 + c.braille;
            line += static_cast<char>(0xE0 | (cp >> 12));
            line += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            line += static_cast<char>(0x80 | (cp & 0x3F));
        }
        out.push_back(line + kReset);
    }
    return out;
}

bool build_chladni_block(const Style& s, const UiModel& m, RadioEngine& engine, int scope_w, std::vector<std::string>& rows, int prows) {
    if (scope_w < 8 || prows < 2) return false;
    if (chladni_window_running()) {   // the pictures are in the extra window: nothing is drawn here
        rows.assign(prows, spaces(scope_w));
        const std::string t = truncate_str("Chladni is in its own window", scope_w - 2);
        const int l = std::max(0, (scope_w - display_width(t)) / 2);
        rows[prows / 2] = spaces(l) + s.header + t + kReset + spaces(std::max(0, scope_w - l - display_width(t)));
        return true;
    }
    const ChladniSettings& cs = s.c.chladni;
    const bool pic = cs.style == 1 && m.gfx_proto != GfxProto::None;
    if (!pic) {
        rows = radio_chladni_braille(s, engine, scope_w, prows);
        return true;
    }
    const int cw0 = std::max(4, m.cell_w), ch0 = std::max(8, m.cell_h);
    const int scale = scope_w * cw0 > 1024 ? 2 : 1;   // (a big block is drawn at half the pixels: Kitty scales it up, Sixel repeats them)
    const int cws = std::max(2, cw0 / scale);
    const int chs = std::max(4, static_cast<int>(std::lround(static_cast<double>(cws) * ch0 / cw0)));
    const int pw = scope_w * cws, ph = prows * chs;
    const bool tc = m.gfx_proto == GfxProto::Kitty;
    GfxFrame& g = m.gfx;
    const std::string key =
        std::to_string(pw) + "x" + std::to_string(ph) + "|" + std::to_string(scope_w) + (tc ? "|t" : "|a") + (s.c.black_background ? "|b" : "|-");
    ChPic& st = ch_pic();
    const bool remake = key != st.key || !g.plain || g.w != pw || g.h != ph || g.level.size() != static_cast<size_t>(pw) * ph;
    g.plain = true;
    g.direct = true;
    g.truecolor = tc;
    g.scale = scale;
    g.out_cw = cw0;
    g.out_ch = ch0;
    g.cols = scope_w;
    g.rows = prows;
    g.w = pw;
    g.h = ph;
    g.id = 0;
    g.grid.clear();
    g.cut2_w = 0;
    g.cut_c = 0;
    g.cut_r = prows - 1;
    g.cut_w = 0;
    g.cut_h = 0;
    g.opaque = s.c.black_background;
    g.erase = !s.c.black_background;
    g.active = true;
    g.fresh = true;   // (the figure moves every frame)
    (void)remake;
    std::vector<uint8_t> px;
    radio_chladni_picture(s, engine, pw, ph, px, nullptr);
    g.level.assign(static_cast<size_t>(pw) * ph, 255);
    if (tc) g.rgb.swap(px);
    else {   // Sixel: up to 240 colours taken from the picture
        VideoFrame vf;
        vf.w = pw;
        vf.h = ph;
        vf.rgb.swap(px);
        VideoPicParams pp;
        pp.t = m.t_sec;
        pp.truecolor = false;
        pp.adaptive = true;
        pp.vcols = scope_w;
        pp.vrows = prows;
        VideoPic vpic;
        video_make_picture(vf, nullptr, pp, vpic);
        g.level.swap(vpic.level);
        g.hue.swap(vpic.hue);
        if (vpic.own_pal) g.pal = vpic.pal;
    }
    {   // the gaps like MilkDrop's: one empty column at the left, half a cell at the right
        const int lcut = std::min(pw, cws), rcut = std::max(1, cws / 2);
        for (int y = 0; y < ph; ++y) {
            uint8_t* rowp = g.level.data() + static_cast<size_t>(y) * pw;
            for (int x = 0; x < lcut; ++x) rowp[x] = 0;
            for (int x = std::max(0, pw - rcut); x < pw; ++x) rowp[x] = 0;
        }
    }
    st.key = key;
    rows.assign(prows, gfx_hole(scope_w));
    return true;
}


// ---- the options overlay (overlay 13, ">") ---------------------------------------------------------------------------------
std::vector<std::string> build_chladni_overlay(const Style& s, const UiModel& m) {
    const RadioSettings& c = s.c;
    const int W = kChladniOverlayW, inner = W - 4;
    auto row = [&](const std::string& plain, bool hi) {
        const std::string body = pad_right(truncate_str(plain, inner), inner);
        return box_line(s, (hi ? std::string("\x1b[7m") : std::string()) + body + kReset, s.border);
    };
    std::vector<std::string> lines;
    lines.push_back(box_top(s, W, "Chladni figures", s.border));
    for (const int r : chladni_visible_rows(c.chladni)) {
        const bool sel = r == m.overlay_row;
        std::string val;
        if (r == kChUseFx) val = c.chladni.fx_on ? "on" : "off";
        else if (r == kChFx) val = video_fx_name(video_fx_canon(c.chladni.fx));
        else if (r == kChDither) val = dither_name(std::clamp(c.chladni.dither, 0, kDitherPatterns - 1));
        else val = chladni_row_value(c.chladni, r);
        if (r == kChStyle && c.chladni.style == 1 && m.gfx_proto == GfxProto::None) val = "image (no Sixel/Kitty here)";
        lines.push_back(row(std::string(sel ? "> " : "  ") + pad_right(chladni_row_label(r), 22) + pad_left(val, inner - 24), sel));
    }
    lines.push_back(row("", false));
    lines.push_back(box_line(
        s, s.legend + pad_right(truncate_str("[\xe2\x86\x91\xe2\x86\x93] Select  [\xe2\x86\x90\xe2\x86\x92] Change  [R] Defaults", inner), inner) + kReset,
        s.border));
    lines.push_back(box_bottom(s, W, "[" + menus_key_label(c, "ChladniMenu") + " / ESC] Close", s.border_bottom));
    return lines;
}

// ---- the full screen (ALT+G in the player; "G" here) ------------------------------------------------------------------------
std::vector<std::string> build_chladni_full(const Style& s, const UiModel& m, const RadioStatus& st, RadioEngine& engine, int W, int rows_total) {
    const RadioSettings& c = s.c;
    if (m.chladni_only && m.overlay != 13) {   // [f] Picture only: the figures fill the whole window, nothing else
        const int rows_all = std::max(2, rows_total - (m.gfx_proto == GfxProto::Sixel ? 1 : 0));   // (Sixel: the last row stays free, or the screen scrolls)
        std::vector<std::string> pic;
        if (!chladni_window_running() && c.chladni.style == 1 && m.gfx_proto != GfxProto::None) {
            std::vector<std::string> r;
            if (build_chladni_block(s, m, engine, W, r, rows_all)) {
                if (m.gfx.active) {
                    m.gfx.col = 0;
                    m.gfx.row = 0;
                    m.gfx.crop = 0;
                }
                pic = r;
            }
        }
        if (pic.empty()) pic = radio_chladni_braille(s, engine, W, rows_all);
        pic.resize(static_cast<size_t>(rows_all), spaces(W));
        return pic;
    }
    const int cols = std::max(4, W - 2);
    const int rows = std::max(2, rows_total - 2);
    std::vector<std::string> body;
    bool image = false;
    if (chladni_window_running()) {
        body.assign(static_cast<size_t>(rows), spaces(cols));
        const std::string t = truncate_str("Chladni is in its own window", cols - 2);
        const int l = std::max(0, (cols - display_width(t)) / 2);
        body[static_cast<size_t>(rows / 2)] = spaces(l) + s.header + t + kReset + spaces(std::max(0, cols - l - display_width(t)));
    } else if (c.chladni.style == 1 && m.gfx_proto != GfxProto::None) {
        std::vector<std::string> r;
        if (build_chladni_block(s, m, engine, cols, r, rows)) {
            image = m.gfx.active;
            if (image) {
                m.gfx.col = 1;
                m.gfx.row = 1;
                m.gfx.crop = m.overlay == 13 ? std::min(cols, kChladniOverlayW + 1) : 0;
            }
            body = r;
        }
    }
    if (body.empty()) body = radio_chladni_braille(s, engine, cols, rows);
    std::string title = "CHLADNI";
    const std::string name = st.tuned_name.empty() ? st.info.station : st.tuned_name;
    if (!name.empty()) title += "  |  " + shown_text(name);
    if (!st.info.title.empty()) title += ": " + shown_text(st.info.artist.empty() ? st.info.title : st.info.artist + " - " + st.info.title);
    const std::string bar = s.border + c.box_vertical + kReset;
    std::vector<std::string> out;
    out.push_back(box_top(s, W, truncate_str(title, W - 6), s.border, false));
    for (int r = 0; r < rows; ++r) out.push_back(bar + (r < static_cast<int>(body.size()) ? body[static_cast<size_t>(r)] : spaces(cols)) + bar);
    {
        const std::string keys = "[" + menus_key_label(c, "ChladniMenu") + "] Options  [f] Picture only  [" + menus_key_label(c, "ChladniWindow") +
            "] Window  [" + menus_key_label(c, "ChladniFull") + " / ESC] Close";
        const std::string foot = scope_pick_head({"[←→] Image / Braille  " + keys, keys}, W - 6);
        out.push_back(box_bottom_centred(s, W, foot, s.border_bottom));
    }
    if (m.overlay == 13) {
        const auto panel = build_chladni_overlay(s, m);
        const int ph = static_cast<int>(panel.size());
        const int y = std::clamp(1, 0, std::max(0, static_cast<int>(out.size()) - ph));
        for (int i = 0; i < ph && y + i < static_cast<int>(out.size()); ++i)
            out[static_cast<size_t>(y + i)] = splice_line(out[static_cast<size_t>(y + i)], 1, panel[static_cast<size_t>(i)], kChladniOverlayW);
    }
    return out;
}

} // namespace mousiki::radio::detail

namespace mousiki::radio {

void chladni_overlay_adjust(RadioSettings& c, int row, int dir, std::string& note) {
    ChladniSettings& s = c.chladni;
    if (row == kChUseFx) s.fx_on = dir == 0 ? !s.fx_on : dir > 0;
    else if (row == kChFx) s.fx = video_fx_step(s.fx, dir == 0 ? 1 : dir);
    else if (row == kChDither) s.dither = (std::clamp(s.dither, 0, kDitherPatterns - 1) + (dir < 0 ? kDitherPatterns - 1 : 1)) % kDitherPatterns;
    else chladni_adjust(s, row, dir == 0 ? 1 : dir);
    note =
        std::string("chladni ") + chladni_row_label(row) + ": " + (row == kChFx ? std::string(video_fx_name(video_fx_canon(s.fx))) : chladni_row_value(s, row));
}

// One picture for the extra window (RGB, w x h), the effect over it.
void chladni_window_frame(const RadioSettings& c, RadioEngine& engine, int w, int h, std::vector<uint8_t>& rgb) {
    const detail::Style s(c);
    detail::radio_chladni_picture(s, engine, w, h, rgb, nullptr);
}

} // namespace mousiki::radio

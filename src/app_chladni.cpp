// Chladni figures: the options overlay (">"), the full-screen view (ALT+G) and the keys of both. The engine is chladni.h, the drawing of the
// picture is App::chladni_draw (app_video.cpp: the same pipeline as the video and MilkDrop with their effects), the window is in scope_window.cpp.
#include "app.h"
#include "string_util.h"
#include "overlay_common.h"
#include "utf8_util.h"
#include "scope_window.h"
#include "app_internal.h"
#include "scope_big.h"
#include "video_fx.h"
#include <sstream>

namespace mousiki {

void App::chladni_menu_adjust(int dir) {
    ChladniSettings& s = settings_.chladni;
    const int row = std::clamp(chladni_menu_row_, static_cast<int>(kChStyle), kChladniRowCount - 1);
    if (row == kChUseFx) s.fx_on = !s.fx_on;
    else if (row == kChFx) {
        const int pos = video_fx_pos(s.fx);
        s.fx = kVideoFxOrder[((pos + dir) % kVideoFxShown + kVideoFxShown) % kVideoFxShown];
    } else chladni_adjust(s, row, dir);
    chladni_pic_key_.clear();
}

std::vector<std::string> App::build_chladni_menu_panel() const {
    const int W = kChladniMenuPanelWidth;
    const int inner = W - 4;
    const std::string border = ansi_for(settings_.border_color, false);
    const std::string border_bottom = ansi_for(settings_.border_color_bottom, false);
    const std::string R = "\x1b[0m", HI = "\x1b[7m";
    const std::string bar = border + settings_.box_vertical + R;
    auto row = [&](const std::string& plain, bool hi) {
        const std::string body = pad_right(truncate_str(plain, inner), inner);
        return bar + " " + (hi ? HI + body + R : body) + " " + bar;
    };
    std::vector<std::string> lines;
    lines.push_back(box_top("Chladni figures", W, border));
    for (const int r : chladni_visible_rows(settings_.chladni)) {
        const bool sel = r == chladni_menu_row_;
        std::string val = chladni_row_value(settings_.chladni, r);
        if (r == kChStyle && settings_.chladni.style == 1 && gfxs_.proto == GfxProto::None) val = "image (no Sixel/Kitty here)";
        lines.push_back(row(std::string(sel ? "> " : "  ") + pad_right(chladni_row_label(r), 22) + pad_left(val, inner - 24), sel));
    }
    lines.push_back(row("", false));
    auto leg_in = [&](const std::string& plain) {
        const std::string tx = truncate_str(plain, inner);
        const int left = std::max(0, (inner - display_width(tx)) / 2);
        return bar + " " + border_bottom + std::string(static_cast<size_t>(left), ' ') + tx +
            std::string(static_cast<size_t>(std::max(0, inner - left - display_width(tx))), ' ') + "\x1b[0m" + " " + bar;
    };
    auto leg_bot = [&](const std::string& tx) { return centred_bottom(settings_, W, tx, border_bottom); };
    push_legend_block(lines, W, border_bottom,
                      {"[\xe2\x86\x91\xe2\x86\x93] Select  [\xe2\x86\x90\xe2\x86\x92] Change  [R] Defaults",
                       "[" + hotkey_text("HKeyChladniFull", "CTRL+G") + "] Full screen  [" + hotkey_text("HKeyChladniWindow", "CTRL+W") + "] Window",
                       "[" + hotkey_text("HKeyChladniMenu", ">") + " / ESC] Close"},
                      leg_in, leg_bot);
    return lines;
}

// The figures in braille dots: `cols` x `rows` cells as coloured strings (the colours of the Colors row; 0 = the VIZ gradient from left to right).
std::vector<std::string> App::chladni_braille_rows(int cols, int rows, double dt) const {
    std::vector<std::string> out;
    const int pal = settings_.chladni.palette;
    auto cells = chladni_.render(std::max(1, cols), std::max(1, rows), settings_.chladni, dt);
    for (int i = 0; i < rows; ++i) {
        std::string colored, last_ansi;
        for (int cell = 0; cell < cols; ++cell) {
            if (i >= static_cast<int>(cells.size())) {
                colored += ' ';
                continue;
            }
            const auto& c = cells[static_cast<size_t>(i)][static_cast<size_t>(cell)];
            if (c.braille == 0) {
                colored += ' ';
                continue;
            }
            const float t = cols > 1 ? static_cast<float>(cell) / static_cast<float>(cols - 1) : 0.0f;
            const float lvl = std::round(c.level / 255.0f * 7.0f) / 7.0f;
            const float k = 0.30f + 0.70f * lvl;
            std::string ansi;
            if (pal == 0)
                ansi = osci_dim_ansi(
                    vivid_gradient_ansi(settings_.visualizer_color, settings_.visualizer_color_end, t, settings_.vivid_of(settings_.scope_vivid)), k);
            else {
                int r = 255, g = 255, b = 255;
                osci_palette_rgb(settings_, pal, c.hue / 255.0f, r, g, b);
                ansi = osci_rgb_seq(r, g, b, k);
            }
            if (ansi != last_ansi) {
                colored += ansi;
                last_ansi = ansi;
            }
            const int cp = 0x2800 + c.braille;
            colored += static_cast<char>(0xE0 | (cp >> 12));
            colored += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            colored += static_cast<char>(0x80 | (cp & 0x3F));
        }
        out.push_back(colored + "\x1b[0m");
    }
    return out;
}

// The full-screen view: a frame with the track as its title and what the plate plays ("modes 3/8 + 5/9"), the figure filling the rest.
std::string App::build_chladni_full(int W, const char* clear_prefix) const {
    chladni_drawn_ = true;
    if (chladni_only_ && mode_ != Mode::ChladniMenu) {   // [f] Picture only: the figures fill the whole window, nothing else
        // (a Sixel picture that reaches the last row makes the terminal scroll by a line at every frame: it keeps the last row free then)
        const int rows_all = std::max(2, term_rows_ - (gfxs_.proto == GfxProto::Sixel ? 1 : 0));
        std::vector<std::string> pic;
        bool image1 = false;
        if (settings_.chladni.style == 1 && (chladni_win_on_ || gfxs_.proto != GfxProto::None)) {
            image1 = chladni_draw(pic, W, rows_all, 0, 0, false, 3, false, false);
            if (!image1) pic.clear();
        }
        if (!image1) {
            const double dt1 = chladni_feed();
            pic = chladni_braille_rows(W, rows_all, dt1);
        }
        std::ostringstream fo;
        fo << clear_prefix << "\x1b[?25l";
        for (int r = 0; r < rows_all; ++r) {
            fo << (r < static_cast<int>(pic.size()) ? pic[static_cast<size_t>(r)] : std::string(static_cast<size_t>(W), ' '))
               << (r + 1 < rows_all ? "\n" : "");   // (no line break after the last row: the terminal must not scroll)
        }
        return clamp_output_rows(fo.str(), term_rows_);
    }
    const int H = std::max(6, term_rows_ - 1);
    const int cols = std::max(4, W - 2);
    const int rows = std::max(2, H - 2);
    const std::string border = ansi_for(settings_.border_color, false);
    const std::string border_bottom = ansi_for(settings_.border_color_bottom, false);
    const std::string R = "\x1b[0m";
    const std::string bar = border + settings_.box_vertical + R;
    const ChladniSettings& cs = settings_.chladni;
    std::vector<std::string> body;
    bool image = false;
    if (cs.style == 1 && (chladni_win_on_ || gfxs_.proto != GfxProto::None)) {
        image = chladni_draw(body, cols, rows, 1, 1, false, 2, false, false);
        if (!image) body.clear();
    }
    if (!image) {
        const double dt = chladni_feed();
        body = chladni_braille_rows(cols, rows, dt);
    }
    std::string title = "CHLADNI";
    if (has_track_) {
        const TrackMetadata dm = display_metadata();
        title += "  |  " + (dm.artist.empty() || dm.artist == "-" ? dm.name : dm.artist + " - " + dm.name);
    }
    std::ostringstream f;
    f << clear_prefix << "\x1b[?25l";
    f << box_top(truncate_str(title, W - 6), W, border, false) << "\n";
    for (int r = 0; r < rows; ++r) {
        f << bar;
        if (image) f << (r < static_cast<int>(body.size()) ? gfx_hole(cols) : std::string(static_cast<size_t>(cols), ' '));
        else f << (r < static_cast<int>(body.size()) ? body[static_cast<size_t>(r)] : std::string(static_cast<size_t>(cols), ' '));
        f << bar << "\n";
    }
    const std::string keys = "[" + hotkey_text("HKeyChladniMenu", ">") + "] Options  [f] Picture only  [" + hotkey_text("HKeyChladniWindow", "CTRL+W") +
        "] Window  [" + hotkey_text("HKeyChladniFull", "CTRL+G") + " / ESC] Close";
    const std::string foot = scope_pick_head({"[←→] Image / Braille  " + keys, keys}, W - 6);
    f << centred_bottom(settings_, W, foot, border_bottom) << "\n";
    return clamp_output_rows(f.str(), term_rows_);
}

// The arrows inside the full screen: LEFT / RIGHT image <-> braille.
bool App::chladni_full_key(int key) {
    if (key == 27 && !last_key_was_arrow()) {   // (ESC first brings the border back, then it closes)
        if (chladni_only_) chladni_only_ = false;
        else chladni_full_ = false;
        chladni_pic_key_.clear();
        force_redraw_ = true;
        return true;
    }
    if (key == 'f' && !last_key_was_arrow()) {
        chladni_only_ = !chladni_only_;
        chladni_pic_key_.clear();
        force_redraw_ = true;
        return true;
    }
    if (!last_key_was_arrow() || (key != 'C' && key != 'D')) return false;
    ChladniSettings& s = settings_.chladni;
    chladni_adjust(s, kChStyle, key == 'C' ? 1 : -1);   // RIGHT: image, LEFT: braille (as in the options overlay and the spectrogram's full screen)
    status_line_ = s.style == 1 ? (gfxs_.proto == GfxProto::None ? "chladni style: image (this terminal has neither Kitty graphics nor Sixel: braille is drawn)"
                                                                 : "chladni style: image")
                                : "chladni style: braille";
    chladni_pic_key_.clear();
    save_settings(settings_);
    force_redraw_ = true;
    return true;
}

void App::handle_chladni_menu_key(int key) {
    const bool arrow = last_key_was_arrow();
    if (arrow && (key == 'A' || key == 'B')) {
        const std::vector<int> vis = chladni_visible_rows(settings_.chladni);
        int at = 0;
        for (size_t i = 0; i < vis.size(); ++i)
            if (vis[i] <= chladni_menu_row_) at = static_cast<int>(i);
        const int n = static_cast<int>(vis.size());
        at = key == 'A' ? (at + n - 1) % n : (at + 1) % n;
        chladni_menu_row_ = vis[static_cast<size_t>(at)];
        return;
    }
    if (arrow && key == 'D') {
        chladni_menu_adjust(-1);
        return;
    }
    if (arrow && key == 'C') {
        chladni_menu_adjust(+1);
        return;
    }
    if (!arrow && (key == 'r' || key == 'R')) {
        chladni_reset(settings_.chladni);
        chladni_pic_key_.clear();
        return;
    }
    std::string act = resolve_hotkey_action(key);
    if (act.empty() && key >= 'a' && key <= 'z') act = resolve_hotkey_action(key - 32);
    if (act.empty() && key >= 'A' && key <= 'Z') act = resolve_hotkey_action(key + 32);
    if (!arrow && act == "HKeyChladniFull") {
        chladni_full_ = !chladni_full_;
        chladni_only_ = false;
        if (chladni_full_) {
            spectro_.full = false;
            scope_big_ = false;
        }
        force_redraw_ = true;
        return;
    }
    if (!arrow && act == "HKeyChladniWindow") {
        chladni_window_toggle();
        return;
    }
    if (!arrow && act == "HKeyScopeWindow") {
        scope_window_toggle();
        return;
    }
    if (!arrow && act == "HKeySpectroWindow") {
        spectro_window_toggle();
        return;
    }
    if (!arrow && act == "HKeyMilkdropWindow") {
        milkdrop_window_toggle();
        return;
    }
    if (!arrow && (key == 27 || act == "HKeyChladniMenu")) {
        mode_ = Mode::Browse;
        save_settings(settings_);
    }
}

// ---- the extra window (HKeyChladniWindow) ----------------------------------------------------------------------------
void App::chladni_window_toggle() {
    if (chladni_window_running()) {
        chladni_window_close();
        chladni_win_on_ = false;
        chladni_wk_.reset();
        chladni_pic_key_.clear();
        force_redraw_ = true;
        status_line_ = "Chladni window closed";
        return;
    }
    std::string err;
    chladni_win_on_ = true;
    chladni_window_sync(false);   // the title is there before the first picture
    if (!chladni_window_open(&err)) {
        chladni_win_on_ = false;
        status_line_ = err;
        return;
    }
    force_redraw_ = true;
    status_line_ = "Chladni window opened: F / double-click fullscreen, T always on top, ESC or " + hotkey_text("HKeyChladniWindow", "CTRL+W") + " closes";
}

// Every frame while the window is open: the title, and the newest settings to the thread that makes the pictures (audio into its own engine, one picture
// at the window's size, the effect over it, off to the window).
void App::chladni_window_sync(bool check_alive) {
    if (!chladni_win_on_ && check_alive && chladni_window_running()) chladni_win_on_ = true;   // opened in the radio
    if (!chladni_win_on_) {
        chladni_wk_.reset();
        return;
    }
    if (check_alive && !chladni_window_running()) {   // closed from its side (its X, ESC, q) or failed
        chladni_win_on_ = false;
        chladni_wk_.reset();
        chladni_pic_key_.clear();
        force_redraw_ = true;
        const std::string e = chladni_window_take_error();
        status_line_ = e.empty() ? "Chladni window closed" : e;
        return;
    }
    chladni_drawn_ = true;   // (the screen keeps Chladni's frame rate while the window shows it)
    MilkWinConfig c;
    c.stretch = settings_.chladni.layout == 1 ? 1 : 0;
    std::string title;
    if (has_track_) {
        const TrackMetadata dm = display_metadata();
        title = dm.artist.empty() ? dm.name : dm.artist + " - " + dm.name;
    }
    std::snprintf(c.title, sizeof c.title, "%s", title.c_str());
    chladni_window_set_config(c);
    if (!check_alive) return;   // (first call, before the window exists: only the title)
    chladni_window_post();   // (the pictures are made by a thread of their own: the screen and the sound never wait for them)
}

} // namespace mousiki

// app_listen.cpp
// Part of class App (src/app.h): LISTEN (HKeyListen, CTRL+a) -- another sound drives the visualisations: everything the computer plays, one
// window's program (Windows) or a recording device. The player is paused meanwhile and lyrics and video rest; OFF returns to the track.
//
// The sound goes where the player's audio callback sends what it plays (spectrum, oscilloscope, spectrogram, the windows, MilkDrop). It is
// handed over by the main loop (listen_tick), once a frame, while the player is paused -- so there is always one writer only.
#include "app.h"
#include "app_state_listen.h"
#include "app_internal.h"
#include "console_log.h"
#include "milkdrop.h"
#include "overlay_common.h"
#include "scope_window.h"
#include "spectrogram.h"
#include "string_util.h"
#include "utf8_util.h"

#include <algorithm>

namespace mousiki {

namespace {
constexpr int kListenPanelWidth = 72, kListenRows = 12;
// The visuals LISTEN can show in the field (area_viz codes), in the order "." walks through them.
constexpr int kListenViz[] = {0, 1, 2, 6, 5};
} // namespace

bool App::listen_viz_possible(int viz) const {
    if (viz == 5) return settings_.use_milkdrop && milkdrop_usable();
    if (viz == 6) return settings_.use_chladni;
    return viz >= 0 && viz < 3 && settings_.viz_usable(viz);
}

void App::listen_viz_step(int dir) {
    const int n = static_cast<int>(sizeof kListenViz / sizeof kListenViz[0]);
    int at = 0;
    for (int i = 0; i < n; ++i)
        if (kListenViz[i] == listen_viz_) at = i;
    for (int k = 1; k <= n; ++k) {
        const int v = kListenViz[((at + dir * k) % n + n) % n];
        if (listen_viz_possible(v)) {
            listen_viz_ = v;
            break;
        }
    }
    force_redraw_ = true;
}

void App::listen_open() {
    listen_->error.clear();
    listen_->list = list_capture_sources(listen_->note);
    listen_->sel = 0; // (while listening the first row is OFF)
    mode_ = Mode::Listen;
    force_redraw_ = true;
}

void App::listen_start(const CaptureSource& src) {
    if (load_in_progress_.load()) {
        listen_->error = "a track is loading: try again in a moment";
        return;
    }
    std::string err;
    const bool was = listening_;
    std::string name = src.name, instead;
    bool ok = listen_->capture.start_source(src, 48000, err);
    if (!ok && src.kind == CaptureSource::Kind::Window) { // one program alone cannot be taken: everything the computer plays does it too
        CaptureSource all;
        all.kind = CaptureSource::Kind::Output;
        all.name = "Everything this computer plays";
        std::string err_all;
        ok = listen_->capture.start_source(all, 48000, err_all);
        if (ok) {
            instead = "that program alone could not be taken (" + err + "): ";
            name = all.name;
        }
    }
    if (!ok) {
        listen_->error = "could not listen: " + err;
        if (was) listen_stop(true);
        return;
    }
    listen_->rate = listen_->capture.rate();
    listen_->source = name;
    listen_->fed = std::chrono::steady_clock::now();
    if (!was) {
        listen_->resume = has_track_ && !player_.is_paused();
        if (listen_->resume) player_.pause();
        // the visual in the field: the one that was chosen for the lyrics view, else the first that can be shown
        listen_viz_ = settings_.lyric_viz;
        if (!listen_viz_possible(listen_viz_)) {
            listen_viz_ = -1;
            listen_viz_step(1);
            if (!listen_viz_possible(listen_viz_)) listen_viz_ = 3; // (no visual is switched on: the spectrum bars are still there)
        }
    }
    listening_ = true;
    video_full_ = false;
    mode_ = Mode::Browse;
    status_line_ = instead + "listening to: " + name + " -- " + hotkey_text("HKeyListen", "CTRL+a") + " to change or stop, . another visual";
    ConsoleLog::instance().log_basic("listen: " + instead + name);
    force_redraw_ = true;
}

void App::listen_stop(bool resume) {
    if (!listening_) return;
    listen_->capture.stop();
    listening_ = false;
    if (resume && listen_->resume && has_track_ && player_.is_paused()) player_.resume();
    listen_->resume = false;
    force_redraw_ = true;
}

void App::listen_tick() {
    if (!listening_) return;
    if (has_track_ && !player_.is_paused()) { // the user started the music again
        listen_stop(false);
        status_line_ = "listening stopped: your music plays";
        return;
    }
    const auto now = std::chrono::steady_clock::now();
    auto& lr = listen_->lr;
    lr.clear();
    listen_->capture.read(lr);
    if (lr.empty()) {
        // Windows sends nothing at all while nothing sounds: silence is put in, so that the pictures settle instead of standing still
        const double idle = std::chrono::duration<double>(now - listen_->fed).count();
        if (idle < 0.15) return;
        lr.assign(2 * static_cast<size_t>(std::min(idle, 0.25) * listen_->rate), 0.0f);
    }
    listen_->fed = now;
    const size_t n = lr.size() / 2;
    auto& mono = listen_->mono;
    mono.resize(n);
    for (size_t i = 0; i < n; ++i) mono[i] = 0.5f * (lr[2 * i] + lr[2 * i + 1]);
    fft_.push_samples(mono.data(), n, listen_->rate);
    scope_.push_frames(lr.data(), n);
    if (spectro_feed_active()) spectro_feed_push(lr.data(), n, listen_->rate);
    if (spectro_window_feed_active()) spectro_window_feed_push(lr.data(), n, listen_->rate);
    scope_feed_push(lr.data(), n, listen_->rate);
    milkdrop_feed(lr.data(), n, listen_->rate);
}

void App::listen_key(int key) {
    const bool arrow = last_key_was_arrow();
    const int off = listening_ ? 1 : 0;
    const int rows = off + static_cast<int>(listen_->list.size());
    if (arrow && (key == 'A' || key == 'B')) {
        if (rows) listen_->sel = (listen_->sel + (key == 'A' ? rows - 1 : 1)) % rows;
        return;
    }
    if (!arrow && (key == 'r' || key == 'R')) {
        listen_open();
        return;
    }
    if (!arrow && (key == '\r' || key == '\n')) {
        if (off && listen_->sel == 0) {
            listen_stop(true);
            mode_ = Mode::Browse;
            status_line_ = "listening: off";
        } else if (listen_->sel - off >= 0 && listen_->sel - off < static_cast<int>(listen_->list.size())) {
            const CaptureSource src = listen_->list[static_cast<size_t>(listen_->sel - off)];
            listen_start(src);
        }
        return;
    }
    if (!arrow && (key == 27 || key_is("HKeyListen", key))) {
        mode_ = Mode::Browse;
        force_redraw_ = true;
    }
}

std::vector<std::string> App::build_listen_panel() const {
    const int W = kListenPanelWidth, inner = W - 4;
    const std::string border = ansi_for(settings_.border_color, false), border_bottom = ansi_for(settings_.border_color_bottom, false);
    const std::string R = "\x1b[0m", HI = "\x1b[7m";
    const std::string bar = border + settings_.box_vertical + R;
    auto row = [&](const std::string& plain, bool hi) {
        const std::string body = pad_right(truncate_str(plain, inner), inner);
        return bar + " " + (hi ? HI + body + R : body) + " " + bar;
    };
    std::vector<std::string> entries;
    if (listening_) entries.push_back("OFF -- back to your music");
    for (const CaptureSource& s : listen_->list)
        entries.push_back((s.kind == CaptureSource::Kind::Window      ? "Window  "
                               : s.kind == CaptureSource::Kind::Input ? "Input   "
                                                                      : "All     ") +
                          s.name + (listening_ && s.name == listen_->source ? "  (in use)" : ""));
    const int n = static_cast<int>(entries.size());
    const int visible = std::max(3, std::min(kListenRows, term_rows_ - 12));
    const int first = std::clamp(listen_->sel - visible / 2, 0, std::max(0, n - visible));
    std::vector<std::string> lines;
    lines.push_back(box_top("Listen", W, border));
    lines.push_back(row("", false));
    for (int i = first; i < n && i < first + visible; ++i)
        lines.push_back(row((i == listen_->sel ? "> " : "  ") + apply_font_map(entries[static_cast<size_t>(i)], settings_.font_map), i == listen_->sel));
    if (n == 0) lines.push_back(row("  nothing to listen to was found", false));
    lines.push_back(row("", false));
    for (const std::string* text : {&listen_->error, &listen_->note})
        if (!text->empty())
            for (const std::string& l : wrap_lines(*text, inner, 3)) lines.push_back(row(l, false));
    for (const std::string& l : wrap_lines("The visuals follow this sound and your track waits. Lyrics and video are off meanwhile.", inner, 2))
        lines.push_back(row(l, false));
    lines.push_back(row("", false));
    lines.push_back(centred_bottom(settings_, W, "[↑↓] [ENTER] use  [r] look again  [ESC] close", border_bottom));
    return lines;
}

} // namespace mousiki

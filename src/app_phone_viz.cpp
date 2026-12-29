// The remote app's visuals: a tap on the right / left third of the disk's field steps the small field's view forward / back (as
// "." and "," do on the computer), and the phone shows that view in the disk's place; past the last view (or before the first) the
// disk is back. Sphere, oscilloscope, spectrogram, Chladni figures and lyrics are text, drawn at the phone's own size by
// renderers of its own (the computer's are not stepped twice). Video and MilkDrop go as small pictures: the computer's newest
// frame, scaled down, many times a second.
#include "app.h"
#include "app_internal.h"
#include "app_state_phone.h"

#include "milkdrop.h"
#include "remote_server.h"
#include "settings.h"
#include "terminal_ui.h"
#include "translit.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>

#include "miniz.h"

namespace mousiki {

namespace {
// The picture sent to the phone is at most this big: a few kilobytes to some tens of kilobytes each.
constexpr int kPicMaxW = 160, kPicMaxH = 120;
constexpr auto kPicEvery = std::chrono::milliseconds(30); // at most about 20 pictures a second (the page asks that often)

std::string centred(const std::string& text, int width, const std::string& colour) {
    const std::string t = truncate_str(text, std::max(1, width));
    return std::string(static_cast<size_t>(std::max(0, (width - display_width(t)) / 2)), ' ') + colour + t + "\x1b[0m";
}
} // namespace

// A tap: the next / previous view in the Viz Order, with the disk between the last and the first.
void App::phone_viz_step(int dir) {
    if (audiobook_ || !settings_.element_vizfield) return;
    const int cur = small_view_current();
    const std::vector<int> ord = small_view_order();
    const int n = static_cast<int>(ord.size());
    int pos = 0;
    for (int i = 0; i < n; ++i)
        if (ord[static_cast<size_t>(i)] == cur) pos = i;
    for (int k = phone_->viz ? pos + dir : (dir > 0 ? 0 : n - 1); k >= 0 && k < n; k += dir) {
        const int v = ord[static_cast<size_t>(k)];
        if (!small_view_usable(v, cur)) continue;
        phone_->viz = true;
        if (v != cur) small_view_set(v);
        force_redraw_ = true;
        return;
    }
    phone_->viz = false; // past the end: the disk (the computer's field keeps its view)
}

// What the computer's small field shows: lyrics that are not there and a video that is not there give way to the visual chosen for
// that case (-1: nothing).
int App::phone_viz_shown() const {
    int v = small_view_current();
    if (v == 4 && (!has_track_ || video_shown_for(current_.path).empty())) {
        v = settings_.novideo_viz == 4 ? 3 : settings_.novideo_viz == 3 ? -1 : settings_.novideo_viz;
    }
    if (v == 3) {
        std::lock_guard<std::mutex> lock(lyrics_.mutex);
        if (lyrics_.ready && lyrics_.path == current_.path && lyrics_.result.lines.empty()) v = settings_.nolyrics_viz == 3 ? -1 : settings_.nolyrics_viz;
    }
    if (v == 4 && (!has_track_ || video_shown_for(current_.path).empty())) v = -1;
    return v;
}

void App::phone_viz_rows(std::vector<std::string>& rows, int W, int H, int first_row) const {
    rows.assign(static_cast<size_t>(std::max(0, H)), std::string());
    if (W < 8 || H < 3) return;
    PhoneState& p = *phone_;
    const auto now = std::chrono::steady_clock::now();
    const double dt =
        p.viz_last == std::chrono::steady_clock::time_point{} ? 0.08 : std::clamp(std::chrono::duration<double>(now - p.viz_last).count(), 0.004, 0.25);
    p.viz_last = now;
    const std::string dim = ansi_for(settings_.legend_color, false);
    auto note = [&](const std::string& text) { rows[static_cast<size_t>(H / 2)] = centred(text, W, dim); };
    auto take = [&](const std::vector<std::string>& from) {
        for (int i = 0; i < H && i < static_cast<int>(from.size()); ++i) rows[static_cast<size_t>(i)] = from[static_cast<size_t>(i)];
    };
    const bool paused = has_track_ && player_.is_paused();
    const int v = phone_viz_shown();

    if (v == 0) {
        const bool still = settings_.pause_sphere && paused;
        const std::string colour = gradient_ansi(settings_.visualizer_color, settings_.visualizer_color_end, 0.5f);
        std::vector<std::string> s = p.sphere.render(W, H, last_bars_, still ? 0.0 : dt);
        for (std::string& r : s) r = colour + r + "\x1b[0m";
        take(s);
    } else if (v == 1) {
        p.scope.copy_ring_from(scope_);
        const OscilloscopeVisualizer::Params prm = osci_scope_params(settings_, dt, 0);
        take(beam_rows(settings_, p.scope.render(W, H, prm), W, settings_.osci().palette));
    } else if (v == 2) {
        spectro_gradient_from(settings_);
        spectro_.used = true;
        spectro().update(settings_.spectro);
        take(spectro().braille(settings_.spectro, W, H));
    } else if (v == 6) {
        p.mono.resize(8192);
        const size_t n = scope_.recent_mono(p.mono.data(), p.mono.size());
        ChladniSettings cs = settings_.chladni;
        cs.grains = std::min(cs.grains, 10000); // (the phone's field has a few thousand dots: more grains only cost CPU)
        p.chladni.analyse(p.mono.data(), n, std::max(8000, player_.sample_rate()), cs, dt);
        take(beam_rows(settings_, p.chladni.render(W, H, cs, dt), W, cs.palette));
    } else if (v == 3) {
        std::vector<LyricLine> lines;
        double delay = 0.0;
        bool ready = false, held = false;
        {
            std::lock_guard<std::mutex> lock(lyrics_.mutex);
            if (has_track_ && lyrics_.ready && lyrics_.path == current_.path) {
                ready = true;
                lines = lyrics_.result.lines;
                delay = lyrics_.result.delay;
                held = latinize_lyrics(lines);
            }
        }
        if (lines.empty()) {
            note(!has_track_ ? "no track" : ready ? "no lyrics" : "fetching lyrics ...");
            return;
        }
        TranslitHold hold(held);
        const double t = player_.poll_elapsed() - delay;
        int active = 0;
        for (size_t i = 0; i < lines.size(); ++i) {
            if (lines[i].start_time > t) break;
            active = static_cast<int>(i);
        }
        std::vector<std::string> flat;
        int mid = 0;
        for (int i = std::max(0, active - H); i <= std::min(static_cast<int>(lines.size()) - 1, active + H); ++i) {
            const std::vector<std::string> w = render_lyric_line_wrapped(lines[static_cast<size_t>(i)], t, W, i == active, settings_);
            if (i == active) mid = static_cast<int>(flat.size()) + static_cast<int>(w.size()) / 2;
            flat.insert(flat.end(), w.begin(), w.end());
        }
        for (int r = 0; r < H; ++r) {
            const int i = mid - H / 2 + r;
            if (i >= 0 && i < static_cast<int>(flat.size())) rows[static_cast<size_t>(r)] = flat[static_cast<size_t>(i)];
        }
    } else if (v == 4 || v == 5) {
        if (now - p.pic_at >= kPicEvery || p.viz_pic_key.empty() || !remote::net::picture_has(p.viz_pic_key)) {
            p.pic_at = now;
            VideoFrame f;
            bool got = false;
            if (v == 5) {
                got = Milkdrop::instance().phone_frame(kPicMaxW, kPicMaxW * 9 / 16, f);
            } else {
                video_ensure_source();
                if (video_.has_video()) {
                    // the screen (or the video window) takes the frames: the phone gets a copy. Neither does (another screen is
                    // open): the phone asks the decoder itself, at its own small size.
                    const VideoFrame* cur = nullptr;
                    if (now - video_screen_ask_ < std::chrono::milliseconds(500)) cur = video_.current_frame();
                    else {
                        int w = 0, h = 0;
                        video_.fit(kPicMaxW, kPicMaxH, 1.0, w, h);
                        double t = std::max(0.0, player_.smooth_elapsed());
                        const double dur = video_.duration();
                        if (dur > 1.0 && t >= dur) t = std::fmod(t, dur);
                        cur = video_.frame_for(t, std::max(2, w), std::max(2, h), !paused);
                    }
                    if (cur) {
                        f = *cur;
                        got = true;
                    }
                }
            }
            if (got && f.w >= 2 && f.h >= 2 && f.rgb.size() == static_cast<size_t>(f.w) * f.h * 3) {
                const double k = std::min({1.0, static_cast<double>(kPicMaxW) / f.w, static_cast<double>(kPicMaxH) / f.h});
                if (k < 1.0) f = VideoPlayer::resample(f, std::max(2, static_cast<int>(f.w * k)), std::max(2, static_cast<int>(f.h * k)));
                const VideoLook look = v == 5 ? milkdrop_look() : video_look_for(current_.path);
                if (look.active()) {
                    static const auto t0 = std::chrono::steady_clock::now();
                    VideoPlayer::apply_look(f, look, std::chrono::duration<double>(now - t0).count(), false, nullptr);
                }
                uint64_t h = 1469598103934665603ULL; // (FNV-1a: an unchanged picture keeps its key and is not sent again)
                for (uint8_t& c : f.rgb) {
                    c &= 0xF8; // (5 bits per channel: hardly visible, and the PNG gets much smaller)
                    h = (h ^ c) * 1099511628211ULL;
                }
                char key[32];
                std::snprintf(key, sizeof key, "viz|%016llx", static_cast<unsigned long long>(h));
                if (!remote::net::picture_has(key)) {
                    size_t n = 0;
                    if (void* png = tdefl_write_image_to_png_file_in_memory(f.rgb.data(), f.w, f.h, 3, &n)) {
                        remote::net::picture_store(key, std::string(static_cast<const char*>(png), n));
                        mz_free(png);
                        p.viz_pic_key = key;
                    }
                } else p.viz_pic_key = key;
            } else if (!got) {
                p.viz_pic_key.clear();
            }
        }
        if (p.viz_pic_key.empty()) note(v == 5 ? "milkdrop: starting ..." : "video: starting ...");
        else p.pic = {true, 2, first_row, W, H, p.viz_pic_key};
    } else {
        note("nothing to show");
    }
}

} // namespace mousiki

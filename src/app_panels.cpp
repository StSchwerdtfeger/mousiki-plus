// app_panels.cpp
// Part of class App (src/app.h): The panels of the main screen: metadata, progress bar, search bar, list and queue.
// Split out of app.cpp; the includes are the same as there.
#include "terminal_font.h"
#include "app.h"
#include "app_state_listen.h"
#include "info_row.h"
#include "vivid.h"
#include "sleep_timer.h"
#include "playlist_state.h"
#include "meta_state.h"
#include "book_state.h"
#include "hifi_bars.h"
#include "text_edit.h"
#include "overlay_common.h"
#include "remote_server.h"
#include "remote_control.h"
#include "about_text.h"
#include "border_gradient.h"
#include "pane_style.h"
#include "mode_switch.h"
#include "book_art.h"
#include "keyboard_layout.h"
#include "path_utf8.h"
#include "utf8_util.h"
#include "console_log.h"
#include "karaoke_font.h"
#include "glyph_raster.h"
#include "chiptune.h"
#include "scope_big.h"
#include "scope_window.h"
#include "wizard.h"
#include "creator.h"
#include "mic_capture.h"
#include "process_util.h"
#include "app_internal.h"
#include "app_state_cliov.h"
#include "update_check.h"
#include "open_url.h"
#include "app_settings_tables.h"
#include <cstring>
#include <algorithm>
#include <cctype>
#include <chrono>
#include <string_view>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <map>
#include <random>
#include <sstream>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <sys/types.h>
#include <sys/stat.h>   // file_added_time(): stat() / _wstat64()
#if defined(_WIN32)
#include "win_compat.h"
#else
#include <unistd.h>
#include <sys/utsname.h>
#endif
#if defined(__APPLE__)
#include <mach-o/dyld.h>
#endif

namespace mousiki {


// ---------------------------------------------------------------------
// Idle-state cassette picture
// ---------------------------------------------------------------------
// Braille cassette shown in the metadata panel's lyrics/sphere column
// whenever no track is loaded (never started, playback stopped in "stop"
// mode, or the file that was playing got deleted). Byte-for-byte copy of
// tape_ascii.txt: 15 rows of 30 braille cells -- deliberately the same
// geometry as the rotating disk (disk_art.cpp), so it fills that column at
// exactly the panel's size and can be tinted with the same top-to-bottom
// disk gradient. See the !has_track_ branch of build_metadata_panel().
//
// The characters are written as \uXXXX escapes so this file stays pure
// ASCII: no editor, copy or checkout can re-encode them, while /utf-8
// still compiles them into exactly the same UTF-8 bytes.
static constexpr const char* kTapeArt[] = {
    "\u2800\u2800\u2800\u2800\u2800\u2800\u2800\u2800\u2800\u2800\u2800\u2800\u2800\u2800\u2800\u2800\u2800\u2800\u2800\u2800\u2880\u28e4\u28e4\u2800\u2800"
    "\u2800\u2800\u2800\u2800\u2800",
    "\u2800\u2800\u2800\u2800\u2800\u2800\u2800\u2800\u2800\u2800\u2880\u28c0\u28e4\u28c4\u28c0\u2800\u2800\u2880\u2840\u2814\u2809\u2800\u28b8\u2803\u2800"
    "\u2800\u2800\u2800\u2800\u2800",
    "\u2800\u2800\u2820\u2802\u2809\u2809\u2809\u2813\u28b2\u28fe\u284b\u2801\u2800\u2800\u2800\u2809\u2809\u2800\u2800\u28c0\u2814\u2802\u2801\u2800\u2800"
    "\u2800\u2800\u2800\u2800\u2800",
    "\u2800\u2800\u2847\u2800\u2800\u2800\u2800\u2800\u28b8\u2800\u2809\u28a6\u2800\u2800\u2800\u2800\u2800\u2800\u28b0\u2801\u2800\u2800\u2800\u2880\u28c0"
    "\u2800\u2800\u2800\u2800\u2800",
    "\u2800\u2800\u2810\u28c4\u2800\u2800\u2800\u2800\u2808\u2823\u2804\u280a\u2800\u28c0\u28c0\u28e0\u28e4\u28f4\u28fe\u28f6\u28ff\u28ff\u28ff\u28ff\u28fd"
    "\u2847\u2800\u2800\u2800\u2800",
    "\u2800\u2800\u2800\u2808\u28f3\u28c4\u28e0\u28e4\u28f4\u28f6\u28f6\u28ff\u28ff\u28ff\u28ff\u28ff\u28ff\u28ff\u28ff\u28ff\u28ff\u28ff\u28ff\u28ff\u28ff"
    "\u28ff\u2800\u2800\u2800\u2800",
    "\u2864\u28f6\u28f6\u28fe\u28ff\u28ff\u28ff\u28ff\u28ff\u28ff\u28ff\u28ff\u28ff\u283f\u28ff\u28ff\u28ff\u28ff\u28ff\u287f\u283f\u281f\u281b\u281b\u2809"
    "\u28b9\u2846\u2800\u2800\u2800",
    "\u28b3\u28fe\u28ff\u28ff\u28ff\u28ff\u28ff\u28ff\u28ff\u28ff\u287f\u283f\u281f\u281b\u281b\u2809\u2809\u2800\u2800\u2800\u2800\u2800\u2800\u2800\u2800"
    "\u2818\u28f7\u2800\u2800\u2800",
    "\u2818\u28ff\u283f\u281f\u281b\u281b\u2809\u2809\u2800\u2800\u2800\u2880\u28c0\u28c0\u2824\u2824\u28b6\u28f6\u28de\u285b\u281a\u2897\u2840\u2800\u2800"
    "\u2800\u28bb\u2844\u2800\u2800",
    "\u2800\u28bf\u2844\u2800\u2800\u2800\u2800\u2894\u2836\u28be\u28ff\u28ff\u28ff\u28f7\u2800\u2800\u28b8\u28ff\u28ef\u2866\u2820\u286d\u2803\u2800\u2800"
    "\u2800\u2838\u28e7\u2800\u2800",
    "\u2800\u2838\u28c7\u2800\u2800\u2800\u2818\u28eb\u2840\u28c0\u28bf\u28ff\u28ff\u287f\u2824\u2814\u2812\u281b\u2809\u2809\u2800\u2800\u2800\u2800\u2800"
    "\u2800\u2800\u28bf\u2840\u2800",
    "\u2800\u2800\u28ff\u2840\u2800\u2800\u2800\u2808\u2800\u2808\u2809\u2800\u2800\u28c4\u28c0\u28e0\u2802\u2800\u2800\u2800\u2800\u2800\u2800\u2800\u28c0"
    "\u28c0\u28e0\u285c\u2843\u2800",
    "\u2800\u2800\u28b8\u2847\u2800\u2800\u2800\u28b0\u2866\u2804\u2800\u2800\u2800\u2803\u2808\u28c1\u28c0\u28e4\u28e4\u28f4\u28f6\u283e\u283f\u281f\u281b"
    "\u280b\u2809\u2809\u2800\u2800",
    "\u2800\u2800\u2800\u28ff\u2800\u2800\u28c0\u28c0\u28e4\u28e4\u28f4\u28f6\u2836\u283f\u281f\u281b\u280b\u2809\u2809\u2800\u2800\u2800\u2800\u2800\u2800"
    "\u2800\u2800\u2800\u2800\u2800",
    "\u2800\u2800\u2800\u2829\u283f\u281f\u281b\u280b\u2809\u2809\u2800\u2800\u2800\u2800\u2800\u2800\u2800\u2800\u2800\u2800\u2800\u2800\u2800\u2800\u2800"
    "\u2800\u2800\u2800\u2800\u2800",
};

static constexpr int kTapeArtRows = 15;   // == rows in tape_ascii.txt
static constexpr int kTapeArtWidth = 30;  // == cells per row == disk width

// The cassette as plain text (15 lines), printed once when Mousiki has really ended -- everything closed, the terminal given back (see App::run's
// end). `color`: a soft tint, top to bottom; plain when the output is not a terminal.
std::string goodbye_cassette(bool color) {
    std::string out;
    for (int r = 0; r < kTapeArtRows; ++r) {
        if (color) {
            const int t = r * 5 / kTapeArtRows;   // 0..4, top to bottom
            static const int tint[5] = {213, 177, 141, 105, 69};
            out += "\x1b[38;5;" + std::to_string(tint[t]) + "m";
        }
        std::string line = kTapeArt[r];
        while (!line.empty() && line.compare(line.size() - 3, 3, "\xe2\xa0\x80") == 0) line.erase(line.size() - 3);   // no empty braille at the end
        out += "  " + line;
        if (color) out += "\x1b[0m";
        out += "\n";
    }
    return out;
}

// The cassette's loose tape moves now and then: every few seconds a very soft breath makes the hanging loops of tape sway (the further
// from the cassette, the more), and then they hang still again; from time to time the whole cassette wiggles a little. The picture is turned into dots, the dots above the cassette body are
// shifted a little and the result is cut into braille cells again. Returns the 15 rows of 30 cells.
static std::vector<std::string> tape_frame(double t) {
    constexpr int W = kTapeArtWidth * 2, H = kTapeArtRows * 4;
    static unsigned char src[H][W];
    static bool ready = false;
    static const int dxs[8] = {0, 0, 0, 1, 1, 1, 0, 1}, dys[8] = {0, 1, 2, 0, 1, 2, 3, 3};
    if (!ready) {
        ready = true;
        for (int r = 0; r < kTapeArtRows; ++r) {
            const std::string line = kTapeArt[r];
            size_t i = 0;
            int c = 0;
            while (i + 2 < line.size() && c < kTapeArtWidth) {
                const int v = ((line[i + 1] & 0x3F) << 6 | (line[i + 2] & 0x3F)) & 0xFF;
                i += 3;
                for (int k = 0; k < 8; ++k)
                    if (v & (1 << k)) src[r * 4 + dys[k]][c * 2 + dxs[k]] = 1;
                ++c;
            }
        }
    }
    // a breath of the loose tape: 0 in between, a smooth, soft bump (about 2.4 s) every 3.6 s
    const double u = std::fmod(t / 3.6, 1.0);
    const double g = u < 2.0 / 3.0 ? std::pow(std::sin(3.14159265358979 * u * 1.5), 2.0) : 0.0;
    // now and then the cassette itself sways a little: a slow, soft movement of about 4 s every 10 s, a dot to the side, half a dot up and down, a hair of a turn
    const double v = std::fmod(t / 10.0 + 0.45, 1.0);
    const double sh = v < 0.4 ? std::pow(std::sin(3.14159265358979 * v / 0.4), 2.0) : 0.0;
    const double shx = 0.9 * sh * std::sin(t * 1.5), shy = 0.45 * sh * std::sin(t * 1.1 + 1.0), rot = 0.012 * sh * std::sin(t * 1.3);
    const double crot = std::cos(rot), srot = std::sin(rot), cx = W / 2.0, cy = H / 2.0;
    std::vector<unsigned char> img(static_cast<size_t>(W) * H, 0);
    auto at = [&](int x, int y) { return (x < 0 || y < 0 || x >= W || y >= H) ? 0.0 : static_cast<double>(src[y][x]); };
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            const double w = y >= 18 ? 0.0 : std::pow((18.0 - y) / 16.0, 1.6); // 0 at the cassette, 1 at the end of the loop
            double sx = x, sy = y;
            if (sh >
                0.0) { // the cassette: turned a hair around its middle and shaken; the loose tape hangs from it and follows only a little (the further out, the less)
                const double k = 1.0 - 0.85 * w;
                const double dx = x - cx, dy = y - cy;
                sx = cx + (dx * crot + dy * srot - dx) * k + dx - shx * k;
                sy = cy + (-dx * srot + dy * crot - dy) * k + dy - shy * k;
            }
            if (w > 0.0 && g > 0.0) { // the tape's own breath: small and slow
                sx -= 0.9 * w * g * std::sin(t * 1.3 + y * 0.22);
                sy -= 0.35 * w * g * std::sin(t * 1.0 + x * 0.17);
            }
            const int x0 = static_cast<int>(std::floor(sx)), y0 = static_cast<int>(std::floor(sy));
            const double fx = sx - x0, fy = sy - y0;
            const double v = at(x0, y0) * (1 - fx) * (1 - fy) + at(x0 + 1, y0) * fx * (1 - fy) + at(x0, y0 + 1) * (1 - fx) * fy + at(x0 + 1, y0 + 1) * fx * fy;
            if (v >= 0.45) img[static_cast<size_t>(y) * W + x] = 1;
        }
    std::vector<std::string> out;
    for (int r = 0; r < kTapeArtRows; ++r) {
        std::string line;
        for (int c = 0; c < kTapeArtWidth; ++c) {
            int v = 0;
            for (int k = 0; k < 8; ++k)
                if (img[static_cast<size_t>(r * 4 + dys[k]) * W + c * 2 + dxs[k]]) v |= 1 << k;
            const unsigned cp = 0x2800u + static_cast<unsigned>(v);
            line += static_cast<char>(0xE0 | (cp >> 12));
            line += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            line += static_cast<char>(0x80 | (cp & 0x3F));
        }
        out.push_back(line);
    }
    return out;
}

// ---------------------------------------------------------------------
// Panel builders
// ---------------------------------------------------------------------

// ---- oscilloscope colours / parameters (shared by the braille and the image style) ----
namespace {
void osci_temperature_rgb(float t, int& r, int& g, int& b) {
    static const float kStops[5][4] = {{0.00f, 190, 30, 12}, {0.25f, 255, 120, 20}, {0.50f, 255, 224, 150}, {0.75f, 205, 225, 255}, {1.00f, 90, 140, 255}};
    t = std::clamp(t, 0.0f, 1.0f);
    for (int i = 0; i < 4; ++i) {
        if (t <= kStops[i + 1][0]) {
            const float k = (t - kStops[i][0]) / (kStops[i + 1][0] - kStops[i][0]);
            r = static_cast<int>(kStops[i][1] + (kStops[i + 1][1] - kStops[i][1]) * k);
            g = static_cast<int>(kStops[i][2] + (kStops[i + 1][2] - kStops[i][2]) * k);
            b = static_cast<int>(kStops[i][3] + (kStops[i + 1][3] - kStops[i][3]) * k);
            return;
        }
    }
    r = 90;
    g = 140;
    b = 255;
}
} // namespace
// Colour of palette `id` (kOsciPaletteNames) at t = 0..1. 0 and 1 use the VIZ gradient of the COLORS tab.
void osci_palette_rgb(const Settings& s, int id, float t, int& r, int& g, int& b) {
    static const float kStops[5][5][3] = {{{20, 205, 120}, {30, 225, 205}, {60, 160, 255}, {150, 95, 255}, {235, 80, 205}},
                                          {{95, 35, 150}, {170, 45, 140}, {235, 70, 105}, {255, 150, 55}, {255, 232, 150}},
                                          {{45, 95, 235}, {60, 170, 255}, {120, 230, 255}, {210, 250, 255}, {255, 255, 255}},
                                          {{0, 255, 220}, {0, 150, 255}, {130, 65, 255}, {255, 45, 205}, {255, 100, 120}},
                                          {{255, 70, 70}, {255, 175, 45}, {235, 235, 70}, {60, 225, 120}, {85, 160, 255}}};
    t = std::clamp(t, 0.0f, 1.0f);
    if (id <= 1) {
        const std::string a = gradient_ansi(s.visualizer_color, s.visualizer_color_end, t);
        if (std::sscanf(a.c_str(), "\x1b[38;2;%d;%d;%dm", &r, &g, &b) != 3) r = g = b = 220;
        return;
    }
    if (id == 2) {
        osci_temperature_rgb(t, r, g, b);
        return;
    }
    if (id == 8) {
        r = 70;
        g = 255;
        b = 90;
        return;
    } // classic green: the phosphor of an old scope, brightness alone makes the picture
    const int k = std::clamp(id - 3, 0, 4);
    const float f = t * 4.0f;
    const int i = std::min(3, static_cast<int>(f));
    const float u = f - static_cast<float>(i);
    r = static_cast<int>(kStops[k][i][0] + (kStops[k][i + 1][0] - kStops[k][i][0]) * u);
    g = static_cast<int>(kStops[k][i][1] + (kStops[k][i + 1][1] - kStops[k][i][1]) * u);
    b = static_cast<int>(kStops[k][i][2] + (kStops[k][i + 1][2] - kStops[k][i][2]) * u);
}
// The spectrogram's "gradient" colours: the two ends of the VIZ gradient (Settings -> COLORS), like the oscilloscope's.
void spectro_gradient_from(const Settings& st) {
    int r0 = 255, g0 = 255, b0 = 255, r1 = 255, g1 = 255, b1 = 255;
    osci_palette_rgb(st, 0, 0.0f, r0, g0, b0);
    osci_palette_rgb(st, 0, 1.0f, r1, g1, b1);
    { // Spectrogram Gradient Vividness (as disk = the disk's): the two ends made fuller and brighter
        const float v = static_cast<float>(std::clamp(st.vivid_of(st.spectro_vivid), 0, 150)) / 100.0f;
        float a[3] = {static_cast<float>(r0), static_cast<float>(g0), static_cast<float>(b0)},
              b[3] = {static_cast<float>(r1), static_cast<float>(g1), static_cast<float>(b1)};
        vivid_boost(a, v);
        vivid_boost(b, v);
        r0 = static_cast<int>(a[0] + 0.5f);
        g0 = static_cast<int>(a[1] + 0.5f);
        b0 = static_cast<int>(a[2] + 0.5f);
        r1 = static_cast<int>(b[0] + 0.5f);
        g1 = static_cast<int>(b[1] + 0.5f);
        b1 = static_cast<int>(b[2] + 0.5f);
    }
    auto c8 = [](int v) { return static_cast<uint8_t>(std::clamp(v, 0, 255)); };
    spectro_set_gradient({c8(r0), c8(g0), c8(b0)}, {c8(r1), c8(g1), c8(b1)});
}
VideoFxGradient video_fx_gradient(const Settings& st) {
    VideoFxGradient g;
    g.sat = std::clamp(st.video_grad_sat, 0, 100);
    g.vivid = std::clamp(st.video_grad_vivid, 0, 100);
    const std::string* col[3] = {&st.viz_left_color, &st.viz_center_color, &st.viz_right_color};
    std::string own[3];
    if (st.viz_center_color.empty()) { // a two colour gradient: the middle is halfway
        own[0] = st.visualizer_color;
        own[2] = st.visualizer_color_end;
        int r0, g0, b0, r1, g1, b1;
        if (try_parse_rgb(own[0], r0, g0, b0) && try_parse_rgb(own[2], r1, g1, b1)) {
            const int v[3][3] = {{r0, g0, b0}, {(r0 + r1) / 2, (g0 + g1) / 2, (b0 + b1) / 2}, {r1, g1, b1}};
            for (int i = 0; i < 3; ++i)
                for (int k = 0; k < 3; ++k) g.c[i][k] = static_cast<unsigned char>(std::clamp(v[i][k], 0, 255));
        }
        return g;
    }
    for (int i = 0; i < 3; ++i) {
        int r, gg, b;
        if (try_parse_rgb(*col[i], r, gg, b)) {
            g.c[i][0] = static_cast<unsigned char>(std::clamp(r, 0, 255));
            g.c[i][1] = static_cast<unsigned char>(std::clamp(gg, 0, 255));
            g.c[i][2] = static_cast<unsigned char>(std::clamp(b, 0, 255));
        }
    }
    return g;
}
std::string osci_rgb_seq(int r, int g, int b, float k) {
    auto sc = [k](int v) { return std::clamp(static_cast<int>(static_cast<float>(v) * k), 0, 255); };
    return "\x1b[38;2;" + std::to_string(sc(r)) + ";" + std::to_string(sc(g)) + ";" + std::to_string(sc(b)) + "m";
}
std::string osci_dim_ansi(const std::string& ansi, float k) {
    int r, g, b;
    if (std::sscanf(ansi.c_str(), "\x1b[38;2;%d;%d;%dm", &r, &g, &b) != 3) return ansi; // palette colour: can't scale
    return osci_rgb_seq(r, g, b, k);
}
OscilloscopeVisualizer::Params osci_scope_params(const Settings& s, double dt, int style) { // style: 0 braille, 1 image, -1 the one in use
    const OsciSet& o = style < 0 ? s.osci() : s.osci_set[style == 1 ? 1 : 0];
    OscilloscopeVisualizer::Params p;
    // the afterglow is set per frame at 30 fps: scale by the real frame time so another frame rate keeps the same look
    p.decay = std::pow(o.decay, static_cast<float>(std::clamp(dt, 0.004, 0.15) * 30.0));
    p.dot_threshold = o.dot_threshold;
    p.tail_brightness = o.tail;
    p.interpolate = o.interp;
    p.z_axis = o.z;
    p.z_depth = o.z_depth;
    p.z_source = o.z_source;
    p.trace = o.trace;
    p.rotate = o.rotate;
    p.mono_phase = o.mono_phase;
    p.glow = o.glow;
    p.mode = s.osci_mode;
    if (o.music) {
        p.mono_phase = false;
        p.fixed_gain = true;
    } // oscilloscope music mode: the exact figure
    p.crt = o.crt;
    p.low_rate_blank = o.low_rate;
    p.dwell = o.dwell;
    p.rough = o.rough;
    return p;
}

// Lays one meta-editor entry (typed or fetched, saved or not) over the block
// the main screen shows for the playing file. `cur` is the file's path BEFORE
// any rename, which is how a name that is only the file name (no title tag)
// is recognised. Empty tag values show as "-" like probe_metadata() does.
void overlay_meta_entry(TrackMetadata& md, const MetaEditEntry& e, const fs::path& cur) {
    auto dash = [](const std::string& v) { return v.empty() ? std::string("-") : v; };
    const int ti = static_cast<int>(MetaField::Title), ar = static_cast<int>(MetaField::Artist);
    const int al = static_cast<int>(MetaField::Album), yr = static_cast<int>(MetaField::Year), ge = static_cast<int>(MetaField::Genre);
    const int fn = static_cast<int>(MetaField::FileName);
    if (e.edited[ti]) {
        md.name = e.value[ti].empty() ? path_utf8(cur.stem()) : e.value[ti];
    } else if (e.edited[fn] && !e.value[fn].empty() && md.name == path_utf8(cur.stem())) {
        md.name = e.value[fn]; // no title tag: the name IS the file name, and it is being renamed
    }
    if (e.edited[ar]) md.artist = dash(e.value[ar]);
    if (e.edited[al]) md.album = dash(e.value[al]);
    if (e.edited[yr]) md.year = dash(e.value[yr]);
    if (e.edited[ge]) md.genre = dash(e.value[ge]);
}

// What the main screen shows: the loaded metadata_ with the pending meta-editor
// edits of the playing local file on top, so typing or fetching in the editor
// (SHIFT+n, SHIFT+t, ...) is visible there at once, before CTRL+s writes it.
TrackMetadata App::display_metadata() const {
    TrackMetadata md = metadata_;
    if (!has_track_ || !current_.is_local || current_.path.empty()) return md;
    if (const MetaEditEntry* e = meta_entry(path_utf8(current_.path))) overlay_meta_entry(md, *e, current_.path);
    return md;
}

// What the meta data panel needs at the least. In a window that is too narrow the disk goes first, and the oscilloscope /
// lyrics field before it; in a window that is too short for it the whole panel goes (show_metadata_panel()).
namespace {
constexpr int kMetaMinW = 20; // the meta data column: "Title     : " and a few characters of the value
constexpr int kMultiVizPaneMin = 40; // Multi-Viz: the narrowest pane
constexpr int kVizMinW = 14; // the oscilloscope / lyrics field beside it
constexpr int kMinListRows = 4; // list / queue rows the window must still have for the panel to stay
}

// The panel stays when the window has the rows for it AND the list and queue panes beneath still get kMinListRows of their own
// (the fixed parts: progress bar and search box), and when it is wide enough for the meta data column.
bool App::show_metadata_panel(int total_width) const {
    if (total_width - 4 - 2 < kMetaMinW) return false;
    const int panel_rows = disk_.height() + 2;
    const int chrome = static_cast<int>(build_progress_panel(total_width).size() + build_search_bar(total_width).size());
    return main_frame_rows() - 2 - (panel_rows + chrome) >= kMinListRows;
}

// The width of an artist column in a list: `base` columns (16: what a pane of a normal window has), but a wider pane gives it `percent` of its width, so on a
// wide screen the artist is not squeezed into a corner next to a very long title. At most `cap`.
static int artist_col_w(int inner, int base, int percent, int cap) { return std::clamp(inner * percent / 100, base, std::max(base, cap)); }

// The columns of the top pane: the meta data column and the viz field (as build_metadata_panel() lays them out), and how many Multi-Viz panes the field has
// (the first included). The pane height needs them too (Multi-Viz Ratio Override), so both go through here.
struct App::TopLayout {
    bool show_disk = false, show_viz = false;
    int meta_w = 0, lyrics_w = 0, wall_w = 0, panes = 1;
};
App::TopLayout App::top_layout(int total_width) const {
    TopLayout t;
    const int inner = total_width - 4;
    const std::string sep = "  " + settings_.meta_separator + "  ";
    const int sep_w = display_width(sep);
    t.show_disk = settings_.element_disk && inner - disk_.width() - sep_w >= kMetaMinW;
    const int disk_w = t.show_disk ? disk_.width() : 0;
    const int avail = std::max(10, inner - disk_w - (t.show_disk ? sep_w : 2));
    const int setup_avail = settings_.element_disk ? inner - disk_.width() - sep_w : inner - 2;
    t.show_viz = settings_.element_vizfield && setup_avail >= kMetaMinW + kVizMinW;
    // (Wide Spectrum Bar: the meta data column is half of what the disk leaves, as wide as the field -- never narrower than it always was)
    t.meta_w = std::min(settings_.wide_spectrum ? std::max(42, avail / 2) : 42, std::max(kMetaMinW, avail - kVizMinW));
    t.meta_w = std::min(t.meta_w, avail);
    t.lyrics_w = std::max(0, avail - t.meta_w);
    if (!t.show_viz) {
        t.meta_w = avail;
        t.lyrics_w = 0;
    }
    const int pstyle = std::clamp(settings_.top_pane_style, 0, panestyle::kStyles - 1);
    if (panestyle::split(pstyle) && pstyle != 4 && t.show_viz && t.lyrics_w - 2 >= kVizMinW) {
        t.wall_w = 2;
        t.lyrics_w -= 2;
    }
    if (settings_.multiviz && t.show_viz && (has_track_ || listening_)) {
        int n = 0;
        for (const int pk : {settings_.mv_2, settings_.mv_3})
            if (pk >= 1 && pk <= 6) ++n;
        while (n > 0 && t.lyrics_w < (n + 1) * kMultiVizPaneMin + n) --n;
        t.panes = n + 1;
    }
    return t;
}

// The rows of the top pane's content. As tall as the disk by default; Top Pane Ratio (Wide Screen Options) shares the rows of the screen between the
// top pane and the list below it in a ratio (top : bottom, the two boxes with their borders), never below the disk's height (the rows the meta data
// and the spectrum bar need) and never so tall that the list below it has fewer than kMinListRows. While two or more Multi-Viz panes fit, the Multi-Viz
// Ratio Override replaces that ratio when it is set.
int App::top_pane_height(int total_width) const {
    const int base = disk_.height();
    int r = std::clamp(settings_.top_pane_ratio, 0, 4);
    if (settings_.mv_ratio > 0 && top_layout(total_width).panes >= 2) r = std::clamp(settings_.mv_ratio, 0, 4);
    if (r == 0) return base;
    static const int kTop[] = {0, 1, 1, 3, 2}, kBottom[] = {0, 2, 1, 2, 1};
    const int chrome = static_cast<int>(build_progress_panel(total_width).size() + build_search_bar(total_width).size());
    const int t = main_frame_rows() - chrome; // the rows for the top box and the list box together
    const int box = t * kTop[r] / (kTop[r] + kBottom[r]); // the top box with its two border rows
    const int most = t - 2 - 2 - kMinListRows; // (the list box has two border rows as well)
    return std::max(base, std::min(box - 2, most));
}

// What the parts of build_metadata_panel() share: the layout of the panel and the rows of its three columns (disk, meta data, field).
struct App::MetaPanel {
    int total_width = 0;
    int inner = 0;
    int book_extra = 0;
    int sep_w = 0;
    int wall_w = 0; // Pane Style "three panes": the two columns (a blank and the wall) between the meta data and the field, taken from the field
    int disk_pad = 0; // Classic Disk Border off: the columns the disk moves right to sit in the middle of the space before the meta data
    int panel_h = 0;
    int disk_lead = 0; // rows above the disk when the top pane is taller than the disk (it stands in the middle)
    int fixed_extra = 0;
    int avail = 0;
    int setup_avail = 0;
    int meta_w = 0;
    int lyrics_w = 0;
    int disk_w = 0;
    bool show_disk = false;
    bool show_viz = false;
    bool cover_pic_img = false;
    bool book_pic_img = false;
    bool lyrics_wide = false;
    bool lyrics_avail = false;
    bool video_missing = false;
    std::string sep;
    std::string lyrics_status;
    std::vector<std::string> disk_frame;
    std::vector<std::string> meta_rows;
    std::vector<std::string> lyric_rows;
    std::vector<int> bars;
    std::vector<LyricLine> lines_copy;
    std::vector<LyricLine> lines_orig; // (before the Latin letters: the translations are matched against these)
    double elapsed = 0;
    double lyrics_delay = 0;
    // Multi-Viz: the field is a row of panes; meta_panel_field() draws one of them (the first, or a copy of the panel for a further one)
    bool secondary = false; // a further pane: no lyrics, no caption, no note -- only the visual `force_viz` names
    int force_viz =
        -1; // >= 0: the pane shows this visual (area_viz codes: 0 sphere, 1 oscilloscope, 2 spectrogram, 4 video, 5 MilkDrop, 6 Chladni) instead of the usual view
    int field_dx = 0; // the columns the pane lies right of where the field starts (the pictures are placed by them)
    int slot_override = -1; // -1: the cover / book rules decide the picture slot; 0 gfx_, 1 gfx2_, 2 none free (the pane falls back to text)
    bool pane_last = true; // the last (rightmost) pane: a full size picture may take the column of padding at the right
    bool viz_drawn = false; // a visual was drawn into the pane
    int used_mask = 0; // bit per visual code the panes show already (a visual is drawn once)
};

void App::meta_panel_disk(MetaPanel& m) const {
    [[maybe_unused]] const int total_width = m.total_width;
    [[maybe_unused]] auto& inner = m.inner;
    [[maybe_unused]] auto& book_extra = m.book_extra;
    [[maybe_unused]] auto& sep_w = m.sep_w;
    const int disk_pad = m.disk_pad;
    [[maybe_unused]] auto& panel_h = m.panel_h;
    [[maybe_unused]] auto& fixed_extra = m.fixed_extra;
    [[maybe_unused]] auto& avail = m.avail;
    [[maybe_unused]] auto& setup_avail = m.setup_avail;
    [[maybe_unused]] auto& meta_w = m.meta_w;
    [[maybe_unused]] auto& lyrics_w = m.lyrics_w;
    [[maybe_unused]] auto& disk_w = m.disk_w;
    [[maybe_unused]] auto& show_disk = m.show_disk;
    [[maybe_unused]] auto& show_viz = m.show_viz;
    [[maybe_unused]] auto& cover_pic_img = m.cover_pic_img;
    [[maybe_unused]] auto& book_pic_img = m.book_pic_img;
    [[maybe_unused]] auto& lyrics_wide = m.lyrics_wide;
    [[maybe_unused]] auto& lyrics_avail = m.lyrics_avail;
    [[maybe_unused]] auto& video_missing = m.video_missing;
    [[maybe_unused]] auto& sep = m.sep;
    [[maybe_unused]] auto& lyrics_status = m.lyrics_status;
    [[maybe_unused]] auto& disk_frame = m.disk_frame;
    [[maybe_unused]] auto& meta_rows = m.meta_rows;
    [[maybe_unused]] auto& lyric_rows = m.lyric_rows;
    [[maybe_unused]] auto& bars = m.bars;
    [[maybe_unused]] auto& lines_copy = m.lines_copy;
    [[maybe_unused]] auto& elapsed = m.elapsed;
    [[maybe_unused]] auto& lyrics_delay = m.lyrics_delay;
    // A top pane taller than the disk (Top Pane Ratio): the disk, the cover and the picture keep their size and stand in the middle: `lead` rows above, the
    // rest below. (A picture's rows are the disk's; the braille book art centres itself in the whole height.)
    const int dh = disk_.height(), lead = std::clamp(m.disk_lead, 0, std::max(0, panel_h - dh));
    auto in_pic = [&](int i) { return i >= lead && i < lead + dh; };
    const std::string blank_row(static_cast<size_t>(std::max(0, disk_w)), ' ');
    if (show_disk && audiobook_ && book_picture_gfx(2 + disk_pad, disk_w, dh)) {
        book_pic_img = true;
        gfx_.row += lead;
        // placeholder cells: the main loop writes them as spaces or (Sixel) skips them so the picture stays
        for (int i = 0; i < panel_h; ++i) disk_frame.push_back(in_pic(i) ? gfx_hole(disk_w) : blank_row);
    } else if (show_disk && audiobook_) {
        // The opening book takes the disk's place: braille dots in the colour wave. It is smaller than the disk, so it sits
        // centred between the left border and the ':' of the separator (a column to the right of the exact middle when the
        // widths do not divide), and in the upper part of the field (centred vertically).
        const std::vector<std::string> art = book_art_lines(0, book_->anim_t);
        const int art_w = BookArt::get(BookArt::Which::Book).cols();
        const int left = std::clamp((disk_w + 4 - art_w + 1) / 2 - 2 + 1 + 1, 0, std::max(0, disk_w - art_w));
        const int top = std::max(0, (panel_h - static_cast<int>(art.size())) / 2 - 2); // two rows above the middle: the sparkles rise above the book
        for (int i = 0; i < panel_h; ++i) {
            const int ai = i - top;
            if (ai >= 0 && ai < static_cast<int>(art.size()))
                disk_frame.push_back(std::string(static_cast<size_t>(left), ' ') + art[static_cast<size_t>(ai)] +
                                     std::string(static_cast<size_t>(std::max(0, disk_w - left - art_w)), ' '));
            else disk_frame.emplace_back(std::string(static_cast<size_t>(disk_w), ' '));
        }
    } else if (show_disk && !audiobook_ && eff_album_cover() && album_cover_gfx(2 + disk_pad, disk_w, dh)) {
        // Album Cover: the cover of the playing track is a pixel image in the disk's place (it uses the picture slot gfx_, so the
        // oscilloscope image goes into the second slot gfx2_)
        cover_pic_img = true;
        gfx_.row += lead;
        for (int i = 0; i < panel_h; ++i) disk_frame.push_back(in_pic(i) ? gfx_hole(disk_w) : blank_row);
    } else if (show_disk && !audiobook_ && eff_album_cover() && (gfxs_.proto == GfxProto::None || eff_cover_mode() >= 5) &&
               !(disk_frame = album_cover_lines(disk_w, dh)).empty()) {
        // (no Kitty / Sixel: the cover in braille dots)
        disk_frame.insert(disk_frame.begin(), static_cast<size_t>(lead), blank_row);
        while (static_cast<int>(disk_frame.size()) < panel_h) disk_frame.push_back(blank_row);
    } else if (show_disk) {
        disk_frame.clear();
        disk_frame = disk_.frame(angle_);
        while (static_cast<int>(disk_frame.size()) < dh) disk_frame.emplace_back(std::string(disk_w, ' '));
        for (size_t row_i = 0; row_i < disk_frame.size(); ++row_i) {
            float t = disk_frame.size() > 1 ? static_cast<float>(row_i) / static_cast<float>(disk_frame.size() - 1) : 0.0f;
            std::string disk_end = settings_.disk_color_end;
            std::string row_ansi = disk_gradient_ansi(settings_.disk_color, disk_end, t, settings_.disk_vivid);
            disk_frame[row_i] = row_ansi + disk_frame[row_i] + "\x1b[0m";
        }
        disk_frame.insert(disk_frame.begin(), static_cast<size_t>(lead), blank_row);
        while (static_cast<int>(disk_frame.size()) < panel_h) disk_frame.push_back(blank_row);
    }
}

void App::meta_panel_info(MetaPanel& m) const {
    [[maybe_unused]] const int total_width = m.total_width;
    [[maybe_unused]] auto& inner = m.inner;
    [[maybe_unused]] auto& book_extra = m.book_extra;
    [[maybe_unused]] auto& sep_w = m.sep_w;
    [[maybe_unused]] auto& panel_h = m.panel_h;
    [[maybe_unused]] auto& fixed_extra = m.fixed_extra;
    [[maybe_unused]] auto& avail = m.avail;
    [[maybe_unused]] auto& setup_avail = m.setup_avail;
    [[maybe_unused]] auto& meta_w = m.meta_w;
    [[maybe_unused]] auto& lyrics_w = m.lyrics_w;
    [[maybe_unused]] auto& disk_w = m.disk_w;
    [[maybe_unused]] auto& show_disk = m.show_disk;
    [[maybe_unused]] auto& show_viz = m.show_viz;
    [[maybe_unused]] auto& cover_pic_img = m.cover_pic_img;
    [[maybe_unused]] auto& book_pic_img = m.book_pic_img;
    [[maybe_unused]] auto& lyrics_wide = m.lyrics_wide;
    [[maybe_unused]] auto& lyrics_avail = m.lyrics_avail;
    [[maybe_unused]] auto& video_missing = m.video_missing;
    [[maybe_unused]] auto& sep = m.sep;
    [[maybe_unused]] auto& lyrics_status = m.lyrics_status;
    [[maybe_unused]] auto& disk_frame = m.disk_frame;
    [[maybe_unused]] auto& meta_rows = m.meta_rows;
    [[maybe_unused]] auto& lyric_rows = m.lyric_rows;
    [[maybe_unused]] auto& bars = m.bars;
    [[maybe_unused]] auto& lines_copy = m.lines_copy;
    [[maybe_unused]] auto& elapsed = m.elapsed;
    [[maybe_unused]] auto& lyrics_delay = m.lyrics_delay;
    // meta content rows
    meta_rows.assign(panel_h, std::string());
    // (bars: see MetaPanel) // computed once below, reused by the sphere visualizer fallback further down
    if (has_track_ || listening_) {
        int meta_row_cursor_ = 1; // row 0 stays blank: the metadata block starts below the panel's top edge (the idle message is centred in the column instead)
        std::string k_col = settings_.meta_key_color.empty() ? ansi_for(settings_.list_color) : ansi_for(settings_.meta_key_color);
        std::string v_col = settings_.meta_val_color.empty() ? ansi_for(settings_.list_color) : ansi_for(settings_.meta_val_color);
        // Rows that may be used by the metadata block: everything above the
        // visualizer's fixed two bottom rows (all rows when the visualizer is
        // switched off). Nothing below can ever reach past this line, so the
        // spectrum is never overwritten, shifted or pushed -- whatever the
        // tags look like.
        // (Hi-Fi bars are up to four rows high: as many as the meta data leave, at least two)
        const bool hifi_bars = settings_.element_visualizer && settings_.bars_style == 1;
        // with a wall (three panes) or the field's edge (two panes) right of the meta data the bars end one column earlier: in the middle of their pane / not touching the field
        const int bar_trim = (m.wall_w > 0 || (show_viz && settings_.top_pane_style == 4)) ? 1 : 0;
        const int viz_rows = !settings_.element_visualizer ? 0 : hifi_bars ? std::clamp(panel_h - 11, 2, 4) : 2;
        const int last_meta_row = panel_h - viz_rows - 1;
        // `marquee_slot` >= 0: the value always takes exactly one row and, when
        // it is wider than the column, scrolls through it (Name / Artist /
        // Album). Otherwise it wraps over up to `max_lines` rows, but only as
        // many as are still free (Location).
        auto kv = [&](const std::string& label, const std::string& value, int max_lines = 1, int marquee_slot = -1) {
            if (meta_row_cursor_ > last_meta_row) return; // no free row left: drop it, never touch the visualizer rows
            std::string mapped_label = apply_font_map(label, settings_.font_map);
            std::string mapped_val = apply_font_map(value, settings_.font_map);
            int avail_v = std::max(0, meta_w - 12);
            std::string l_pad = pad_right(mapped_label, 10);

            std::vector<std::string> value_lines;
            if (marquee_slot >= 0 && marquee_slot < 3) {
                // The scroll restarts whenever the text changes (new track).
                const int key = static_cast<int>(std::hash<std::string>{}(mapped_val) & 0x7fffffffu);
                // the scrolling text ends one column before the next field starts
                const int mw = std::max(1, avail_v - 1);
                value_lines.push_back(marquee_or_truncate(mapped_val, mw, key, marquee_.meta_idx[marquee_slot], marquee_.meta_since[marquee_slot]) +
                                      (avail_v > 0 ? " " : ""));
            } else {
                const int room = std::max(1, last_meta_row - meta_row_cursor_ + 1);
                value_lines = wrap_lines(mapped_val, avail_v, std::min(max_lines, room));
                if (value_lines.empty()) value_lines.push_back(std::string());
            }

            for (size_t li = 0; li < value_lines.size(); ++li) {
                if (meta_row_cursor_ > last_meta_row) break; // never past the visualizer
                const std::string& v_tr = value_lines[li];
                bool first = (li == 0);
                // Continuation lines repeat the label column as blank
                // space (not the colon) so the wrapped text lines up
                // directly under where the value on line one starts.
                std::string label_col = first ? l_pad : std::string(10, ' ');
                std::string sep_txt = first ? ": " : "  ";
                std::string plain = label_col + sep_txt + v_tr;
                std::string ansi =
                    first ? (k_col + label_col + "\x1b[0m" + sep_txt + v_col + v_tr + "\x1b[0m") : (label_col + sep_txt + v_col + v_tr + "\x1b[0m");
                ansi += std::string(std::max(0, meta_w - display_width(plain)), ' ');
                meta_rows[meta_row_cursor_++] = ansi;
            }
        };
        // Name, Artist and Album are the fields most likely to overrun the
        // column (long titles, multi-artist collabs). They stay on one row
        // each and scroll as a marquee when too long, so the block has a
        // fixed height and the visualizer below is never affected. Location
        // (deep folder paths) may still use a second row if one is free.
        const TrackMetadata shown = display_metadata(); // pending meta-editor edits included
        // The first line follows SHIFT+n (HKeyToggleMetaOnly), like the list rows do: "Title" is the title tag (the
        // file name when the file has none), "File" is the file name -- also with a pending FILE rename applied.
        // Streams have no file name and always show "Title".
        const bool show_file = !listening_ && has_track_ && current_.is_local && !current_.path.empty() && !settings_.meta_only;
        std::string first_value = shown.name;
        if (show_file) {
            first_value = clean_tag_text(path_utf8(current_.path.stem()));
            if (const MetaEditEntry* me = meta_entry(path_utf8(current_.path))) {
                const int fn = static_cast<int>(MetaField::FileName);
                if (me->edited[fn] && !me->value[fn].empty()) first_value = me->value[fn];
            }
        }
        if (listening_) {
            kv("Listening", listen_->source, 1, 0);
            kv("Track", has_track_ ? shown.name + " (waits)" : std::string("-"), 1, 1);
        } else if (audiobook_) {
            // The audio book's block: everything that matters for a book (tags read by book_poll(), "-" while they load).
            const bool tags_ready = book_->meta_path == path_utf8(current_.path);
            auto tag = [&](int i) {
                return tags_ready && !book_->meta_vals[static_cast<size_t>(i)].empty() ? book_->meta_vals[static_cast<size_t>(i)] : std::string("-");
            };
            std::string book_name = tag(1);
            if (book_name == "-" && !book_->dir.empty()) book_name = path_utf8(path_from_utf8(book_->dir).filename());
            const int cur_ch = book_current_chapter();
            std::string chapter = tag(4);
            if (chapter == "-") chapter = path_utf8(current_.path.stem());
            if (cur_ch >= 0 && chapters_[static_cast<size_t>(cur_ch)].part)
                chapter = chapters_[static_cast<size_t>(cur_ch)].title; // (a chapter inside the file: its own title)
            if (cur_ch >= 0) chapter = std::to_string(cur_ch + 1) + "/" + std::to_string(chapters_.size()) + "  " + chapter;
            double total = 0, done = 0;
            bool complete = false;
            book_totals(elapsed, total, done, complete);
            auto clock = [](double sec) {
                const long long t = static_cast<long long>(std::max(0.0, sec) + 0.5);
                char b[32];
                if (t >= 3600) std::snprintf(b, sizeof b, "%lld:%02lld:%02lld", t / 3600, (t / 60) % 60, t % 60);
                else std::snprintf(b, sizeof b, "%02lld:%02lld", t / 60, t % 60);
                return std::string(b);
            };
            kv("Book", book_name, 1, 0);
            kv("Author", tag(2), 1, 1);
            kv("Narrator", tag(3), 1, 2);
            kv("Chapter", chapter);
            kv("Publisher", tag(5));
            kv("Genre", tag(6));
            if (total > 0) {
                kv("Length", clock(total) + (complete ? "" : " +"));
                kv("Heard", clock(done) + "  (" + std::to_string(static_cast<int>(100.0 * done / total + 0.5)) + " %)");
            }
            kv("Sampling", sampling_text(metadata_.sampling));
            kv("Format", metadata_.format);
            kv("File size", metadata_.file_size);
        } else {
            kv(show_file ? "File" : "Title", first_value, 1, 0);
            kv("Artist", shown.artist, 1, 1);
            kv("Album", shown.album, 1, 2);
            kv("Year", shown.year);
            kv("Genre", shown.genre);
            kv("Sampling", sampling_text(metadata_.sampling));
            kv("Format", format_text());
            kv("File size", metadata_.file_size);
            kv("Location", metadata_.location, 2);
            if (!metadata_.extra_label.empty()) kv(metadata_.extra_label, metadata_.extra_value);
        }

        // Real spectrum visualizer (KISS FFT), not a copy of the progress
        // bar's RMS envelope. Two rows: bottom row is the base level
        // (0-4), top row is whatever's left over above that (0-4) so
        // taller peaks build upward — attached to the panel's bottom row
        // per instruction, with the second row directly above it.
        if (hifi_bars) {
            // the Hi-Fi style: a stereo spectrum, a braille dot column per frequency step, at the frame rate of the program
            const int viz_w = std::min(meta_w, settings_.wide_spectrum ? meta_w : show_viz ? 48 : 96) - bar_trim;
            bars = fft_.compute_bars(48, viz_dt_); // (the sphere below uses the classic bars)
            HifiView hv;
            hv.cells = viz_w;
            hv.rows = viz_rows;
            hv.resolution = settings_.hifi_resolution;
            hv.channels = settings_.hifi_channels;
            hv.color = settings_.hifi_color;
            hv.scale = settings_.hifi_scale;
            hv.adapt = settings_.hifi_adapt;
            hv.fscale = settings_.hifi_fscale;
            hv.gain = settings_.hifi_gain;
            hv.range = settings_.hifi_range;
            hv.split = settings_.hifi_split;
            hv.fluidity = settings_.hifi_fluidity;
            hv.degradation = settings_.hifi_degradation;
            hv.viscosity = settings_.hifi_viscosity;
            hv.dt = viz_dt_;
            spectro_gradient_from(settings_);
            const auto& pal = spectro_palette(settings_.spectro.scheme);
            std::vector<std::string> hrows = hifi_rows(
                hifi(), hv,
                [&](float t) {
                    return !settings_.viz_center_color.empty()
                        ? vivid_multi_stop_gradient_ansi(settings_.viz_left_color, settings_.viz_center_color, settings_.viz_right_color, t,
                                                         settings_.vivid_of(settings_.bars_vivid))
                        : vivid_gradient_ansi(settings_.visualizer_color, settings_.visualizer_color_end, t, settings_.vivid_of(settings_.bars_vivid));
                },
                [&](float f) {
                    const auto& c = pal[static_cast<size_t>(std::clamp(48 + static_cast<int>(f * 207.0f), 0, 255))];
                    return vivid_sgr("\x1b[38;2;" + std::to_string(c[0]) + ";" + std::to_string(c[1]) + ";" + std::to_string(c[2]) + "m",
                                     settings_.vivid_of(settings_.bars_vivid));
                });
            for (int r = 0; r < viz_rows; ++r) {
                std::string line = hrows[static_cast<size_t>(r)];
                if (viz_w < meta_w) line += std::string(static_cast<size_t>(meta_w - viz_w), ' ');
                meta_rows[static_cast<size_t>(panel_h - viz_rows + r)] = line;
            }
        } else if (settings_.element_visualizer) {
            int viz_w = std::min(meta_w, settings_.wide_spectrum ? meta_w : show_viz ? 48 : 96) - bar_trim;
            bars = fft_.compute_bars(viz_w, viz_dt_);
            std::string viz_top, viz_bottom;
            int nbars = static_cast<int>(bars.size());
            for (int i = 0; i < nbars; ++i) {
                int level = bars[i];
                float t = nbars > 1 ? static_cast<float>(i) / static_cast<float>(nbars - 1) : 0.0f;
                std::string bar_ansi;
                if (!settings_.viz_center_color.empty()) {
                    bar_ansi = vivid_multi_stop_gradient_ansi(settings_.viz_left_color, settings_.viz_center_color, settings_.viz_right_color, t,
                                                              settings_.vivid_of(settings_.bars_vivid));
                } else {
                    bar_ansi = vivid_gradient_ansi(settings_.visualizer_color, settings_.visualizer_color_end, t, settings_.vivid_of(settings_.bars_vivid));
                }
                viz_bottom += bar_ansi;
                viz_bottom += fft_glyph(std::min(level, 4));
                viz_top += bar_ansi;
                viz_top += fft_glyph(std::max(0, level - 4));
            }
            viz_top += "\x1b[0m";
            viz_bottom += "\x1b[0m";
            if (viz_w < meta_w) {
                std::string tail(meta_w - viz_w, ' ');
                viz_top += tail;
                viz_bottom += tail;
            }
            meta_rows[panel_h - 2] = viz_top;
            meta_rows[panel_h - 1] = viz_bottom;
        } else {
            bars = fft_.compute_bars(48, viz_dt_);
        }
    } else {
        // Nothing loaded -- never started, playback stopped with no track,
        // or the file that was playing got deleted. The message sits centred
        // (both ways) in the metadata/visualizer column instead of being
        // glued to its first row, where it would hide behind the disk.
        meta_rows[std::max(0, panel_h / 2 - 1)] = center_pad(audiobook_ ? "No Narrative Loaded" : "No Track Loaded", meta_w);
        // ("Hit [n] to proceed" is the music player's hint: the next song. The audio book has no such thing to proceed to.)
        if (!audiobook_ && panel_h / 2 < static_cast<int>(meta_rows.size()))
            meta_rows[static_cast<size_t>(panel_h / 2)] = center_pad("Hit [" + hotkey_text("HKeyPlayNextSong", "n") + "] to proceed", meta_w);
    }
    for (int i = 0; i < static_cast<int>(meta_rows.size()); ++i) {
        if (meta_rows[i].empty()) { meta_rows[i] = std::string(meta_w, ' '); }
        // Every other row (kv data, visualizer, and the centred idle message
        // above -- center_pad() already pads that one to meta_w) was padded
        // by its own builder, and padding it again would miscount its ANSI
        // color escapes as visible columns, truncating it.
    }
}

void App::meta_panel_field(MetaPanel& m) const {
    [[maybe_unused]] const int total_width = m.total_width;
    [[maybe_unused]] auto& inner = m.inner;
    [[maybe_unused]] auto& book_extra = m.book_extra;
    [[maybe_unused]] auto& sep_w = m.sep_w;
    [[maybe_unused]] auto& panel_h = m.panel_h;
    [[maybe_unused]] auto& fixed_extra = m.fixed_extra;
    [[maybe_unused]] auto& avail = m.avail;
    [[maybe_unused]] auto& setup_avail = m.setup_avail;
    [[maybe_unused]] auto& meta_w = m.meta_w;
    [[maybe_unused]] auto& lyrics_w = m.lyrics_w;
    [[maybe_unused]] auto& disk_w = m.disk_w;
    [[maybe_unused]] auto& show_disk = m.show_disk;
    [[maybe_unused]] auto& show_viz = m.show_viz;
    [[maybe_unused]] auto& cover_pic_img = m.cover_pic_img;
    [[maybe_unused]] auto& book_pic_img = m.book_pic_img;
    [[maybe_unused]] auto& lyrics_wide = m.lyrics_wide;
    [[maybe_unused]] auto& lyrics_avail = m.lyrics_avail;
    [[maybe_unused]] auto& video_missing = m.video_missing;
    [[maybe_unused]] auto& sep = m.sep;
    [[maybe_unused]] auto& lyrics_status = m.lyrics_status;
    [[maybe_unused]] auto& disk_frame = m.disk_frame;
    [[maybe_unused]] auto& meta_rows = m.meta_rows;
    [[maybe_unused]] auto& lyric_rows = m.lyric_rows;
    [[maybe_unused]] auto& bars = m.bars;
    [[maybe_unused]] auto& lines_copy = m.lines_copy;
    [[maybe_unused]] auto& lines_orig = m.lines_orig;
    [[maybe_unused]] auto& elapsed = m.elapsed;
    [[maybe_unused]] auto& lyrics_delay = m.lyrics_delay;
    // lyrics window: word-wrapped, center-aligned, word-level highlight on
    // the active line — windowed so the active line's wrapped block is
    // always vertically centered, blank-padded at the edges.
    lyric_rows.assign(panel_h, std::string(lyrics_w, ' '));
    bool md_in_field = false; // (the field shows the MilkDrop picture this frame)
    lyrics_wide = false; // the full size picture also takes the column of padding at the right: the gap to the border is as small as at the top and bottom
    lyrics_avail = false;
    bool translit_held = false; // the lyrics wait for the kanji reader: they stay in their own letters until it has read all lines
    lyrics_delay = 0.0; // lyrics timing correction (ALT+L), seconds, + = lyrics later
    if (!m.secondary && !listening_) {
        std::lock_guard<std::mutex> lock(lyrics_.mutex);
        if (audiobook_) {
            // the audio book mode fetches no lyrics: its field shows the notes (or the visualization), never a "fetching" caption
        } else if (settings_.lyrics_on() && lyrics_.ready) {
            lines_copy = lyrics_.result.lines;
            lines_orig = lines_copy;
            translit_held = latinize_lyrics(lines_copy); // (the kanji reader is not through yet: the original text, drawn as it is, until it is)
            lyrics_delay = lyrics_.result.delay;
            lyrics_status = lyrics_.result.message;
            lyrics_avail = !lines_copy.empty();
            // the video view of a track without a video shows the "When No Video Shows" visual and nothing else: no "lyrics loaded (cached)" caption
            if (settings_.video_mode && settings_.video_view && settings_.novideo_viz != 4 && video_shown_for(current_.path).empty()) lyrics_status.clear();
        } else if (settings_.lyrics_on() && has_track_ &&
                   !(settings_.video_mode && settings_.video_view && settings_.novideo_viz != 4 && video_shown_for(current_.path).empty())) {
            lyrics_status = "fetching lyrics ..."; // (not on the video view of a track without a video that shows a visual: nothing is fetched there)
        }
        // else: Lyrics Engine is off -- no fetch ever ran, so there's
        // nothing to report. Leaving lyrics_status empty means the sphere
        // below renders with no caption at all, rather than a stale or
        // misleading status line.
    }

    video_missing = false; // the video view is on but this track has no video (or no room for it)
    if (m.secondary) {
        // (a further pane: the first pane did this already; the decoder is kept awake by the pane that shows the video, below)
    } else if (!(settings_.video_mode && settings_.video_view && has_track_ && !audiobook_) && video_.has_video()) { // not on the video view: the decoder rests
        // Away from the video view for a moment (sphere, lyrics ...): the decoder just waits with a full queue and the last picture
        // stays, so coming back resynchronises at once (frame_for restarts at the sound's time when it has run away). Only a long
        // absence ends the ffmpeg process.
        const auto now_t = std::chrono::steady_clock::now();
        if (video_away_since_ == std::chrono::steady_clock::time_point{}) video_away_since_ = now_t;
        if (now_t - video_away_since_ > std::chrono::seconds(60)) {
            video_.stop();
            video_away_since_ = {};
        }
    } else {
        if (video_away_since_ != std::chrono::steady_clock::time_point{}) video_pic_key_.clear(); // coming back: send the picture again
        video_away_since_ = {};
    }
    if (!has_track_ && audiobook_) {
        // No book loaded: the stack of books builds itself up where the visualizations are.
        const std::vector<std::string> st = book_art_lines(1, book_->idle_t);
        const int sw = BookArt::get(BookArt::Which::Stack).cols();
        const int start = std::max(0, (panel_h - static_cast<int>(st.size())) / 2);
        const int left = std::max(0, (lyrics_w - sw) / 2);
        for (int i = 0; i < static_cast<int>(st.size()) && start + i < panel_h && lyrics_w >= sw; ++i)
            lyric_rows[static_cast<size_t>(start + i)] = std::string(static_cast<size_t>(left), ' ') + st[static_cast<size_t>(i)] +
                std::string(static_cast<size_t>(std::max(0, lyrics_w - left - sw)), ' ');
    } else if (!has_track_ && !listening_) {
        // Nothing is playing, so there is no lyric visual and no lyric line to draw
        // and this column would just be empty. Fill it with the braille
        // cassette picture (kTapeArt above -- 15 rows of 30 cells, the disk's
        // own dimensions), centred in the column and tinted with the SAME
        // top-to-bottom disk gradient the rotating disk gets, so the idle
        // panel keeps the colour it has while playing.
        static const auto tape_t0 = std::chrono::steady_clock::now();
        const std::vector<std::string> tape = tape_frame(std::chrono::duration<double>(std::chrono::steady_clock::now() - tape_t0).count());
        int start = std::max(0, (panel_h - kTapeArtRows) / 2);
        for (int i = 0; i < kTapeArtRows && start + i < panel_h && lyrics_w > 0; ++i) {
            float t = panel_h > 1 ? static_cast<float>(start + i) / (panel_h - 1) : 0.0f;
            int left = (lyrics_w - kTapeArtWidth) / 2;
            std::string body = (left >= 0)
                ? std::string(left, ' ') + tape[static_cast<size_t>(i)] + std::string(lyrics_w - left - kTapeArtWidth, ' ')
                : utf8_skip_take(tape[static_cast<size_t>(i)], -left, lyrics_w); // column narrower than the art: keep its middle, never wrap braille cells
            lyric_rows[start + i] =
                disk_gradient_ansi(settings_.disk_color, settings_.disk_color_end, t, settings_.disk_vivid) + body + "\x1b[0m"; // (Disk Gradient Vividness)
        }
    } else if (m.force_viz < 0 && settings_.milkdrop_view && lyrics_w >= 12 && panel_h >= 4 && milkdrop_usable() &&
               !(audiobook_ && settings_.book_force_note && book_field_has_note()) && // (Force Note: a note in the field shows alone, no picture behind it)
               [&]() { // the MilkDrop view: the visuals fill the field (like the full-field video); false: they cannot run (the usual view then)
                   const bool wide = gfxs_.proto != GfxProto::None && m.pane_last;
                   const int lpad = (wide && m.wall_w > 0)
                       ? 0
                       : 1; // (one empty column at the left, as the video has; none beside a wall of the three panes: the picture then touches the wall as it touches the right border)
                   const int fw = lyrics_w + (wide ? 1 : 0) - lpad;
                   std::vector<std::string> mrows;
                   trim_left_next_ = wide && m.wall_w > 0;
                   const bool md_ok = milkdrop_field_rows(mrows, fw, panel_h, 2 + disk_w + (show_disk ? sep_w : 2) + meta_w + m.wall_w + m.field_dx + lpad,
                                                          cover_pic_img || book_pic_img, wide); // (the main pane only: a further pane draws through force_viz)
                   trim_left_next_ = false;
                   if (!md_ok) return false;
                   for (int i = 0; i < panel_h && i < static_cast<int>(mrows.size()); ++i)
                       lyric_rows[static_cast<size_t>(i)] = std::string(static_cast<size_t>(lpad), ' ') + mrows[static_cast<size_t>(i)];
                   lyrics_wide = wide;
                   md_in_field = true;
                   m.viz_drawn = true;
                   m.used_mask |= 1 << 5;
                   return true;
               }()) {
        // (drawn: lyric_rows hold the picture's cells)
    } else if (
        m.force_viz < 0 && settings_.video_mode && settings_.video_view && !audiobook_ && lyrics_w >= 12 && panel_h >= 6 &&
        [&]() { // (false: no video for this track -> "When No Video Shows" decides, see video_missing)   // the Video view: the picture of the track's video with the current lyric line under it
            const int vsize = video_size_for(current_.path);
            const bool wide = vsize == 2 && gfxs_.proto != GfxProto::None &&
                m.pane_last; // (a picture: the spare column minus half a cell, so the gap at the right is as wide as the one at the top and bottom)
            const int lpad = (wide && m.wall_w > 0)
                ? 0
                : 1; // one empty column at the left of the picture: the gap to the meta data column (its bars) is as wide as the one to the right border; none beside a wall of the three panes (the picture touches it as it touches the right border)
            const int fw = lyrics_w + (wide ? 1 : 0) -
                lpad; // the width video_field_rows gets; the lyric line is wrapped to the width it will be shown in (video_field_rows)
            std::vector<std::string> line_rows;
            video_ov_ref_.clear();
            if (lyrics_avail && video_lyrics_for(current_.path)) {
                const double lt = elapsed - lyrics_delay;
                int act = 0;
                for (size_t i = 0; i < lines_copy.size(); ++i) {
                    if (lines_copy[i].start_time <= lt) act = static_cast<int>(i);
                    else break;
                }
                const int ww = vsize == 3 ? std::max(12, (fw - 4) * 2 / 3)
                    : vsize == 2          ? std::max(12, fw * 2 / 3)
                                          : fw; // (the full / framed field: the line is a small box over the picture; the same widths as in video_field_rows)
                // Include Lyrics: 1 the lyric line, 2 + its translation under it, 3 the translation only (the lyric line where a line has none)
                const int vmode = video_lyr_mode_for(current_.path);
                const std::vector<std::string>* trp = nullptr;
                if (vmode >= 2) {
                    const auto& all = video_translations(lines_orig);
                    if (!all.empty()) trp = &all[static_cast<size_t>(std::clamp(vfull_tr_idx_, 0, static_cast<int>(all.size()) - 1))].lines;
                }
                line_rows = lyric_translation_rows(lines_copy, trp, act, lt, ww, vmode, settings_);
                video_ov_ref_ = lyric_translation_rows(lines_copy, trp, act, 1e9, ww, vmode, settings_); // (all words shown: the size of the box)
                // The rows the block needs at most on this track (so the picture keeps its size from line to line): 2 as ever, more only
                // with a translation shown.
                const std::string nkey = path_utf8(current_.path) + "|" + std::to_string(ww) + "|" + std::to_string(vmode) + "|" +
                    std::to_string(lines_copy.size()) + (trp ? "t" : "-");
                if (nkey != video_need_key_) {
                    video_need_key_ = nkey;
                    int need = 2;
                    if (trp)
                        for (size_t li = 0; li < lines_copy.size(); ++li) {
                            int n = 0;
                            for (const std::string& r : lyric_translation_rows(lines_copy, trp, static_cast<int>(li), 1e9, ww, vmode, settings_))
                                if (strip_csi(r).find_first_not_of(' ') != std::string::npos) ++n;
                            need = std::max(need, n);
                        }
                    video_need_rows_ = std::min(need, 5);
                }
            }
            std::vector<std::string> vrows;
            trim_left_next_ = wide && m.wall_w > 0;
            const bool vf_ok = video_field_rows(vrows, fw, panel_h, 2 + disk_w + (show_disk ? sep_w : 2) + meta_w + m.wall_w + m.field_dx + lpad, cover_pic_img,
                                                elapsed, line_rows, wide);
            trim_left_next_ = false;
            if (!vf_ok) {
                video_missing = true;
                return false;
            }
            for (int i = 0; i < panel_h && i < static_cast<int>(vrows.size()); ++i)
                lyric_rows[static_cast<size_t>(i)] = std::string(static_cast<size_t>(lpad), ' ') + vrows[static_cast<size_t>(i)];
            lyrics_wide = wide;
            m.viz_drawn = true;
            m.used_mask |= 1 << 4;
            return true;
        }()) {
        // (drawn: lyric_rows hold the picture's cells and the lyric line)
    } else if (!lyrics_avail || m.force_viz >= 0 || (video_missing && settings_.novideo_viz != 4)) {
        // A status message ("fetching...", "no lyrics found", etc.) is
        // only shown for the first 1.75s after it appears -- after that
        // the placeholder visual (sphere or osci) gets the whole panel to
        // itself instead of a permanently stuck caption line. Each distinct message content
        // gets its own fresh window (so "fetching..." showing, then
        // later "no lyrics found", each get their moment) rather than
        // one timer for the whole track.
        if (!m.secondary && lyrics_status != last_lyrics_status_) {
            last_lyrics_status_ = lyrics_status;
            lyrics_.status_shown_at = std::chrono::steady_clock::now();
        }
        double status_age = std::chrono::duration<double>(std::chrono::steady_clock::now() - lyrics_.status_shown_at).count();
        bool show_caption = status_age < 1.75 && !lyrics_status.empty() && m.force_viz < 0;

        if ((has_track_ || listening_) && lyrics_w >= 6 && panel_h >= 3) {
            // Fill the panel with the audio-reactive placeholder visual
            // instead of leaving it blank -- which one is picked by
            // Settings -> ANIMA/VIZ -> "Lyrics/Viz" / "When No Lyrics Show":
            //   sphere -> reuses `bars` (already computed for the main
            //             spectrum strip above, same frame) rather than
            //             running a second independent audio analysis.
            //   osci   -> XY scope (L = horizontal, R = vertical) drawn from the
            //             raw waveform ring the audio callback feeds
            //             (OscilloscopeVisualizer).
            // Both are tinted with the VIZ colors (Settings -> Colors ->
            // VIZ): the sphere with the pair's midpoint, the scope with a
            // LEFT -> RIGHT sweep, dimmed per cell by beam brightness.
            // The visual always gets the whole panel; a caption ("fetching lyrics ...") is a small box laid over its
            // bottom row (below), so the picture never changes its size or moves while it shows.
            const int viz_rows_h = panel_h;
            // Lyrics view without lyrics: the "When No Lyrics Show" pick; otherwise the view the "." cycle is on.
            int area_viz = m.force_viz >= 0 ? m.force_viz
                : video_missing             ? settings_.novideo_viz
                : settings_.element_lyrics  ? settings_.nolyrics_viz
                                            : settings_.lyric_viz; // (video_missing: "When No Video Shows", 3 = nothing)
            if (area_viz < 3 && !settings_.viz_usable(area_viz)) area_viz = 3; // nothing is switched on: an empty field
            if (area_viz == 4 && (!settings_.video_mode || audiobook_)) area_viz = 3; // (When No Lyrics Show = video: needs the Video mode)
            if (area_viz == 5 && !(settings_.use_milkdrop && milkdrop_usable())) area_viz = 3;
            if ((area_viz == 4 || area_viz == 5) && audiobook_ && settings_.book_force_note && book_field_has_note())
                area_viz = 3; // (Force Note: no picture under the note)   // (MilkDrop: needs it on and able to run)
            if (area_viz == 6 && !settings_.use_chladni) area_viz = 3;
            if (area_viz == 6 && !(book_pic_img && !chladni_win_on_) &&
                (chladni_win_on_ ||
                 (settings_.chladni.style == 1 && gfxs_.proto != GfxProto::None))) { // the figures as a picture: the same drawing as MilkDrop
                const bool wide = gfxs_.proto != GfxProto::None && m.pane_last;
                const int lpad = (wide && m.wall_w > 0) ? 0 : 1;
                const int fw = lyrics_w + (wide ? 1 : 0) - lpad;
                const int acol = 2 + disk_w + (show_disk ? sep_w : 2) + meta_w + m.wall_w + m.field_dx + lpad;
                std::vector<std::string> arows;
                video_ov_ref_.clear();
                trim_left_next_ = wide && m.wall_w > 0;
                const bool second = m.slot_override >= 0 ? m.slot_override == 1 : (cover_pic_img || book_pic_img);
                const bool ok = fw >= 8 && panel_h >= 3 && m.slot_override != 2 && chladni_draw(arows, fw, panel_h, acol, 1, second, 2, false, wide);
                trim_left_next_ = false;
                if (ok) {
                    for (int i = 0; i < panel_h && i < static_cast<int>(arows.size()); ++i)
                        lyric_rows[static_cast<size_t>(i)] = std::string(static_cast<size_t>(lpad), ' ') + arows[static_cast<size_t>(i)];
                    lyrics_wide = wide;
                    m.viz_drawn = true;
                    m.used_mask |= 1 << 6;
                    area_viz = -1;
                } else area_viz = 3;
            }
            if (area_viz == 4 || area_viz == 5) { // the video of the track / the MilkDrop visuals fill the field (no lyric line: there are no lyrics)
                const bool wide = gfxs_.proto != GfxProto::None && m.pane_last;
                const int lpad = (wide && m.wall_w > 0) ? 0 : 1;
                const int fw = lyrics_w + (wide ? 1 : 0) - lpad;
                const int acol = 2 + disk_w + (show_disk ? sep_w : 2) + meta_w + m.wall_w + m.field_dx + lpad;
                std::vector<std::string> arows;
                video_ov_ref_.clear();
                trim_left_next_ = wide && m.wall_w > 0;
                // the picture slot: the cover / book rules for the main pane; a further pane takes the first free one (none free: no picture)
                const bool second = m.slot_override >= 0 ? m.slot_override == 1 : (area_viz == 5 ? (cover_pic_img || book_pic_img) : cover_pic_img);
                const bool ok = fw >= 8 && panel_h >= 3 && m.slot_override != 2 &&
                    (area_viz == 5 ? milkdrop_field_rows(arows, fw, panel_h, acol, second, wide)
                                   : video_field_rows(arows, fw, panel_h, acol, second, elapsed, std::vector<std::string>(), wide));
                trim_left_next_ = false;
                if (ok) {
                    for (int i = 0; i < panel_h && i < static_cast<int>(arows.size()); ++i)
                        lyric_rows[static_cast<size_t>(i)] = std::string(static_cast<size_t>(lpad), ' ') + arows[static_cast<size_t>(i)];
                    lyrics_wide = wide;
                    if (area_viz == 5) md_in_field = true;
                    m.viz_drawn = true;
                    m.used_mask |= 1 << area_viz;
                    if (area_viz == 4 && m.secondary) video_away_since_ = {}; // (the video of this pane is in view: its decoder is not put to rest)
                    area_viz = -1; // (drawn)
                } else area_viz = 3;
            }
            if (area_viz == 1) {
                // XY scope: render() hands back exactly lyrics_w cells per
                // row (empty ones included), each with a braille pattern and
                // a 0..255 beam brightness. EVERY cell is emitted -- blanks
                // as a plain space -- so each row is exactly lyrics_w
                // columns wide; dropping the blanks (as an earlier version
                // did) made rows shorter than the panel, which pushed the
                // right border around and left stale cells on screen.
                // Colour = the VIZ gradient swept left -> right, dimmed by
                // the cell's brightness so the afterglow fades out.
                const OsciSet& os = settings_.osci();
                const int pal = os.palette;
                OscilloscopeVisualizer::Params osci_params = osci_scope_params(settings_, viz_dt_);
                bool as_image = false;
                const int sc_lead =
                    (m.wall_w > 0 && !m.secondary && lyrics_w > 8) ? 1 : 0; // (three panes: one blank column after the wall, as at the right border)
                const int sc_w = lyrics_w - sc_lead;
                m.viz_drawn = true;
                m.used_mask |= 1 << 1;
                if (settings_.osci_style == 1 && gfxs_.proto != GfxProto::None && lyrics_w > 0 && !book_pic_img && m.slot_override != 2) {
                    // image style: the terminal draws the picture; the cells stay blank here and the loop emits it
                    gfx_cell_pixels(settings_.cell_pixels, cell_w_, cell_h_);
                    const int cw0 = std::max(4, cell_w_), ch0 = std::max(8, cell_h_);
                    const int cwq = std::clamp(osci_detail_cap(settings_.image_detail, false) / lyrics_w, 4, cw0);
                    const bool second_pic = m.slot_override >= 0 ? m.slot_override == 1 : cover_pic_img;
                    GfxFrame& g = second_pic ? gfx2_ : gfx_; // (the album cover owns gfx_)
                    // Image resolution (SHIFT+o): render 1/scale of it; Kitty scales the picture up itself, Sixel repeats
                    // its pixels up to the real cell size (out_cw x out_ch). Less to render, encode and send per frame.
                    g.scale = std::clamp(settings_.image_scale, 1, 3);
                    g.out_cw = cw0;
                    g.out_ch = ch0;
                    // 1/scale of the real cell pixels, but never more than the width cap above (cwq)
                    const int cws = std::max(2, std::min(cwq, cw0 / g.scale));
                    const int chs = std::max(4, static_cast<int>(std::lround(static_cast<double>(cws) * ch0 / cw0)));
                    g.cols = sc_w;
                    g.rows = viz_rows_h;
                    g.w = sc_w * cws;
                    g.h = viz_rows_h * chs;
                    g.col = 2 + disk_w + (show_disk ? sep_w : 2) + meta_w + m.wall_w + m.field_dx + sc_lead;
                    g.row = 1;
                    g.plain = false;
                    g.direct = false;
                    g.opaque = false;
                    g.erase = false; // (the album cover's picture is a plain one)
                    g.id = second_pic ? 1 : 0;
                    g.grid.clear();
                    g.cut_w = 0;
                    g.crop = 0; // no grid on the main screen (the big overlay sets one on the same frame object)
                    scope_.render_image(g.w, g.h, osci_params, g.level, g.hue);
                    if (pal == 0) {
                        for (int y = 0; y < g.h; ++y)
                            for (int x = 0; x < g.w; ++x) g.hue[static_cast<size_t>(y) * g.w + x] = static_cast<uint8_t>(x * 255 / std::max(1, g.w - 1));
                    }
                    for (int h = 0; h < 256; ++h) {
                        int r = 255, gr = 255, b = 255;
                        osci_palette_rgb(settings_, pal, static_cast<float>(h) / 255.0f, r, gr, b);
                        g.pal[static_cast<size_t>(h)] = {static_cast<uint8_t>(r), static_cast<uint8_t>(gr), static_cast<uint8_t>(b)};
                    }
                    g.active = true;
                    g.fresh = gfxs_.due;
                    as_image = true;
                    // placeholder cells: the main loop writes them as spaces or (Sixel) skips them so the picture stays
                    for (int i = 0; i < panel_h; ++i) lyric_rows[i] = gfx_hole(lyrics_w);
                }
                if (!as_image) {
                    auto osci_cells = scope_.render(sc_w, viz_rows_h, osci_params);
                    for (int i = 0; i < static_cast<int>(osci_cells.size()) && i < panel_h; ++i) {
                        std::string colored(static_cast<size_t>(sc_lead), ' '), last_ansi;
                        for (int cell = 0; cell < sc_w; ++cell) {
                            const auto& c = osci_cells[i][cell];
                            if (c.braille == 0) {
                                colored += ' ';
                                continue;
                            }
                            const float t = sc_w > 1 ? static_cast<float>(cell) / static_cast<float>(sc_w - 1) : 0.0f;
                            // 8 brightness steps keeps the escape traffic small
                            const float lvl = std::round(c.level / 255.0f * 7.0f) / 7.0f;
                            const float k = 0.30f + 0.70f * lvl;
                            std::string ansi;
                            if (pal == 0)
                                ansi = osci_dim_ansi(vivid_gradient_ansi(settings_.visualizer_color, settings_.visualizer_color_end, t,
                                                                         settings_.vivid_of(settings_.scope_vivid)),
                                                     k);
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
                        lyric_rows[i] = colored + "\x1b[0m";
                    }
                }
            } else if (area_viz == 6) { // the figures in braille dots (a terminal without pictures, or the braille style)
                chladni_drawn_ = true;
                const double cdt = chladni_feed();
                const int pal = settings_.chladni.palette;
                const int sc_lead = (m.wall_w > 0 && !m.secondary && lyrics_w > 8) ? 1 : 0;
                const int sc_w = lyrics_w - sc_lead;
                m.viz_drawn = true;
                m.used_mask |= 1 << 6;
                auto cells = chladni_.render(std::max(1, sc_w), viz_rows_h, settings_.chladni, cdt);
                for (int i = 0; i < static_cast<int>(cells.size()) && i < panel_h; ++i) {
                    std::string colored(static_cast<size_t>(sc_lead), ' '), last_ansi;
                    for (int cell = 0; cell < sc_w; ++cell) {
                        const auto& c = cells[static_cast<size_t>(i)][static_cast<size_t>(cell)];
                        if (c.braille == 0) {
                            colored += ' ';
                            continue;
                        }
                        const float t = sc_w > 1 ? static_cast<float>(cell) / static_cast<float>(sc_w - 1) : 0.0f;
                        const float lvl = std::round(c.level / 255.0f * 7.0f) / 7.0f;
                        const float k = 0.30f + 0.70f * lvl;
                        std::string ansi;
                        if (pal == 0)
                            ansi = osci_dim_ansi(
                                vivid_gradient_ansi(settings_.visualizer_color, settings_.visualizer_color_end, t, settings_.vivid_of(settings_.scope_vivid)),
                                k);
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
                    lyric_rows[static_cast<size_t>(i)] = colored + "\x1b[0m";
                }
            } else if (area_viz == 2) {
                // Spectrogram (like Audacity's): braille, or a picture the terminal draws (tiles sent by the main loop)
                m.viz_drawn = true;
                m.used_mask |= 1 << 2;
                spectro_.used = true;
                spectro_gradient_from(settings_);
                spectro().update(settings_.spectro);
                if (settings_.spectro.style == 1 && gfxs_.proto != GfxProto::None) {
                    spectro_.area[0] = 1;
                    spectro_.area[1] = 2 + disk_w + (show_disk ? sep_w : 2) + meta_w + m.wall_w + m.field_dx;
                    spectro_.area[2] = lyrics_w;
                    spectro_.area[3] = viz_rows_h;
                    for (int i = 0; i < viz_rows_h && i < panel_h; ++i) lyric_rows[i] = gfx_hole(lyrics_w);
                } else {
                    // (three panes: one blank column between the wall and the picture, as at the right border)
                    const int lead = (m.wall_w > 0 && !m.secondary && lyrics_w > 8) ? 1 : 0;
                    auto rows = spectro().braille(settings_.spectro, lyrics_w - lead, viz_rows_h);
                    for (int i = 0; i < static_cast<int>(rows.size()) && i < panel_h; ++i)
                        lyric_rows[i] = std::string(static_cast<size_t>(lead), ' ') + rows[static_cast<size_t>(i)];
                }
            } else if (area_viz == 0) {
                // Pause Sphere: a paused track stops the sphere (it stands still, so Reduce Motion When Paused can calm the screen);
                // otherwise it goes on turning and the main loop keeps the full frame rate for it (sphere_turning_)
                m.viz_drawn = true;
                m.used_mask |= 1;
                const bool sphere_still = settings_.pause_sphere && !listening_ && has_track_ && player_.is_paused();
                const int lead = (m.wall_w > 0 && !m.secondary && lyrics_w > 8) ? 1 : 0; // (three panes: centred between the wall and the right border)
                auto sphere_rows = sphere_.render(lyrics_w - lead, viz_rows_h, bars, sphere_still ? 0.0 : viz_dt_);
                sphere_turning_ = !sphere_still;
                std::string sphere_ansi = gradient_ansi(settings_.visualizer_color, settings_.visualizer_color_end, 0.5f);
                for (int i = 0; i < static_cast<int>(sphere_rows.size()) && i < panel_h; ++i) {
                    lyric_rows[i] = std::string(static_cast<size_t>(lead), ' ') + sphere_ansi + pad_right(sphere_rows[i], lyrics_w - lead) + "\x1b[0m";
                }
            }
            if (show_caption) {
                const std::string border = ansi_for(settings_.border_color, false);
                std::string text = lyrics_status;
                if (display_width(text) > lyrics_w - 4) text = truncate_str(text, std::max(1, lyrics_w - 4));
                const std::string box = border + "[ \x1b[0m" + text + border + " ]\x1b[0m";
                const int bw = display_width(text) + 4;
                const int x = std::max(0, (lyrics_w - bw) / 2);
                const int row = panel_h - 1;
                lyric_rows[row] = overlay_cells(lyric_rows[row], x, box, bw, lyrics_w);
                const int area_col = 2 + disk_w + (show_disk ? sep_w : 2) + meta_w + m.wall_w + m.field_dx;
                // where it is on screen (0-based): the picture styles leave these cells free / write it again on top
                caption_rect_[0] = 1 + row;
                caption_rect_[1] = area_col + x;
                caption_rect_[2] = bw;
                caption_text_ = box;
            }
        } else if (show_caption) {
            int pad = std::max(0, (lyrics_w - display_width(lyrics_status)) / 2);
            lyric_rows[0] = pad_right(std::string(pad, ' ') + lyrics_status, lyrics_w);
        }
    } else {
        // Pane Style "three panes": the wall stands right at the field's left edge, so the text keeps one blank column from it (the same as at the right border)
        TranslitHold translit_hold(translit_held);
        const int full_w = lyrics_w;
        const bool inset = m.wall_w > 0 && !m.secondary && lyrics_w > 8;
        if (inset) {
            lyrics_w -= 1;
            lyric_rows.assign(panel_h, std::string(static_cast<size_t>(lyrics_w), ' '));
        }
        // SHIFT+2 (main_translit_key): the translation under every line that has one, on a line of its own, in ( ) -- it is shown with its lyric line
        std::vector<LyricLine> tr_lines; // (one per lyric line; an empty full_text = no translation)
        if (main_lyr_tr_ && !lines_orig.empty() && lines_orig.size() == lines_copy.size()) {
            const std::vector<VTr>& all = video_translations(lines_orig);
            if (!all.empty()) {
                const std::vector<std::string>& tr = all[static_cast<size_t>(std::clamp(vfull_tr_idx_, 0, static_cast<int>(all.size()) - 1))].lines;
                tr_lines.resize(lines_copy.size());
                for (size_t i = 0; i < lines_copy.size() && i < tr.size(); ++i) {
                    if (tr[i].empty() || tr[i] == lines_orig[i].full_text) continue;
                    tr_lines[i].start_time = lines_copy[i].start_time;
                    tr_lines[i].full_text = "(" + (translit_enabled() ? transliterate(tr[i]) : tr[i]) + ")";
                }
            }
        }
        const double lyric_t_tr = elapsed - lyrics_delay;
        auto with_translation = [&](size_t li, std::vector<std::string> rows) {
            if (li < tr_lines.size() && !tr_lines[li].full_text.empty())
                for (auto& r : render_lyric_line_wrapped(tr_lines[li], lyric_t_tr, lyrics_w, false, settings_)) rows.push_back(std::move(r));
            return rows;
        };
        const double lyric_t = elapsed - lyrics_delay; // the time the lyrics are looked up at
        int active = 0;
        for (size_t i = 0; i < lines_copy.size(); ++i) {
            if (lines_copy[i].start_time <= lyric_t) active = static_cast<int>(i);
            else break;
        }

        if (settings_.lyrics_animation == 4) {
            // Only active word: show nothing but whichever single word is
            // currently being sung, centered alone in the panel. Falls
            // back to the whole line if this song has no word-level sync
            // data at all (nothing finer to show).
            const LyricLine& al = lines_copy[active];
            std::string word = al.full_text;
            if (!al.words.empty()) {
                word = al.words.front().second;
                for (const auto& wt : al.words)
                    if (wt.first <= lyric_t) word = wt.second; // last one <= lyric_t
            }
            word = apply_font_map(word, settings_.font_map);
            int pad = std::max(0, (lyrics_w - display_width(word)) / 2);
            std::string line = std::string(pad, ' ') + word;
            std::string colored = ansi_for(settings_.active_word_color) + pad_right(truncate_str(line, lyrics_w), lyrics_w) + "\x1b[0m";
            lyric_rows[panel_h / 2] = colored;
        } else if (settings_.lyrics_animation == 3) {
            // Only active line: same per-word rendering as the default
            // view, just without the scrolling context lines around it.
            auto wrapped = with_translation(static_cast<size_t>(active), render_lyric_line_wrapped(lines_copy[active], lyric_t, lyrics_w, true, settings_));
            int start_row = std::max(0, (panel_h - static_cast<int>(wrapped.size())) / 2);
            for (size_t i = 0; i < wrapped.size() && start_row + static_cast<int>(i) < panel_h; ++i) { lyric_rows[start_row + i] = wrapped[i]; }
        } else {
            // Full (default) and Word-by-word/Letter-by-letter (which only
            // change render_lyric_line_wrapped's *content*, not this
            // scrolling layout) all share the same multi-line context view.
            //
            // Only wrap lines actually near the visible window — wrapping
            // the whole song every frame would be wasted work.
            int context = 6;
            int lo = std::max(0, active - context);
            int hi = std::min(static_cast<int>(lines_copy.size()) - 1, active + context);

            std::vector<std::string> flat_rows;
            int active_row_start = 0, active_row_count = 1;
            for (int li = lo; li <= hi; ++li) {
                auto wrapped = with_translation(static_cast<size_t>(li), render_lyric_line_wrapped(lines_copy[li], lyric_t, lyrics_w, li == active, settings_));
                if (li == active) {
                    active_row_start = static_cast<int>(flat_rows.size());
                    active_row_count = static_cast<int>(wrapped.size());
                }
                for (auto& r : wrapped) flat_rows.push_back(std::move(r));
            }

            int active_mid = active_row_start + active_row_count / 2;
            int start = active_mid - panel_h / 2;
            for (int row = 0; row < panel_h; ++row) {
                int idx = start + row;
                if (idx >= 0 && idx < static_cast<int>(flat_rows.size())) lyric_rows[row] = flat_rows[idx];
            }
        }
        if (inset) {
            lyrics_w = full_w;
            for (auto& r : lyric_rows) r.insert(0, " ");
        }
    }

    // Audio book: the note that is typed or shown takes the field's place (oscilloscope / spectrogram come back when it is put away).
    // (Force Note off: a note that is only shown does not take the place of MilkDrop -- its picture is a layer over the text, so the two cannot
    // share the field; the note being written always does, one cannot type blind.)
    if (!m.secondary && audiobook_ && lyrics_w >= 12 && book_field_has_note() && !(md_in_field && !settings_.book_force_note && !book_->note_edit)) {
        // (three panes: one blank column between the wall and the text, as the lyrics have it)
        const bool inset = m.wall_w > 0 && lyrics_w > 12;
        lyric_rows = book_note_field_rows(inset ? lyrics_w - 1 : lyrics_w, panel_h);
        if (inset)
            for (auto& r : lyric_rows) r.insert(0, " ");
    }
}

std::vector<std::string> App::build_metadata_panel(int total_width) const {
    if (!show_metadata_panel(total_width)) return {};
    MetaPanel mp;
    mp.total_width = total_width;
    MetaPanel& m = mp;
    [[maybe_unused]] auto& inner = m.inner;
    [[maybe_unused]] auto& book_extra = m.book_extra;
    [[maybe_unused]] auto& sep_w = m.sep_w;
    [[maybe_unused]] auto& panel_h = m.panel_h;
    [[maybe_unused]] auto& fixed_extra = m.fixed_extra;
    [[maybe_unused]] auto& avail = m.avail;
    [[maybe_unused]] auto& setup_avail = m.setup_avail;
    [[maybe_unused]] auto& meta_w = m.meta_w;
    [[maybe_unused]] auto& lyrics_w = m.lyrics_w;
    [[maybe_unused]] auto& disk_w = m.disk_w;
    [[maybe_unused]] auto& show_disk = m.show_disk;
    [[maybe_unused]] auto& show_viz = m.show_viz;
    [[maybe_unused]] auto& cover_pic_img = m.cover_pic_img;
    [[maybe_unused]] auto& book_pic_img = m.book_pic_img;
    [[maybe_unused]] auto& lyrics_wide = m.lyrics_wide;
    [[maybe_unused]] auto& lyrics_avail = m.lyrics_avail;
    [[maybe_unused]] auto& video_missing = m.video_missing;
    [[maybe_unused]] auto& sep = m.sep;
    [[maybe_unused]] auto& lyrics_status = m.lyrics_status;
    [[maybe_unused]] auto& disk_frame = m.disk_frame;
    [[maybe_unused]] auto& meta_rows = m.meta_rows;
    [[maybe_unused]] auto& lyric_rows = m.lyric_rows;
    [[maybe_unused]] auto& bars = m.bars;
    [[maybe_unused]] auto& lines_copy = m.lines_copy;
    [[maybe_unused]] auto& elapsed = m.elapsed;
    [[maybe_unused]] auto& lyrics_delay = m.lyrics_delay;
    inner = total_width - 4;
    // The audio book's picture sits in the disk's place; its field is one column wider on the left (the other fields move to the
    // right, the meta data field is a column shorter).
    book_extra = 0; // (the field was a column wider for a while; the picture keeps its place, the field is the disk's width again)
    sep = "  " + settings_.meta_separator + "  ";
    sep_w = display_width(sep);
    // too narrow for the disk beside a meta data column: the disk goes (then the oscilloscope / lyrics field, if even that does not fit)
    show_disk = settings_.element_disk && inner - disk_.width() - sep_w >= kMetaMinW;
    disk_w = show_disk ? disk_.width() : 0;
    panel_h = top_pane_height(total_width);
    m.disk_lead = (panel_h - disk_.height()) / 2;

    fixed_extra = show_disk ? sep_w : 2;

    avail = std::max(10, inner - disk_w - fixed_extra + book_extra); // (the extra column is taken from the meta data below)
    // The oscilloscope / lyrics field goes by the width the window has WITH the disk in place (not by what is left after the disk went
    // for lack of room), so that narrowing the window only ever takes things away: all three, no field, meta data alone.
    setup_avail = settings_.element_disk ? inner - disk_.width() - sep_w : inner - 2;
    show_viz = settings_.element_vizfield && setup_avail >= kMetaMinW + kVizMinW;
    meta_w = std::min(settings_.wide_spectrum ? std::max(42, avail / 2) : 42, std::max(kMetaMinW, avail - kVizMinW)); // (as top_layout() has it)
    meta_w = std::min(meta_w, avail);
    lyrics_w = std::max(0, avail - meta_w);
    if (!show_viz) {
        meta_w = avail;
        lyrics_w = 0;
    } // "Viz/Lyrics Field" off, or no room: the meta data take the field's place
    if (book_extra) meta_w = std::max(10, meta_w - book_extra);

    // Pane Style "three panes": the wall between the meta data and the field takes two columns of the field (a blank, then the wall)
    m.wall_w = 0;
    const int pstyle = std::clamp(settings_.top_pane_style, 0, panestyle::kStyles - 1);
    const bool split = panestyle::split(pstyle);
    if (split && pstyle != 4 && show_viz && lyrics_w - 2 >= kVizMinW) {
        m.wall_w = 2;
        lyrics_w -= 2;
    }
    // The ":  :" column can be switched off (Settings -> Classic Disk Border): the disk then sits in the middle of the space between
    // the left border and the meta data, which start where they always did.
    m.disk_pad = (show_disk && split)
        ? std::max(
              0, (sep_w - 4) / 2) // (three panes: the wall stands where the margins left and right of the disk are equal, with two blanks before the meta data)
        : (show_disk && !settings_.disk_border) ? std::max(0, (sep_w - 1) / 2)
                                                : 0;
    const int wall_gap = split && show_disk ? sep_w - m.disk_pad - 3 : 0; // (the blanks between the disk and its wall)
    const int wall1 = split && show_disk && wall_gap >= 1 ? 2 + m.disk_pad + disk_w + wall_gap : -1;
    const int wall2 = m.wall_w > 0 ? 2 + (show_disk ? disk_w + sep_w : 2) + meta_w + 1 : -1;
    // Multi-Viz: a field wide enough for it is a row of panes (the first draws what the field shows, the others the 2nd / 3rd Viz). A pane is at
    // least kMultiVizPaneMin columns wide; the 3rd pane goes first when the field is too narrow, then the 2nd.
    std::vector<int> mv_picks; // the visual codes of the further panes (settings: 1 sphere, 2 oscilloscope, 3 spectrogram, 4 video, 5 MilkDrop, 6 Chladni)
    int mv_main_w = lyrics_w;
    const bool mv_on = settings_.multiviz && show_viz && (has_track_ || listening_) && panel_h >= 4;
    if (mv_on) {
        for (const int pk : {settings_.mv_2, settings_.mv_3})
            if (pk >= 1 && pk <= 6) mv_picks.push_back(pk);
        while (!mv_picks.empty() && lyrics_w < (static_cast<int>(mv_picks.size()) + 1) * kMultiVizPaneMin + static_cast<int>(mv_picks.size()))
            mv_picks.pop_back();
        const int n = static_cast<int>(mv_picks.size()) + 1;
        const int cells = lyrics_w - (n - 1); // (one blank column between two panes)
        mv_main_w = n == 1 ? lyrics_w : cells / n + cells % n;
    }
    if (!mv_picks.empty()) {
        gfx_.active = false;
        gfx2_.active = false;
    } // (every call draws the panes anew: the pictures of an earlier call are not taken for this one's)
    meta_panel_disk(m);
    elapsed = has_track_ ? player_.poll_elapsed() : 0.0;
    fft_.set_fluidity(settings_.visualizer_fluidity);
    fft_.set_degradation_speed(settings_.visualizer_degradation_speed);
    fft_.set_viscosity(settings_.visualizer_viscosity);

    meta_panel_info(m);

    const int mv_pane_w = mv_picks.empty() ? 0 : (lyrics_w - static_cast<int>(mv_picks.size())) / (static_cast<int>(mv_picks.size()) + 1);
    const int field_w_all = lyrics_w;
    lyrics_w = mv_main_w;
    m.pane_last = mv_picks.empty();
    {
        const int mp = settings_.mv_main; // the first pane: 0 = the field as it is, else a fixed visual (when that cannot be drawn, the field as it is)
        const int code = mp >= 4 ? mp : mp - 1; // (area_viz codes)
        if (listening_) { // (the chosen visual, whatever the field showed before: no lyrics, no video)
            m.force_viz = listen_viz_;
            meta_panel_field(m);
        } else if (!mv_picks.empty() && mp >= 1 && mp <= 6) {
            MetaPanel keep = m;
            m.force_viz = code;
            meta_panel_field(m);
            if (!m.viz_drawn) {
                m = std::move(keep);
                meta_panel_field(m);
            }
        } else meta_panel_field(m);
    }
    std::vector<std::string> mv_extra(static_cast<size_t>(panel_h)); // the rows of the further panes (each with the blank column before it)
    for (size_t pi = 0; pi < mv_picks.size() && !m.lyric_rows.empty(); ++pi) {
        const bool last = pi + 1 == mv_picks.size();
        const int dx = lyrics_w + 1 + static_cast<int>(pi) * (mv_pane_w + 1); // columns right of the field's start
        const int pw = last ? field_w_all - dx : mv_pane_w;
        // the wanted visual, then the ones that can be drawn as text instead (a visual another pane shows is not drawn twice)
        int cand[4] = {mv_picks[pi] >= 4 ? mv_picks[pi] : mv_picks[pi] - 1, 1, 2, 0};
        bool done = false;
        for (int c : cand) {
            if ((m.used_mask & (1 << c)) || (c == 4 && listening_)) continue;
            MetaPanel pm = m;
            pm.secondary = true;
            pm.force_viz = c;
            pm.field_dx = m.wall_w + dx;
            pm.wall_w = 0;
            pm.lyrics_w = pw;
            pm.pane_last = last;
            pm.slot_override = !gfx_.active ? 0 : !gfx2_.active ? 1 : 2;
            pm.viz_drawn = false;
            // (field_dx counts from the left edge of the field, which lies right of the wall: the wall is added; this pane has no wall at its left)
            meta_panel_field(pm);
            if (!pm.viz_drawn) continue;
            m.used_mask = pm.used_mask;
            for (int row = 0; row < panel_h && row < static_cast<int>(pm.lyric_rows.size()); ++row)
                mv_extra[static_cast<size_t>(row)] += " " + pm.lyric_rows[static_cast<size_t>(row)];
            m.lyrics_wide = last ? pm.lyrics_wide : m.lyrics_wide;
            done = true;
            break;
        }
        if (!done)
            for (int row = 0; row < panel_h; ++row) mv_extra[static_cast<size_t>(row)] += " " + std::string(static_cast<size_t>(std::max(0, pw)), ' ');
        if (!last || !done) m.lyrics_wide = false;
    }
    lyrics_w = field_w_all;

    // --- assemble bordered block ---
    // NOTE: lyric_rows may contain ANSI color codes (word-highlighting),
    // so this assembles rows by direct concatenation of pre-padded pieces
    // rather than routing through box_line()/pad_right() — those count
    // UTF-8 codepoints for width, and ANSI escape bytes would be
    // miscounted as visible columns, throwing off alignment. Every piece
    // here (disk_frame/meta_rows/lyric_rows) is already padded to its own
    // exact width, so the concatenation is guaranteed to equal `inner`.
    std::vector<std::string> out;
    std::string border_ansi = ansi_for(settings_.border_color, false);
    std::string border_ansi_bottom = ansi_for(settings_.border_color_bottom, false);
    std::vector<int> walls;
    if (wall1 >= 0) walls.push_back(wall1);
    if (wall2 >= 0) walls.push_back(wall2);
    if (split) out.push_back(panestyle::row(panestyle::glyphs(settings_), pstyle, true, total_width, walls, border_ansi));
    else out.push_back(box_top("", total_width, border_ansi));

    std::string bar = border_ansi + settings_.box_vertical + "\x1b[0m";
    std::string sep_ansi = ansi_for(settings_.border_color, false) + sep + "\x1b[0m";
    for (int row = 0; row < panel_h; ++row) {
        std::string content = "";
        if (show_disk) {
            if (split) {
                content += std::string(static_cast<size_t>(m.disk_pad), ' ') + disk_frame[row];
                if (wall1 >= 0)
                    content += std::string(static_cast<size_t>(wall_gap), ' ') + panestyle::wall(panestyle::glyphs(settings_), pstyle, border_ansi) +
                        std::string(static_cast<size_t>(sep_w - m.disk_pad - wall_gap - 1), ' ');
                else content += std::string(static_cast<size_t>(std::max(0, sep_w - m.disk_pad)), ' ');
            } else if (settings_.disk_border) content += disk_frame[row] + sep_ansi;
            else
                content += std::string(static_cast<size_t>(m.disk_pad), ' ') + disk_frame[row] +
                    std::string(static_cast<size_t>(std::max(0, sep_w - m.disk_pad)), ' ');
        } else {
            content += "  ";
        }
        content += meta_rows[row];
        if (m.wall_w > 0) content += " " + panestyle::wall(panestyle::glyphs(settings_), pstyle, border_ansi);
        // lyrics_w is now always reserved (see the split above), and
        // lyric_rows is always fully padded to it -- whether that's
        // actual synced lyrics, a status caption, or just the sphere --
        // so this no longer needs to be conditional on element_lyrics.
        content += lyric_rows[row] + mv_extra[static_cast<size_t>(row)];
        out.push_back(bar + " " + content + (lyrics_wide ? "" : " ") + bar);
    }

    if (split) out.push_back(panestyle::row(panestyle::glyphs(settings_), pstyle, false, total_width, walls, border_ansi_bottom));
    else out.push_back(box_bottom(total_width, "", border_ansi_bottom));
    return out;
}

std::vector<std::string> App::build_progress_panel(int total_width) const {
    const int button_content_w = 9;
    const int button_total_w = button_content_w + 4; // "│ X │"
    int side_panel_w = settings_.element_dummy_buttons ? (button_total_w * 3) : 38;
    // too narrow for the buttons / the volume bar beside the progress bar: they go, the bar takes the whole width
    const bool has_side = total_width >= 24 + side_panel_w;
    const bool buttons = settings_.element_dummy_buttons && has_side;
    if (!has_side) side_panel_w = 0;
    int main_total_w = has_side ? std::max(24, total_width - side_panel_w) : std::max(8, total_width);
    int wave_w = main_total_w - 4;

    double elapsed = has_track_ ? player_.poll_elapsed() : 0.0;
    int active_cols = (total_sec_ > 0) ? static_cast<int>((elapsed / static_cast<double>(total_sec_)) * wave_w) : 0;
    active_cols = std::clamp(active_cols, 0, wave_w);

    int reveal_cols = wave_w;
    if (waveform_.ready) {
        double reveal_sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - waveform_.reveal_start).count();
        if (reveal_sec < 0.7) { reveal_cols = static_cast<int>((reveal_sec / 0.7) * wave_w); }
    } else {
        reveal_cols = 0;
    }

    std::string color_played = ansi_for(settings_.progress_played_color);
    std::string color_unplayed = ansi_for(settings_.progress_remaining_color);
    const std::string wave_played = vivid_colour_ansi(settings_.progress_played_color, settings_.wave_vivid, true, kWaveGlowGain),
                      wave_unplayed = vivid_colour_ansi(
                          settings_.progress_remaining_color, settings_.wave_vivid, true,
                          kWaveGlowGain); // (Waveform Vividness: the waveform only; the volume bar and the plain bar use the colours as they are)
    std::string color_reset = "\x1b[0m";

    std::string top_wave, mid_wave, bot_wave;
    std::vector<int> waveform_levels;
    if (!waveform_.envelope.empty()) {
        waveform_levels = WaveformQuantizer::resample_for_ui(waveform_.envelope, wave_w);
    } else {
        waveform_levels.assign(wave_w, 0);
    }

    for (int i = 0; i < wave_w; ++i) {
        bool revealed = i < reveal_cols;
        int level = (revealed && i < static_cast<int>(waveform_levels.size())) ? waveform_levels[i] : 0;
        BrailleColumn col = WaveformQuantizer::get_column(level);
        if (i == 0) {
            const std::string& c = (i < active_cols) ? wave_played : wave_unplayed;
            top_wave += c;
            mid_wave += c;
            bot_wave += c;
        } else if (i == active_cols) {
            top_wave += wave_unplayed;
            mid_wave += wave_unplayed;
            bot_wave += wave_unplayed;
        }
        top_wave += col.top;
        mid_wave += col.mid;
        bot_wave += col.bot;
    }
    top_wave += color_reset;
    mid_wave += color_reset;
    bot_wave += color_reset;

    // Generic fallback bar for when the waveform element is switched
    // off: a plain "[#####-------]" fill on the middle row, blank above and below it. top_wave and
    // mid_wave are drawn only when the waveform is on, so turning it off clears the whole band, not
    // just the bottom row.
    std::string generic_blank(wave_w, ' ');
    std::string generic_bar;
    if (!settings_.element_waveform) {
        int inner_w = std::max(0, wave_w - 2); // account for the '[' and ']'
        int filled = (total_sec_ > 0) ? static_cast<int>((elapsed / static_cast<double>(total_sec_)) * inner_w) : 0;
        filled = std::clamp(filled, 0, inner_w);
        generic_bar = "[" + color_played + std::string(filled, '#') + color_reset + color_unplayed + std::string(inner_w - filled, '-') + color_reset + "]";
    }

    std::string border_ansi = ansi_for(settings_.border_color, false);
    std::string border_ansi_bottom = ansi_for(settings_.border_color_bottom, false);
    // Buttons (<<< PLAY >>>) and the volume bar now match the border
    // color rather than the separate (and, for these two elements,
    // effectively unused/inert) button_color field.
    std::string button_ansi = border_ansi;

    auto button_mid = [&](const std::string& text, const std::string& text_ansi = std::string()) {
        std::string centered = (text_ansi.empty() ? button_ansi : text_ansi) + center_pad(text, button_content_w) + "\x1b[0m";
        std::string bar = border_ansi + settings_.box_vertical + "\x1b[0m";
        return bar + " " + centered + " " + bar;
    };
    std::string play_label = (has_track_ && player_.is_paused()) ? "PLAY" : (has_track_ ? "PAUSE" : "PLAY");

    // While seeking (the arrow keys) the << or >> label takes the BORDER_COLOR BOTTOM colour for a moment.
    std::string seek_back_text = border_ansi, seek_fwd_text = border_ansi;
    if (std::chrono::steady_clock::now() < seek_flash_until_) {
        if (seek_flash_dir_ < 0) seek_back_text = border_ansi_bottom;
        else seek_fwd_text = border_ansi_bottom;
    }

    std::vector<std::string> out;
    if (buttons) {
        out.push_back(box_top("PROGRESS BAR", main_total_w, border_ansi) + box_top("", button_total_w, border_ansi) + box_top("", button_total_w, border_ansi) +
                      box_top("", button_total_w, border_ansi));
    } else {
        out.push_back(box_top("PROGRESS BAR", main_total_w, border_ansi));
    }

    std::string row1_content = settings_.element_waveform ? top_wave : generic_blank;
    std::string row2_content = settings_.element_waveform ? mid_wave : generic_bar;
    std::string row3_content = settings_.element_waveform ? bot_wave : generic_blank;

    std::string bar = border_ansi + settings_.box_vertical + "\x1b[0m";
    if (buttons) {
        out.push_back(bar + " " + row1_content + " " + bar + button_mid("<<<", seek_back_text) + button_mid(play_label) + button_mid(">>>", seek_fwd_text));
        out.push_back(bar + " " + row2_content + " " + bar + box_bottom(button_total_w, "", border_ansi_bottom) +
                      box_bottom(button_total_w, "", border_ansi_bottom) + box_bottom(button_total_w, "", border_ansi_bottom));
    } else {
        out.push_back(bar + " " + row1_content + " " + bar);
        out.push_back(bar + " " + row2_content + " " + bar);
    }

    int vol = player_.volume();
    int side_w = total_width - main_total_w;
    // The volume line "VOLUME:[bar] 100%" (the braille looks have no brackets, their bar is two cells longer): its length is that of the line at 100 %,
    // whatever the volume is -- the title and the bar stay where they are and only the number ends one column further right at 100 %. With the
    // AutoSave indicator on, the first column of the side panel is left for its glyph.
    const int lead = settings_.autosave_enabled ? 1 : 0;
    const VolBarLook vlook = volume_bar_look(settings_.volume_indicator, std::min(38, std::max(side_w - lead, 20)));
    const int vcells = vlook.cells;
    int vol_hashes = (vol * vcells) / 100;
    // "#" (filled) matches the waveform's played color, "-" (empty)
    // matches its unplayed/remaining color -- color_played/color_unplayed
    // are already computed above from progress_played_color/
    // progress_remaining_color for the waveform itself, reused here so
    // the volume bar visually reads as the same kind of fill. The
    // "VOLUME:" label and brackets use the border color, same
    // as the buttons above.
    // The filled part is drawn with the Volume Indicator of the GENERAL tab ("#", "⠶", "⣿" or the "⡾⣽" row); every
    // position is one column wide whatever the look, so the width math below is the same for all of them.
    // angle_: the disk's angle, so "disk" follows it
    std::string vol_fill_colored;
    if (settings_.volume_gradient) { // "gradient": every position takes its colour from the VIZ gradient, left to right, as the oscilloscope does
        const auto cells = volume_bar_cells(settings_.volume_indicator, vol_hashes, angle_, vcells);
        for (size_t i = 0; i < cells.size(); ++i)
            vol_fill_colored += vivid_gradient_ansi(settings_.visualizer_color, settings_.visualizer_color_end, static_cast<float>(i) / (vcells - 1),
                                                    settings_.vivid_of(settings_.volume_vivid)) +
                cells[i];
    } else {
        vol_fill_colored = color_played + volume_bar_fill(settings_.volume_indicator, vol_hashes, angle_, vcells);
    }
    std::string vol_bar_colored = vol_fill_colored + "\x1b[0m" + color_unplayed + std::string(vcells - vol_hashes, '-') + "\x1b[0m";
    const std::string vol_pct = " " + std::to_string(vol) + "%";
    std::string vol_tail = border_ansi + "\x1b[1mVOLUME\x1b[22m" + (vlook.brackets ? ":[" : ":") + "\x1b[0m" + vol_bar_colored +
        (vlook.brackets ? border_ansi + "]" + "\x1b[0m" : std::string()) + vol_pct;
    if (!has_side) vol_tail.clear();
    // pad_left counts raw bytes, so it can't be used once vol_tail carries
    // ANSI bytes -- pad by the *visible* width instead.
    const int visible_w = 7 + (vlook.brackets ? 2 : 0) + vcells + display_width(vol_pct);
    // the same room in front of the title at every volume; what the number does not use of its 4 columns (" 85%") is blank behind it
    vol_tail = std::string(static_cast<size_t>(lead), ' ') + vol_tail;
    if (lead == 1) {
        const std::string glyph = autosave_indicator_glyph();
        if (!glyph.empty()) vol_tail = glyph + vol_tail.substr(1);
    }
    vol_tail += std::string(static_cast<size_t>(std::max(0, side_w - lead - visible_w)), ' ');
    if (!has_side) vol_tail.clear();

    std::string time_plain = "[ " + fmt_mmss(elapsed) + " ]" + settings_.box_horizontal + "[ " + fmt_mmss(static_cast<double>(total_sec_)) + " ]";
    // Manual box-bottom construction (rather than the shared box_bottom()
    // helper) so the timestamp text can carry its own color: box_bottom()
    // measures/pads the footer as plain text, and embedding ANSI bytes
    // into that path would get miscounted as visible columns.
    std::string ts_ansi = ansi_for(settings_.progress_timestamp_color.empty() ? settings_.border_color : settings_.progress_timestamp_color, false);
    std::string time_colored = ts_ansi + time_plain + "\x1b[0m";
    std::string prefix_plain = settings_.box_lower_left + settings_.box_horizontal + " " + time_plain + " ";
    int used = display_width(prefix_plain);
    int dashes_n = std::max(0, main_total_w - used - 1);
    std::string bottom_line = border_ansi_bottom + settings_.box_lower_left + settings_.box_horizontal + " " + time_colored + " " +
        border_ansi_bottom; // re-apply the border color -- time_colored's own reset above would otherwise leave the rest of this line uncolored.
    // Straight in front of the dashes: the smooth gradient only recolours a border escape that a border glyph follows
    for (int i = 0; i < dashes_n; ++i) bottom_line += settings_.box_horizontal;
    bottom_line += settings_.box_lower_right;
    bottom_line += "\x1b[0m";
    // This row is only main_total_w wide, but the row above it runs the
    // full width (volume bar occupies the right-hand side). Frames are
    // drawn without a screen clear (cursor-home only), so any cell this
    // row does not write keeps whatever was there before -- e.g. the edge
    // of a floating panel (Retry Lyrics / Bulk Add / Clear Queue) that was
    // stamped over it, which then stayed on screen under the volume bar
    // after the panel closed. Pad to the full width so it is overwritten.
    if (side_w > 0) bottom_line += std::string(side_w, ' ');
    out.push_back(bar + " " + row3_content + " " + bar + vol_tail);
    out.push_back(bottom_line);
    return out;
}
std::vector<std::string> App::build_search_bar(int total_width) const {
    std::string label = (list_source_ == ListSource::Online) ? "SEARCH ONLINE"
        : (list_source_ == ListSource::Playlist)             ? "SEARCH PLAYLISTS"
        : (list_source_ == ListSource::Folder)               ? (audiobook_ ? "SEARCH BOOKS" : "SEARCH FOLDERS")
                                                             : "SEARCH LOCAL";
    if (list_source_ == ListSource::Local) { // "/r:" and "/a:" narrow the search to artists / albums
        std::string rest;
        const int scope = local_query_scope(mode_ == Mode::Search ? search_.buffer : last_local_query_, rest);
        if (scope == 1) label = "SEARCH ARTISTS";
        else if (scope == 2) label = "SEARCH ALBUMS";
    }

    if (cs_in_search()) { // "/cs:" -- the search of the scripts: the matches scroll in the border, ENTER opens them in the script overlay
        label = "SEARCH SCRIPTS";
        std::string m;
        for (int i : cliov_->shown) m += (m.empty() ? "" : ", ") + cliov_->names[static_cast<size_t>(i)];
        m = std::to_string(cliov_->shown.size()) + (m.empty() ? " matches" : ": " + m);
        const int room = total_width - 5 - 5 - display_width(label) - 6;
        if (room > 6) {
            std::string t = marquee_or_truncate(m, room, static_cast<int>(cliov_->shown.size()) * 1000 + static_cast<int>(search_.buffer.size()), cli_marq_idx_,
                                                cli_marq_since_);
            while (!t.empty() && t.back() == ' ') t.pop_back();
            label += "  " + t;
        }
    }
    if (cli_in_search()) { // "/c:" -- the command line; the reply of the last command sits in the border
        label = "COMMAND LINE";
        if (!cli_reply_.empty()) { // a long reply (status ...) scrolls like a long title in the list
            const int room = total_width - 5 - 5 - display_width(label) - 6;
            if (room > 6) {
                std::string m = marquee_or_truncate(cli_reply_, room, cli_reply_serial_, cli_marq_idx_, cli_marq_since_);
                while (!m.empty() && m.back() == ' ') m.pop_back();
                label += "  " + m;
            }
        }
    }
    {
        const std::string sl = sleep_->label(std::chrono::steady_clock::now());
        if (!sl.empty()) label += "  [" + sl + "]";
    }
    // The online resolve/download step (YouTube, SoundCloud, Bandcamp) shows its live note here, in the search box's
    // top border, instead of on an extra row under the list: that row made the frame one line taller than the
    // terminal for a moment, which scrolled the whole UI.
    if (load_in_progress_.load() && load_stage_.load() == 1) {
        double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - load_started_at_).count();
        const std::string t = std::to_string(static_cast<int>(secs)) + "s)";
        const int room = total_width - 5 - 5; // search box width minus its corners and label padding
        for (const std::string& note : {"  resolving/downloading... (" + t, "  downloading... (" + t, "  (" + t}) {
            if (display_width(label + note) <= room) {
                label += note;
                break;
            }
        }
    }

    std::string content;
    if (mode_ == Mode::Search) {
        content.clear(); // caret/selection box built lower down
    } else if (list_source_ == ListSource::Online) {
        content = std::string(last_online_source_ == 1 ? "/sc:" : last_online_source_ == 2 ? "/b:" : "/y:") + last_online_query_;
    } else if (list_source_ == ListSource::Playlist) {
        content = "/p:" + last_playlist_query_;
    } else if (list_source_ == ListSource::Folder) {
        content = (audiobook_ ? "/" : "/f:") + last_folder_query_;
    } else {
        std::string rest;
        const int scope = local_query_scope(last_local_query_, rest);
        content = scope ? "/" + std::string(1, scope == 1 ? 'r' : 'a') + ":" + rest
            : (last_local_query_.size() >= 2 && ascii_lower_str(last_local_query_.substr(0, 2)) == "v:") ? "/" + last_local_query_
                                                                                                         : "/l:" + last_local_query_;
    }

    std::string border_ansi = ansi_for(settings_.border_color, false);
    std::string border_ansi_bottom = ansi_for(settings_.border_color_bottom, false);
    std::vector<std::string> out;
    // The play-mode box: 3 cells wide (" S "), 4 for shuffle queue (" SQ "), and for 2.5 s after a change it GROWS to spell the mode out
    // ("Shuffle Library List  S"), in the border colour.
    int mode_w = play_mode_box_w();
    std::string mode_inner = play_mode_cell();
    {
        const std::string label_plain = audiobook_ ? std::string() : play_mode_flash_text();
        if (!label_plain.empty()) {
            std::string cell_txt = play_mode_cell();
            while (!cell_txt.empty() && cell_txt.back() == ' ') cell_txt.pop_back();
            while (!cell_txt.empty() && cell_txt.front() == ' ') cell_txt.erase(0, 1);
            const int w = display_width(label_plain) + 2 + static_cast<int>(cell_txt.size()) + 2 + 2; // borders, padding, label, two spaces, letter(s)
            if (total_width - w >= 24) {
                mode_w = w;
                mode_inner = " " + label_plain + "  " + cell_txt + " ";
            }
        }
    }
    int search_w = total_width - mode_w;
    // Audio book player: a small box with the playback speed sits left of the play-mode box ("1.0x", "1.25x" ...); it is as wide
    // as its text, and the search box gives up those columns.
    const std::string speed_txt = audiobook_ ? speed_label(settings_.book_speed) : std::string();
    const int speed_w = speed_txt.empty() ? 0 : static_cast<int>(speed_txt.size()) + 4; // "│ 1.25x │"
    if (speed_w > 0 && search_w - speed_w >= 20) search_w -= speed_w;
    const bool speed_box = speed_w > 0 && search_w + speed_w + mode_w <= total_width;
    std::string dash;
    for (int i = 0; i < speed_w - 2; ++i) dash += settings_.box_horizontal;
    std::string mode_dash;
    for (int i = 0; i < mode_w - 2; ++i) mode_dash += settings_.box_horizontal;
    const std::string letter_top = settings_.box_upper_left + mode_dash + settings_.box_upper_right;
    const std::string letter_bottom = settings_.box_lower_left + mode_dash + settings_.box_lower_right;
    if (mode_ == Mode::Search) label += focus_indicator(settings_, border_ansi); // the search box has the keys
    const bool search_focused = mode_ == Mode::Search;
    std::string search_top = box_top(label, search_w, border_ansi);
    if (search_focused) highlight_focus(search_top);
    out.push_back(search_top + (speed_box ? border_ansi + settings_.box_upper_left + dash + settings_.box_upper_right : std::string()) + border_ansi +
                  letter_top + "\x1b[0m");
    // Play-mode indicator: L=list, R=repeat, S=shuffle, Q=queue then stop,
    // O=stop -- one letter for whichever of the five settings_.play_mode
    // states is active, cycled with a single "m" press
    // (HKeyCyclePlayMode) rather than a separate toggle per mode.
    std::string bar = border_ansi + settings_.box_vertical + "\x1b[0m";
    std::string line;
    if (mode_ == Mode::Search) {
        // Caret + selection + block cursor. This one row cannot go through
        // box_line(): that pads with display_width(), which counts the
        // reverse-video escapes of a marked range as columns, so every
        // highlighted character would over-pad the line -- pad against
        // paint_edit_field column count instead (it returns exactly what
        // those escapes are worth).
        const int inner = std::max(1, search_w - 4); // box_line inner width
        const std::string idle = search_idle_sgr(settings_);
        const bool typed = !search_.buffer.empty();
        EditPaint p = paint_edit_field(search_.buffer, edit_caret_, edit_anchor_, inner - 1, typed ? search_sgr(settings_) : idle, true);
        std::string body = "/" + search_run(settings_, p.s, typed);
        const int fill = std::max(0, inner - (1 + p.cols));
        std::string pad(static_cast<size_t>(fill), ' ');
        line = bar + " " + idle + body + pad + "\x1b[0m " + bar;
    } else {
        const int inner = std::max(0, search_w - 4);
        // "/l:" etc. stay idle; only the query behind it is highlighted.
        const std::string shown = truncate_str(content, inner);
        const size_t colon = shown.find(':');
        const std::string pre = colon == std::string::npos ? shown : shown.substr(0, colon + 1);
        const std::string qry = shown.substr(pre.size());
        const int fill = std::max(0, inner - display_width(shown));
        line = bar + " " + search_idle_sgr(settings_) + pre + search_run(settings_, qry, !qry.empty()) + std::string(static_cast<size_t>(fill), ' ') +
            "\x1b[0m " + bar;
    }
    if (search_focused) highlight_focus(line);
    const std::string speed_cell =
        speed_box ? border_ansi + settings_.box_vertical + "\x1b[0m " + speed_txt + " " + border_ansi + settings_.box_vertical + "\x1b[0m" : std::string();
    out.push_back(line + speed_cell + border_ansi + settings_.box_vertical + mode_inner + border_ansi + settings_.box_vertical + "\x1b[0m");
    std::string search_bottom = box_bottom(search_w, "", border_ansi_bottom);
    if (search_focused) highlight_focus(search_bottom);
    out.push_back(search_bottom + (speed_box ? border_ansi_bottom + settings_.box_lower_left + dash + settings_.box_lower_right : std::string()) +
                  border_ansi_bottom + letter_bottom + "\x1b[0m");
    return out;
}

// "LOCAL AUDIO FILES (sort: ..., folder: <name> [c] clear)". A long folder name would run past the pane's top border
// and break the frame, so the text inside the () is shortened with "..." until the whole title fits.
std::string App::local_pane_label(int total_width) const {
    const std::string head = "LOCAL AUDIO FILES (" + local_sort_label();
    if (folder_filter_.empty()) return head + ")";
    const int room = total_width - 5; // the title sits between "╭─ " and " ──╮"
    const std::string name = path_utf8(path_from_utf8(folder_filter_).filename());
    const std::string pre = ", folder: ", post = " [c] clear)";
    int avail = room - display_width(head) - display_width(pre) - display_width(post);
    if (avail >= 4) return head + pre + truncate_str(name, avail) + post;
    // very narrow pane: drop the "[c] clear" hint first, then the folder name itself
    const std::string post2 = ")";
    avail = room - display_width(head) - display_width(pre) - display_width(post2);
    if (avail >= 4) return head + pre + truncate_str(name, avail) + post2;
    std::string tiny = head + ")";
    return display_width(tiny) <= room ? tiny : truncate_str(tiny, std::max(1, room));
}

// "/c:" shows the lines typed so far and their replies (the newest at the bottom, like a terminal; the console [t] keeps the whole
// history); "/cs:" lists the scripts that match the search with their first command. Both take the place of the local list while the
// search bar is a command line, and the list comes back with ESC.
std::vector<std::string> App::build_cli_list_panel(int total_width, int height) const {
    const bool scripts = cs_in_search();
    const int inner = total_width - 4;
    const std::string border_ansi = ansi_for(settings_.border_color, false);
    const std::string border_ansi_bottom = ansi_for(settings_.border_color_bottom, false);
    const std::string bar = border_ansi + settings_.box_vertical + "\x1b[0m";
    const std::string list_ansi = ansi_for(settings_.list_color, false) + bg_ansi_for(settings_.list_inactive_bg_color);
    const std::string cmd_ansi = ansi_for(settings_.list_playing_color) + bg_ansi_for(settings_.list_playing_bg_color);
    std::vector<std::pair<std::string, int>> lines; // text, kind: 0 reply, 1 typed line, 2 error, 3 hint
    std::string footer;
    if (scripts) {
        for (int i : cliov_->shown) {
            const size_t k = static_cast<size_t>(i);
            std::string first;
            if (k < cliov_->texts.size()) {
                std::istringstream in(cliov_->texts[k]);
                for (std::string l; std::getline(in, l);) {
                    l = cli::trim(l);
                    if (!l.empty() && l[0] != '#') {
                        first = l;
                        break;
                    }
                }
            }
            lines.push_back({cliov_->names[k] + (first.empty() ? std::string() : "   " + first), 0});
        }
        if (lines.empty()) lines.push_back({"no script matches (ENTER opens the script overlay: [n] makes a new one)", 3});
        footer = std::to_string(cliov_->shown.size()) + (cliov_->shown.size() == 1 ? " script" : " scripts");
    } else {
        for (const std::string& l : cli_out_) {
            const int kind = l.compare(0, 2, "> ") == 0 ? 1 : l.find("error:") != std::string::npos ? 2 : 0;
            const std::vector<std::string> w = wrap_lines(l, std::max(8, inner), 12);
            for (size_t i = 0; i < w.size(); ++i) lines.push_back({(i && kind != 1 ? "    " : "") + w[i], kind});
        }
        if (lines.empty()) {
            lines.push_back({"type a command: help | status | play <words> | queue <words> | volume 40 | in 45m pause", 3});
            lines.push_back({"[ENTER] runs it, [UP]/[DOWN] earlier lines, [CTRL+RIGHT] completes, [ESC] leaves", 3});
        }
        footer = "SHIFT+↑↓ scroll";
    }
    std::vector<std::string> out;
    out.push_back(box_top(scripts ? "SCRIPTS" : "COMMAND HISTORY / OUTPUT", total_width, border_ansi));
    // the command history is bottom-aligned (the newest line is at the bottom); the scripts start at the top
    const int n = static_cast<int>(lines.size());
    if (!scripts) cli_up_ = std::clamp(cli_up_, 0, std::max(0, n - height)); // (SHIFT+UP / DOWN: scrolled back from the newest line)
    const int first = scripts ? 0 : std::max(0, n - height - cli_up_);
    if (!scripts && cli_up_ > 0) footer = "scrolled up " + std::to_string(cli_up_) + " | SHIFT+DOWN newer";
    for (int row = 0; row < height; ++row) {
        const int idx = first + row - (scripts || n >= height ? 0 : height - n);
        std::string content;
        std::string ansi = list_ansi;
        if (idx >= 0 && idx < n) {
            content = apply_font_map(lines[static_cast<size_t>(idx)].first, settings_.font_map);
            const int kind = lines[static_cast<size_t>(idx)].second;
            ansi = kind == 1 ? cmd_ansi : kind == 2 ? std::string("\x1b[31m") : kind == 3 ? ansi_for(settings_.list_color, false) + "\x1b[2m" : list_ansi;
        }
        const std::string padded = pad_right(truncate_str(content, inner), inner);
        out.push_back(bar + " " + ansi + padded + "\x1b[0m " + bar);
    }
    out.push_back(box_bottom(total_width, footer, border_ansi_bottom));
    return out;
}

std::vector<std::string> App::build_list_panel(int total_width, int height) const {
    if (cli_in_search() || cs_in_search()) return build_cli_list_panel(total_width, height);
    bool online = (list_source_ == ListSource::Online);
    bool playlists_mode = (list_source_ == ListSource::Playlist);
    bool folders_mode = (list_source_ == ListSource::Folder);
    std::string label = online ? "ONLINE RESULTS"
        : playlists_mode       ? "SAVED PLAYLISTS (Enter: queue all)"
        : folders_mode         ? (audiobook_ ? "AUDIO BOOKS (Enter: open the book)" : "LOCAL AUDIO FOLDERS (Enter: open folder)")
                               : local_pane_label(total_width - 2); // 2 columns stay free for the focus indicator
    size_t total = online ? online_view_.size() : playlists_mode ? playlist_->view.size() : folders_mode ? folder_view_.size() : local_view_.size();
    int inner = total_width - 4;
    std::string border_ansi = ansi_for(settings_.border_color, false);
    std::string border_ansi_bottom = ansi_for(settings_.border_color_bottom, false);

    std::vector<std::string> out;
    // The list has the keys unless the search box is being typed into or the queue was focused (TAB).
    if (!qst_.focus && mode_ != Mode::Search) label += focus_indicator(settings_, border_ansi);
    out.push_back(box_top(label, total_width, border_ansi));

    const int idx_w = index_width(total); // 3 columns; a fourth only for a list of 1000 or more
    for (int row = 0; row < height; ++row) {
        int idx = scroll_ + row;
        std::string content;
        if (idx < static_cast<int>(total)) {
            if (online) {
                const auto& r = online_view_[idx];
                const int uploader_w = 18;
                const int dur_w = 5; // mm:ss, the same column width as the local list (--:-- when unknown)
                int title_w = std::max(5, inner - idx_w - 2 - 2 - uploader_w - 2 - dur_w);
                std::string t_idx = apply_font_map(std::to_string(idx + 1), settings_.font_map);
                const int dls =
                    download_state(r); // (+ : a file of it is at hand -- nothing is downloaded when it plays, ~ : downloaded before, the file is gone)
                std::string t_title = apply_font_map((dls == 1 ? "+ " : dls == 2 ? "~ " : "") + r.title, settings_.font_map);
                std::string t_uploader = apply_font_map(r.uploader, settings_.font_map);
                std::string t_dur = apply_font_map(fmt_mmss(r.duration_sec), settings_.font_map);
                content = pad_right(t_idx, idx_w) + settings_.list_separator + " " + pad_right(truncate_str(t_title, title_w), title_w) +
                    settings_.list_separator + " " + pad_right(truncate_str(t_uploader, uploader_w), uploader_w) + settings_.list_separator + " " + t_dur;
            } else if (playlists_mode) {
                const auto& p = playlist_->view[idx];
                const int count_w = 10;
                int name_w = std::max(5, inner - idx_w - 2 - 2 - count_w);
                std::string t_idx = apply_font_map(std::to_string(idx + 1), settings_.font_map);
                std::string t_name = apply_font_map(p.name, settings_.font_map);
                std::string t_count = std::to_string(p.track_count) + (p.track_count == 1 ? " track" : " tracks");
                content = pad_right(t_idx, idx_w) + settings_.list_separator + " " + pad_right(truncate_str(t_name, name_w), name_w) +
                    settings_.list_separator + " " + pad_right(t_count, count_w);
            } else if (folders_mode) {
                const auto& f = folder_view_[idx];
                const int parent_w = 16;
                const int count_w = 10;
                int name_w = std::max(5, inner - idx_w - 2 - 2 - parent_w - 2 - count_w);
                std::string t_idx = apply_font_map(std::to_string(idx + 1), settings_.font_map);
                std::string t_name = apply_font_map(f.name, settings_.font_map);
                std::string t_parent = apply_font_map(f.parent, settings_.font_map);
                std::string t_count = std::to_string(f.track_count) +
                    (audiobook_ ? (f.track_count == 1 ? " chapter" : " chapters") : (f.track_count == 1 ? " track" : " tracks"));
                if (audiobook_ && f.up) {
                    t_name = "\u2190 ..";
                    t_count.clear();
                } else if (audiobook_ && f.container) {
                    t_name = "\u25b8 " + t_name;
                    t_count = std::to_string(f.sub_count) + (f.sub_count == 1 ? " book" : " books");
                } // a folder you walk into
                content = pad_right(t_idx, idx_w) + settings_.list_separator + " " +
                    (idx == selected_ ? marquee_or_truncate(t_name, name_w, idx + 1000000, marquee_.row_idx,
                                                            marquee_.since) // (the hovered folder / book scrolls when too long)
                                      : pad_right(truncate_str(t_name, name_w), name_w)) +
                    settings_.list_separator + " " + pad_right(truncate_str(t_parent, parent_w), parent_w) + settings_.list_separator + " " +
                    pad_right(t_count, count_w);
            } else {
                const auto& t = local_view_[idx];
                const int artist_w = artist_col_w(inner, 16, 28, 64); // (16 in a pane of a normal window, more with the width of a wide screen)
                const int dur_w = 5;
                int title_w = std::max(5, inner - idx_w - 2 - 2 - artist_w - 2 - dur_w);
                double dur = -1;
                // The artist comes from the file's own tag (probed lazily for visible rows, the same tag the
                // metadata panel shows). The parent-folder name is used only until the tag has been read.
                std::string artist = t.folder_artist;
                {
                    std::lock_guard<std::mutex> lk(row_meta_mutex_);
                    auto it = row_meta_cache_.find(path_utf8(t.path));
                    if (it != row_meta_cache_.end()) {
                        dur = it->second.duration_sec;
                        if (!it->second.artist.empty()) {
                            artist = it->second.artist;
                        } else if (it->second.tags_resolved) {
                            // A real probe already ran and confirmed this file
                            // has no artist tag -- same distinction the
                            // metadata panel now makes (see start_local_track).
                            // Without this, an untagged file kept showing the
                            // folder-name guess forever instead of "-", which
                            // just relocated the original bug into this list.
                            artist = "-";
                        }
                    }
                }
                std::string t_idx = apply_font_map(std::to_string(idx + 1), settings_.font_map);
                std::string t_title = apply_font_map(list_row_title(t.path, t.title), settings_.font_map);
                std::string t_artist = apply_font_map(artist, settings_.font_map);
                std::string t_dur = apply_font_map(fmt_mmss(dur), settings_.font_map);

                // Only the hovered row animates, and only when its title
                // is actually too long to fit -- every other row still
                // gets the same static truncate_str() as before, so
                // nothing about the rest of the list changes.
                std::string title_shown = (idx == selected_) ? marquee_or_truncate(t_title, title_w, idx, marquee_.row_idx, marquee_.since)
                                                             : pad_right(truncate_str(t_title, title_w), title_w);
                content = pad_right(t_idx, idx_w) + settings_.list_separator + " " + pad_right(title_shown, title_w) + settings_.list_separator + " " +
                    pad_right(truncate_str(t_artist, artist_w), artist_w) + settings_.list_separator + " " + t_dur;
            }
        }
        bool sel = (idx == selected_) && idx < static_cast<int>(total);
        bool is_playing_row = has_track_ && list_source_ == ListSource::Local && idx < static_cast<int>(total) && local_view_[idx].path == current_.path;
        std::string bar = border_ansi + settings_.box_vertical + "\x1b[0m";
        std::string padded = pad_right(truncate_str(content, inner), inner);
        if (sel) {
            std::string cursor_ansi = cursor_sgr(settings_.list_cursor_color, settings_.list_cursor_bg_color);
            out.push_back(bar + " " + cursor_ansi + padded + "\x1b[0m " + bar);
        } else if (is_playing_row) {
            std::string playing_ansi = ansi_for(settings_.list_playing_color) + bg_ansi_for(settings_.list_playing_bg_color);
            out.push_back(bar + " " + playing_ansi + padded + "\x1b[0m " + bar);
        } else {
            std::string list_ansi = ansi_for(settings_.list_color, false) + bg_ansi_for(settings_.list_inactive_bg_color);
            out.push_back(bar + " " + list_ansi + padded + "\x1b[0m " + bar);
        }
    }

    std::string footer;
    int remaining = static_cast<int>(total) - (scroll_ + height);
    if (remaining > 0) footer = "( " + std::to_string(remaining) + " more )";
    out.push_back(box_bottom(total_width, footer, border_ansi_bottom));
    if (!qst_.focus && mode_ != Mode::Search)
        for (std::string& l : out) highlight_focus(l);
    return out;
}

std::vector<std::string> App::build_queue_panel(int total_width, int height, bool wide_artist) const {
    if (audiobook_) return build_chapter_panel(total_width, height); // (the audio book player has chapters instead of a queue)
    int inner = total_width - 4;
    std::string border_ansi = ansi_for(settings_.border_color, false);
    std::string border_ansi_bottom = ansi_for(settings_.border_color_bottom, false);
    std::string bar = border_ansi + settings_.box_vertical + "\x1b[0m";
    std::vector<std::string> out;
    // "locked" sits next to "focused" (and shows without focus too, because
    // the lock changes what playback does whether or not the pane has focus).
    // The focus indicator replaces the old "(focused)" note; "locked" shows with or without focus (the lock changes
    // what playback does whether or not the pane has the keys).
    std::string title = qst_.locked ? "QUEUE (locked)" : "QUEUE";
    if (qst_.focus) title += focus_indicator(settings_, border_ansi);
    out.push_back(box_top(title, total_width, border_ansi));

    if (queue_.empty()) {
        int mid_row = height / 2;
        for (int row = 0; row < height; ++row) {
            std::string content;
            if (row == mid_row) {
                std::string text = apply_font_map("ADD TRACKS TO QUEUE", settings_.font_map);
                int left = std::max(0, (inner - display_width(text)) / 2);
                content = std::string(left, ' ') + text;
            }
            std::string padded = pad_right(truncate_str(content, inner), inner);
            std::string queue_ansi = ansi_for(settings_.queue_color, false);
            out.push_back(bar + " " + queue_ansi + padded + "\x1b[0m " + bar);
        }
    } else {
        bool any_hover = false;
        for (int row = 0; row < height; ++row) {
            int idx = qst_.scroll + row;
            std::string content;
            bool is_row_playing = false;
            bool is_row_hovering = false;
            if (idx < static_cast<int>(queue_.size())) {
                const auto& q = queue_[idx];
                // The same information as the LOCAL AUDIO pane (title / name and artist), without the list number.
                std::string artist = q.artist;
                if (q.is_local) { // the real artist tag once the list has probed the file, like the LOCAL AUDIO pane
                    std::lock_guard<std::mutex> lk(row_meta_mutex_);
                    auto it = row_meta_cache_.find(path_utf8(q.local_path));
                    if (it != row_meta_cache_.end()) {
                        if (!it->second.artist.empty()) artist = it->second.artist;
                        else if (it->second.tags_resolved) artist = "-";
                    }
                }
                if (artist.empty()) artist = "-";
                std::string t_title =
                    apply_font_map(q.is_local ? list_row_title(q.local_path, q.title) : q.title, settings_.font_map); // "Show meta data only" counts here too
                const std::string t_artist = apply_font_map(artist, settings_.font_map);
                const int sep_w = display_width(settings_.list_separator) + 1;
                const int artist_w = inner >= 34 ? (wide_artist && inner >= 80 ? artist_col_w(inner, 32, 40, 80) : artist_col_w(inner, 16, 28, 64))
                    : inner >= 24                ? 10
                                                 : 0; // (the big overlay: twice the room for the artist; both grow with a wide pane)
                // The big overlay only: the track's length in a column at the right (the title column gets narrower by that). It is known once the
                // list has probed the file; a track without a known length (a stream, not read yet) leaves it empty.
                const int dur_w = (wide_artist && artist_w > 0 && inner >= 60) ? 6 : 0;
                std::string t_dur;
                if (dur_w > 0) {
                    double dur = q.duration_sec; // (an online entry knows it from its search result)
                    if (!(dur > 0) && q.is_local) {
                        std::lock_guard<std::mutex> lk(row_meta_mutex_);
                        auto it = row_meta_cache_.find(path_utf8(q.local_path));
                        if (it != row_meta_cache_.end()) dur = it->second.duration_sec;
                    }
                    if (dur > 0) t_dur = apply_font_map(fmt_mmss(dur), settings_.font_map);
                }
                const bool hov = qst_.focus && idx == qst_.selected; // (the row under the cursor scrolls its title and artist when they are too long)
                const int wd = wide_artist ? 1 : 0;
                if (hov) any_hover = true;
                if (artist_w == 0) content = hov ? marquee_or_truncate(t_title, inner, idx, marquee_.q_idx[wd][0], marquee_.q_since[wd][0]) : t_title;
                else {
                    const int dur_cols = dur_w > 0 ? dur_w + sep_w : 0;
                    const int title_w = std::max(5, inner - artist_w - sep_w - dur_cols);
                    const std::string title_s = hov ? marquee_or_truncate(t_title, title_w, idx, marquee_.q_idx[wd][0], marquee_.q_since[wd][0])
                                                    : pad_right(truncate_str(t_title, title_w), title_w);
                    const std::string artist_s = hov ? marquee_or_truncate(t_artist, artist_w, idx, marquee_.q_idx[wd][1], marquee_.q_since[wd][1])
                                                     : pad_right(truncate_str(t_artist, artist_w), artist_w);
                    content = title_s + settings_.list_separator + " " + artist_s;
                    if (dur_w > 0)
                        content = pad_right(content, inner - dur_w) + std::string(static_cast<size_t>(std::max(0, dur_w - display_width(t_dur))), ' ') + t_dur;
                    else content = truncate_str(content, inner);
                }
                is_row_playing = has_track_ && q.is_local && q.local_path == current_.path;
                is_row_hovering = qst_.focus && (idx == qst_.selected);
            }
            std::string padded = pad_right(truncate_str(content, inner), inner);
            std::string color_ansi;
            const bool is_hit =
                wide_artist && !qst_.find.empty() && idx < static_cast<int>(queue_.size()) && queue_find_match(qst_.find, static_cast<size_t>(idx));
            if (is_hit) {
                // A match of the search bar: the text is in the header colour, whatever state the row is in -- the background is the one the row
                // has anyway (the hovering row's cursor background, the playing row's, the plain one), so a match under the cursor stays marked.
                const std::string bg = bg_ansi_for(is_row_hovering      ? settings_.queue_cursor_bg_color
                                                       : is_row_playing ? settings_.queue_playing_bg_color
                                                                        : settings_.queue_inactive_bg_color);
                color_ansi = header_sgr(settings_) + bg;
                if (is_row_hovering && bg.empty())
                    color_ansi = "\x1b[7m" + header_sgr(settings_); // (no cursor background chosen: reverse video, so the cursor is never invisible)
            } else if (wide_artist && is_row_hovering && is_row_playing) {
                // The big overlay, the cursor on the song that plays: the text in the header colour on the cursor's background.
                const std::string bg = bg_ansi_for(settings_.queue_cursor_bg_color);
                color_ansi = (bg.empty() ? "\x1b[7m" : bg) + header_sgr(settings_);
            } else if (is_row_hovering) color_ansi = cursor_sgr(settings_.queue_cursor_color, settings_.queue_cursor_bg_color);
            else if (is_row_playing) color_ansi = ansi_for(settings_.queue_playing_color, true) + bg_ansi_for(settings_.queue_playing_bg_color);
            else color_ansi = ansi_for(settings_.queue_color, false) + bg_ansi_for(settings_.queue_inactive_bg_color);
            out.push_back(bar + " " + color_ansi + padded + "\x1b[0m " + bar);
        }
        if (!any_hover) {
            const int wd = wide_artist ? 1 : 0;
            marquee_.q_idx[wd][0] = marquee_.q_idx[wd][1] = -1;
        } // (nothing under the cursor: the next row starts from its beginning)
    }

    // Like the LOCAL AUDIO pane: how many titles are below the visible rows.
    std::string footer;
    const int remaining = static_cast<int>(queue_.size()) - (qst_.scroll + height);
    if (remaining > 0) footer = "( " + std::to_string(remaining) + " more )";
    // Total running time of the whole queue (not just the visible rows). Items with no known length are counted
    // separately, so the total is never presented as complete when it isn't.
    if (!queue_.empty()) {
        double total_sec = 0.0;
        int unknown = 0;
        for (const QueueItem& q : queue_) {
            double d = q.duration_sec;
            if (!(d > 0) && q.is_local) {
                std::lock_guard<std::mutex> lk(row_meta_mutex_);
                auto it = row_meta_cache_.find(path_utf8(q.local_path));
                if (it != row_meta_cache_.end()) d = it->second.duration_sec;
            }
            if (d > 0 && d < 1e7) total_sec += d;
            else ++unknown; // (a length of 115 days or more, or not a number, is a wrong figure: unknown)
        }
        // (never a bare "00:00" when nothing is known; a narrow pane may cut the tail of the footer, so the short form comes first)
        std::string total_text = unknown == static_cast<int>(queue_.size())
            ? std::string("total unknown")
            : "total " + clock_text(total_sec) + (unknown > 0 ? " (+" + std::to_string(unknown) + " unknown)" : "");
        footer = footer.empty() ? total_text : total_text + "  " + footer;
    }
    out.push_back(box_bottom(total_width, footer, border_ansi_bottom));
    if (qst_.focus)
        for (std::string& l : out) highlight_focus(l);
    return out;
}


// The info row (info_row.h) is drawn under the list and queue panes on the music player's main screen, when the InfoBar setting is on.
bool App::info_row_shown() const { return settings_.info_bar != 0 && !audiobook_; }

// The last terminal row is left to the info row; with the row off the panes use it. The audio book player has no info row: its panes always do.
int App::main_frame_rows() const { return settings_.info_bar == 0 || audiobook_ ? term_rows_ : term_rows_ - 1; }

// How often the track that plays has been played (the live record included), counted in the history; -1 = not countable.
int App::info_play_count() const {
    if (!has_track_) return -1;
    const std::string id = history_track_id(current_.is_local, path_utf8(current_.path), current_.video_id);
    if (id.empty()) return -1;
    if (id != info_plays_id_ || history_.plays().size() != info_plays_n_) {
        int n = 0;
        for (const HistoryPlay& p : history_.plays())
            if (p.id == id) ++n;
        const auto it = history_.archive().titles.find(id);
        if (it != history_.archive().titles.end()) n += it->second.plays;
        info_plays_id_ = id;
        info_plays_n_ = history_.plays().size();
        info_plays_ = n;
    }
    return info_plays_;
}

// The text of the info row for the current state: the search box, the queue lock, a track that has just started, or the highlighted track,
// and then the legend of the basic commands.
std::string App::build_info_row(int width) const {
    using clock = std::chrono::steady_clock;
    InfoRowInput in;
    in.enabled = info_row_shown();
    in.legend_mode = std::clamp(settings_.info_legend, 0, 2);
    in.scroll = settings_.marquee;
    in.queue_locked = qst_.locked;
    in.lock_key = hotkey_text("HKeyQueueLock", "!");
    auto key_of = [this](const std::string& action, const std::string& fallback) { return hotkey_text(action.c_str(), fallback.c_str()); };
    in.legend = default_legend(key_of);

    // The highlighted row of the list (only the local and online lists have tracks to name).
    std::string identity; // what the row is about: when it changes, the clock of the row starts again
    if (list_source_ == ListSource::Local && selected_ >= 0 && selected_ < static_cast<int>(local_view_.size())) {
        const auto& t = local_view_[static_cast<size_t>(selected_)];
        in.is_track = true;
        identity = path_utf8(t.path);
        in.title = list_row_title(t.path, t.title);
        in.artist = t.folder_artist;
        std::string ext = path_utf8(t.path.extension());
        if (!ext.empty() && ext[0] == '.') ext.erase(0, 1);
        for (char& c : ext) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        in.format = ext;
        std::lock_guard<std::mutex> lk(row_meta_mutex_);
        auto it = row_meta_cache_.find(identity);
        if (it != row_meta_cache_.end()) {
            in.duration_sec = it->second.duration_sec;
            if (!it->second.artist.empty()) in.artist = it->second.artist;
            else if (it->second.tags_resolved) in.artist.clear();
            in.year = it->second.year;
            in.genre = it->second.genre;
        }
    } else if (list_source_ == ListSource::Online && selected_ >= 0 && selected_ < static_cast<int>(online_view_.size())) {
        const auto& r = online_view_[static_cast<size_t>(selected_)];
        in.is_track = true;
        identity = "online:" + r.title + "|" + r.uploader;
        in.title = r.title;
        in.artist = r.uploader;
        in.duration_sec = r.duration_sec;
    }
    // Folder and playlist rows (and an empty list) leave is_track false: only the legend follows there.

    // What the row is about is what changed last: the search box, the queue lock, a track that started, another track highlighted.
    // Its clock starts again at every change.
    const bool searching = (mode_ == Mode::Search);
    const bool qf = qst_.focus;
    const long long toggles = static_cast<long long>(lock_toggled_at_.time_since_epoch().count());
    const std::string pk =
        has_track_ ? std::to_string(static_cast<long long>(load_started_at_.time_since_epoch().count())) + "|" + path_utf8(current_.path) : std::string();
    const clock::time_point now = clock::now();
    // InfoBar=status: a new status message takes the row (not while the search box is open: it shows then, afterwards).
    const bool new_status = settings_.info_bar == 2 && info_init_ && !searching && !status_line_.empty() &&
        (status_line_ != info_status_seen_ || status_serial_ != info_serial_seen_);
    if (!searching || !info_init_) {
        info_status_seen_ = status_line_;
        info_serial_seen_ = status_serial_;
    }
    if (!info_init_) {
        info_init_ = true;
        info_kind_ = has_track_ ? InfoKind::Play : InfoKind::Hover;
        info_since_ = now;
    } else if (new_status) {
        info_kind_ = InfoKind::Status;
        info_since_ = now;
        info_status_text_ = status_line_;
        for (char& c : info_status_text_)
            if (static_cast<unsigned char>(c) < 0x20 || c == 0x7f) c = ' ';
    } else if (searching != info_search_ || qf != info_qfocus_ || toggles != info_toggles_) {
        if (searching) info_kind_ = InfoKind::Search;
        else if ((qf && !info_qfocus_) || toggles != info_toggles_) info_kind_ = InfoKind::Lock;
        else info_kind_ = InfoKind::Hover;
        info_since_ = now;
    } else if (pk != info_pk_ && !pk.empty()) {
        info_kind_ = InfoKind::Play;
        info_since_ = now;
    } else if (identity != info_hk_) {
        info_kind_ = InfoKind::Hover;
        info_since_ = now;
    }
    info_search_ = searching;
    info_qfocus_ = qf;
    info_toggles_ = toggles;
    info_pk_ = pk;
    info_hk_ = identity;
    in.kind = info_kind_;
    in.ms_since_change = std::chrono::duration_cast<std::chrono::milliseconds>(now - info_since_).count();

    if (in.kind == InfoKind::Play && in.ms_since_change < 60000) { // what the track that started has: lyrics, a translation, how often it was played
        bool lyr = false, tr = false;
        std::vector<LyricLine> lines;
        {
            std::lock_guard<std::mutex> lock(lyrics_.mutex);
            if (lyrics_.ready) lines = lyrics_.result.lines;
        }
        lyr = !lines.empty();
        if (lyr) tr = !video_translations(lines).empty();
        in.play_text = play_info_text(lyr, tr, info_play_count());
    }
    if (info_kind_ == InfoKind::Status) {
        in.status_text = info_status_text_;
        // after the message the row goes back to the highlighted track
        if (settings_.info_bar != 2 || in.ms_since_change >= info_message_ms(in, width)) {
            info_kind_ = in.kind = InfoKind::Hover;
            info_since_ = now;
            in.ms_since_change = 0;
        }
    }
    return info_row_text(in, width);
}

} // namespace mousiki

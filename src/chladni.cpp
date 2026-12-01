// Chladni figures from sound: see chladni.h.
#include "chladni.h"
#include "utf8_util.h"
#include "video_fx.h"
#include "viz_prefs.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <ostream>
#include <sstream>
#include "kiss_fftr.h"

namespace muisc {

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr int kFft = 4096;               // analysis window (about 85 ms at 48 kHz: a note's pitch is clear, a change shows within a few frames)
constexpr int kMaxMode = 24;             // the largest mode number the tables hold
constexpr int kMaxActive = 24;           // modes that make the figure at one time (the strongest)
constexpr float kLambdaLo = 5.0f;        // m^2 + n^2 of the simplest mode (1, 2)

int to_int(const std::string& v, int def) { char* e = nullptr; const long x = std::strtol(v.c_str(), &e, 10); return e && e != v.c_str() ? static_cast<int>(x) : def; }

template <size_t N> int step_list(const int (&list)[N], int cur, int dir) {
    int i = 0;
    for (size_t k = 0; k < N; ++k) if (list[k] <= cur) i = static_cast<int>(k);
    i = std::clamp(i + (dir > 0 ? 1 : -1), 0, static_cast<int>(N) - 1);
    return list[i];
}
const int kMinFreqs[] = {20, 30, 40, 55, 80, 110, 160, 220, 330, 440};
const int kMaxFreqs[] = {880, 1320, 1760, 2640, 3520, 5000, 7040, 10000, 14080, 20000};
const int kFrameRates[] = {30, 45, 60, 90, 120, 165};
const char* const kFigureNames[2] = {"sand", "sand + lines"};
const char* const kShapeNames[2] = {"classic", "shifting"};
inline uint8_t u8(float v) { return static_cast<uint8_t>(std::clamp(v, 0.0f, 255.0f) + 0.5f); }

}  // namespace

// ---- settings -----------------------------------------------------------------------------------------------------
const char* chladni_row_label(int row) {
    static const char* const L[kChladniRowCount] = {"Display", "Style", "Figure", "Shapes", "Grains", "Voices", "Morph speed", "Agitation", "Line width", "Glow",
        "Afterglow", "Min frequency", "Max frequency", "Complexity", "Layout", "Colors", "Frame rate", "Dot threshold", "Use Effect", "Effect", "Dither pattern"};
    return row >= 0 && row < kChladniRowCount ? L[row] : "";
}

std::string chladni_row_value(const ChladniSettings& s, int row) {
    switch (row) {
        case kChStyle: return s.style == 1 ? "image" : "braille";
        case kChFigure: return kFigureNames[std::clamp(s.figure, 0, 1)];
        case kChShape: return kShapeNames[std::clamp(s.shape, 0, 1)];
        case kChGrains: return std::to_string(s.grains);
        case kChVoices: return std::to_string(s.voices);
        case kChMorph: return std::to_string(s.morph) + " %";
        case kChAgitation: return std::to_string(s.agitation) + " %";
        case kChLineWidth: return std::to_string(s.line_width) + " %";
        case kChGlow: return std::to_string(s.glow) + " %";
        case kChPersist: return std::to_string(s.persist) + " %";
        case kChMinFreq: return std::to_string(s.min_freq) + " Hz";
        case kChMaxFreq: return std::to_string(s.max_freq) + " Hz";
        case kChComplexity: return std::to_string(s.complexity);
        case kChLayout: return s.layout == 1 ? "fill" : "one plate";
        case kChPalette: return kOsciPaletteNames[std::clamp(s.palette, 0, kOsciPaletteCount - 1)];
        case kChFrameRate: return std::to_string(s.frame_rate) + " fps";
        case kChThreshold: return std::to_string(s.threshold) + " %";
        case kChUseFx: return s.fx_on ? "on" : "off";
        case kChFx: return video_fx_name(video_fx_canon(s.fx));
        case kChDither: return dither_name(std::clamp(s.dither, 0, kDitherPatterns - 1));
    }
    return "";
}

void chladni_adjust(ChladniSettings& s, int row, int dir) {
    const int d = dir > 0 ? 1 : -1;
    switch (row) {
        case kChStyle: s.style = dir > 0 ? 1 : 0; break;
        case kChFigure: s.figure = ((std::clamp(s.figure, 0, 1) + d) % 2 + 2) % 2; break;
        case kChShape: s.shape = dir > 0 ? 1 : 0; break;
        case kChGrains: s.grains = std::clamp((s.grains / 5000 + d) * 5000, 5000, 200000); break;
        case kChVoices: s.voices = std::clamp(s.voices + d, 1, 8); break;
        case kChMorph: s.morph = std::clamp(s.morph + 5 * d, 0, 100); break;
        case kChAgitation: s.agitation = std::clamp(s.agitation + 5 * d, 0, 100); break;
        case kChLineWidth: s.line_width = std::clamp(s.line_width + 5 * d, 10, 100); break;
        case kChGlow: s.glow = std::clamp(s.glow + 5 * d, 0, 100); break;
        case kChPersist: s.persist = std::clamp(s.persist + 5 * d, 0, 95); break;
        case kChMinFreq: s.min_freq = std::min(step_list(kMinFreqs, s.min_freq, d), s.max_freq - 100); break;
        case kChMaxFreq: s.max_freq = std::max(step_list(kMaxFreqs, s.max_freq, d), s.min_freq + 100); break;
        case kChComplexity: s.complexity = std::clamp(s.complexity + d, 6, kMaxMode); break;
        case kChLayout: s.layout = dir > 0 ? 1 : 0; break;
        case kChPalette: s.palette = ((std::clamp(s.palette, 0, kOsciPaletteCount - 1) + d) % kOsciPaletteCount + kOsciPaletteCount) % kOsciPaletteCount; break;
        case kChFrameRate: s.frame_rate = step_list(kFrameRates, s.frame_rate, d); break;
        case kChThreshold: s.threshold = std::clamp(s.threshold + 2 * d, 1, 100); break;
        case kChDither: s.dither = ((std::clamp(s.dither, 0, kDitherPatterns - 1) + d) % kDitherPatterns + kDitherPatterns) % kDitherPatterns; break;
        default: break;   // the effect rows belong to the caller (the effect list)
    }
}

bool chladni_row_visible(const ChladniSettings& s, int row) {
    if (row == kChDisplay) return false;
    if (row == kChGrains) return true;
    if (row == kChLineWidth) return true;   // (sand lies tighter or looser on the lines: it matters for both)
    if (row == kChThreshold) return s.style == 0;
    return true;
}

std::vector<int> chladni_visible_rows(const ChladniSettings& s) {
    std::vector<int> r;
    for (int i = kChStyle; i < kChladniRowCount; ++i) if (chladni_row_visible(s, i)) r.push_back(i);
    return r;
}

std::vector<std::string> chladni_row_options(int row) {
    std::vector<std::string> o;
    if (row == kChUseFx) return {"on", "off"};
    ChladniSettings t;
    for (int i = 0; i < 400; ++i) chladni_adjust(t, row, -1);
    std::string last = "\x01";
    for (int i = 0; i < 400; ++i) {
        const std::string v = chladni_row_value(t, row);
        if (v == last) break;
        o.push_back(v);
        last = v;
        chladni_adjust(t, row, 1);
    }
    return o;
}

bool chladni_row_set(ChladniSettings& s, int row, const std::string& text) {
    auto norm = [](std::string t) {   // "50 %" / "1760 hz" / "60 fps" and a typed "50" are the same
        t = ascii_lower_str(std::move(t));
        for (const char* suf : {" %", " hz", " fps", "%", "hz", "fps"}) { const size_t n = std::strlen(suf); if (t.size() > n && t.compare(t.size() - n, n, suf) == 0) { t.erase(t.size() - n); break; } }
        while (!t.empty() && t.back() == ' ') t.pop_back();
        return t;
    };
    std::string want = norm(text);
    if (row == kChUseFx) { if (want != "on" && want != "off" && want != "true" && want != "false") return false; s.fx_on = want == "on" || want == "true"; return true; }
    const ChladniSettings keep = s;
    for (int i = 0; i < 400; ++i) chladni_adjust(s, row, -1);
    for (int i = 0; i < 400; ++i) {
        if (norm(chladni_row_value(s, row)) == want) return true;
        const std::string before = chladni_row_value(s, row);
        chladni_adjust(s, row, 1);
        if (chladni_row_value(s, row) == before) break;
    }
    s = keep;
    return false;
}

void chladni_reset(ChladniSettings& s) {
    ChladniSettings d;
    d.style = s.style;
    s = d;
}

bool chladni_config_key(ChladniSettings& s, const std::string& key, const std::string& value) {
    const std::string lk = ascii_lower_str(key);
    if (lk.compare(0, 7, "chladni") != 0) return false;
    const std::string n = lk.substr(7);
    std::string v = ascii_lower_str(value);
    while (!v.empty() && (v.back() == ' ' || v.back() == '\r' || v.back() == '\t')) v.pop_back();
    while (!v.empty() && (v.front() == ' ' || v.front() == '\t')) v.erase(v.begin());
    auto on = [&](bool def) { return v.empty() ? def : !(v == "false" || v == "off" || v == "0" || v == "no"); };
    if (n == "style") s.style = v == "braille" ? 0 : 1;
    else if (n == "figure") s.figure = (v == "sand + lines" || v == "both" || v == "lines") ? 1 : 0;   // ("lines" alone is gone: it was too restless)
    else if (n == "shapes" || n == "shape") s.shape = (v == "classic" || v == "fixed") ? 0 : 1;
    else if (n == "grains") s.grains = std::clamp((to_int(v, s.grains) + 2500) / 5000 * 5000, 5000, 200000);
    else if (n == "voices") s.voices = std::clamp(to_int(v, s.voices), 1, 8);
    else if (n == "morphspeed") s.morph = std::clamp(to_int(v, s.morph), 0, 100);
    else if (n == "agitation") s.agitation = std::clamp(to_int(v, s.agitation), 0, 100);
    else if (n == "linewidth") s.line_width = std::clamp(to_int(v, s.line_width), 10, 100);
    else if (n == "glow") s.glow = std::clamp(to_int(v, s.glow), 0, 100);
    else if (n == "afterglow") s.persist = std::clamp(to_int(v, s.persist), 0, 95);
    else if (n == "minfreq") s.min_freq = std::clamp(to_int(v, s.min_freq), 20, 440);
    else if (n == "maxfreq") s.max_freq = std::clamp(to_int(v, s.max_freq), 880, 20000);
    else if (n == "complexity") s.complexity = std::clamp(to_int(v, s.complexity), 6, kMaxMode);
    else if (n == "layout") s.layout = v == "fill" ? 1 : 0;
    else if (n == "colors") { for (int i = 0; i < kOsciPaletteCount; ++i) if (v == kOsciPaletteNames[i]) s.palette = i; }
    else if (n == "framerate") { const int f = to_int(v, s.frame_rate); int b = kFrameRates[0]; for (int c : kFrameRates) if (f >= c) b = c; s.frame_rate = b; }
    else if (n == "dotthreshold") s.threshold = std::clamp(to_int(v, s.threshold), 1, 100);
    else if (n == "effect") s.fx = video_fx_from(v);
    else if (n == "effecton") s.fx_on = on(true);
    else if (n == "dither") s.dither = dither_from(v);
    else return false;
    return true;
}

void chladni_config_write(std::ostream& out, const ChladniSettings& s, const char* c, const char* p) {
    std::ostringstream o;
    o << c << " Chladni figures (\">\" overlay, ALT+G full screen, ALT+W window): sand on a vibrating plate that the music drives. Style braille|image,\n"
      << c << " Figure sand|sand + lines, Shapes classic|shifting (shifting: the figure changes its shape like a real plate), Grains 5000-200000, Voices 1-8 (spectral peaks that drive the plate), MorphSpeed 0-100, Agitation 0-100,\n"
      << c << " LineWidth 10-100, Glow 0-100, Afterglow 0-95, MinFreq / MaxFreq (Hz: the pitches that map to the simplest / finest figure), Complexity 6-24,\n"
      << c << " Layout one plate|fill, Colors = the oscilloscope's palettes (gradient = the VIZ gradient), FrameRate 30-165, DotThreshold 1-100 (braille),\n"
      << c << " Effect = a video effect over the picture (as VideoFx), EffectOn true|false, Dither auto|blue noise|bayer 2x2|... (as VideoDither)\n";
    o << p << "Style=" << (s.style == 1 ? "image" : "braille") << "\n"
      << p << "Figure=" << kFigureNames[std::clamp(s.figure, 0, 1)] << "\n"
      << p << "Shapes=" << kShapeNames[std::clamp(s.shape, 0, 1)] << "\n"
      << p << "Grains=" << s.grains << "\n"
      << p << "Voices=" << s.voices << "\n"
      << p << "MorphSpeed=" << s.morph << "\n"
      << p << "Agitation=" << s.agitation << "\n"
      << p << "LineWidth=" << s.line_width << "\n"
      << p << "Glow=" << s.glow << "\n"
      << p << "Afterglow=" << s.persist << "\n"
      << p << "MinFreq=" << s.min_freq << "\n"
      << p << "MaxFreq=" << s.max_freq << "\n"
      << p << "Complexity=" << s.complexity << "\n"
      << p << "Layout=" << (s.layout == 1 ? "fill" : "one plate") << "\n"
      << p << "Colors=" << kOsciPaletteNames[std::clamp(s.palette, 0, kOsciPaletteCount - 1)] << "\n"
      << p << "FrameRate=" << s.frame_rate << "\n"
      << p << "DotThreshold=" << s.threshold << "\n"
      << p << "Effect=" << video_fx_key(s.fx) << "\n"
      << p << "EffectOn=" << (s.fx_on ? "true" : "false") << "\n"
      << p << "Dither=" << dither_name(std::clamp(s.dither, 0, kDitherPatterns - 1)) << "\n";
    out << o.str();
}

// ---- modes ----------------------------------------------------------------------------------------------------------
const std::vector<ChladniMode>& chladni_modes() {
    static const std::vector<ChladniMode> v = [] {
        std::vector<ChladniMode> r;
        for (int n = 2; n <= kMaxMode; ++n) for (int m = 1; m < n; ++m) r.push_back({m, n});
        std::stable_sort(r.begin(), r.end(), [](const ChladniMode& a, const ChladniMode& b) {
            const int la = a.m * a.m + a.n * a.n, lb = b.m * b.m + b.n * b.n;
            return la != lb ? la < lb : a.m < b.m;
        });
        return r;
    }();
    return v;
}

// The pitch -> eigenvalue map: lambda = m^2 + n^2 follows the pitch geometrically (a plate's frequency is proportional to it), from the simplest
// mode at min_freq to the finest allowed one (`complexity`) at max_freq. A pitch between two modes is shared by the two neighbours in lambda order.
namespace {
struct ModeShare { size_t i, j; double frac; };
ModeShare mode_share(double hz, const ChladniSettings& s) {
    const auto& modes = chladni_modes();
    const int cx = std::clamp(s.complexity, 6, kMaxMode);
    const double lam_hi = static_cast<double>((cx - 1) * (cx - 1) + cx * cx);
    const double f0 = std::max(10, s.min_freq), f1 = std::max<double>(f0 * 1.5, s.max_freq);
    const double t = std::clamp(std::log(std::max(hz, f0) / f0) / std::log(f1 / f0), 0.0, 1.0);
    // (Complexity sets the finest figure and, from about 12 on, lifts the simplest one as well: the whole range gets finer, so the change is seen
    // on every note and not only on the highest ones)
    const double lam_lo = kLambdaLo;
    const double lam = lam_lo * std::pow(lam_hi / lam_lo, t);
    auto lam_of = [&](size_t k) { return static_cast<double>(modes[k].m * modes[k].m + modes[k].n * modes[k].n); };
    size_t i = 0;
    while (i + 1 < modes.size() && modes[i + 1].n <= cx && lam_of(i + 1) <= lam) ++i;
    size_t j = i + 1;
    while (j < modes.size() && modes[j].n > cx) ++j;
    if (j >= modes.size()) return {i, i, 0.0};
    const double li = lam_of(i), lj = lam_of(j);
    return {i, j, lj > li ? std::clamp((lam - li) / (lj - li), 0.0, 1.0) : 0.0};
}
}  // namespace

double chladni_mode_pos(double hz, const ChladniSettings& s) {
    const ModeShare m = mode_share(hz, s);
    return static_cast<double>(m.i) + m.frac * static_cast<double>(m.j - m.i);
}

// ---- engine -------------------------------------------------------------------------------------------------------
struct ChladniEngine::Impl {
    // spectrum
    kiss_fftr_cfg fft = nullptr;
    std::vector<float> win, in;
    std::vector<kiss_fft_cpx> spec;
    int rate = 48000;
    // modes: target and smoothed amplitudes per entry of chladni_modes()
    std::vector<float> tgt, cur;
    bool have_target = false;
    // active modes (the strongest of `cur`, normalised)
    struct Act { int m, n; float a; float b = -1.0f; int k = -1; };   // b: the mix of the mode's two standing waves (-1 = classic)
    std::vector<Act> act;
    std::vector<float> ph;          // the phase of every mode's mix: b = cos(phase) (pi = classic)
    int shape = 1;
    double last_pos = -1.0;         // the pitch (mode position) of the last sound, for the turn a glide gives the phases
    float zs = 1.0f, g2 = 1.0f;     // rms of z, mean |grad z|^2 (plate units)
    int max_n = 2;
    // loudness
    float level = 0.0f, level_fast = 0.0f;
    double dom_hz = 0.0;
    // sand
    std::vector<float> gx, gy;
    int ngr = 0;
    uint32_t rng = 0x9E3779B9u;
    std::vector<float> acc;         // grain density (afterglow), w * h
    int acc_w = 0, acc_h = 0;
    float exposure = 1.0f;
    double sand_clock = 0.0;
    // buffers
    std::vector<float> lv, bloom_a, bloom_b;
    std::vector<float> tcx, tsx, tcy, tsy;
    std::string text;

    Impl() {
        win.resize(kFft);
        for (int i = 0; i < kFft; ++i) win[i] = 0.5f * (1.0f - std::cos(2.0 * kPi * i / (kFft - 1)));
        in.assign(kFft, 0.0f);
        spec.assign(kFft / 2 + 1, kiss_fft_cpx{});
        fft = kiss_fftr_alloc(kFft, 0, nullptr, nullptr);
        reset();
    }
    ~Impl() { if (fft) kiss_fftr_free(fft); }
    void reset() {
        const size_t K = chladni_modes().size();
        tgt.assign(K, 0.0f);
        cur.assign(K, 0.0f);
        ph.assign(K, static_cast<float>(kPi));
        last_pos = -1.0;
        have_target = false;
        // a figure to rest in before any sound: the classic (2, 5)
        const auto& md = chladni_modes();
        for (size_t k = 0; k < K; ++k) if (md[k].m == 2 && md[k].n == 5) { tgt[k] = cur[k] = 1.0f; }
        level = level_fast = 0.0f;
        gx.clear(); gy.clear(); ngr = 0;
        acc.clear(); acc_w = acc_h = 0;
        exposure = 1.0f;
        rebuild_active();
    }
    float frand() {   // 0 .. 1
        rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
        return static_cast<float>(rng >> 8) * (1.0f / 16777216.0f);
    }
    float grand() { return (frand() + frand() + frand() - 1.5f) * 2.0f; }   // ~N(0, 1), cheap

    void rebuild_active() {
        const auto& md = chladni_modes();
        std::vector<std::pair<float, size_t>> idx;
        for (size_t k = 0; k < cur.size(); ++k) if (cur[k] > 1e-4f) idx.push_back({cur[k], k});
        std::sort(idx.begin(), idx.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
        if (idx.size() > static_cast<size_t>(kMaxActive)) idx.resize(kMaxActive);
        act.clear();
        float norm = 0.0f;
        for (auto& [a, k] : idx) if (a > 0.015f * idx[0].first) norm += a * a;
        if (idx.empty() || norm <= 0.0f) { act.push_back({2, 5, 1.0f, -1.0f, -1}); norm = 1.0f; }
        else {
            act.clear();
            const float inv = 1.0f / std::sqrt(norm);
            for (auto& [a, k] : idx) if (a > 0.015f * idx[0].first) act.push_back({md[k].m, md[k].n, a * inv, shape == 1 && k < ph.size() ? std::cos(ph[k]) : -1.0f, static_cast<int>(k)});
        }
        max_n = 2;
        double sa2 = 0.0, g = 0.0;
        for (const auto& m : act) { const double mix = 0.5 * (1.0 + static_cast<double>(m.b) * m.b); max_n = std::max(max_n, m.n); sa2 += static_cast<double>(m.a) * m.a * mix; g += static_cast<double>(m.a) * m.a * mix * (m.m * m.m + m.n * m.n); }
        zs = static_cast<float>(std::sqrt(0.5 * sa2));   // (rms of z: a mode with the mix b gives (1 + b^2) / 4 of its amplitude squared)
        g2 = static_cast<float>(kPi * kPi * 0.5 * g);
        if (zs < 1e-6f) zs = 1e-6f;
        if (g2 < 1e-6f) g2 = 1e-6f;
        std::ostringstream o;
        bool first = true;
        for (const auto& m : act) { if (act.size() > 6 && &m - &act[0] >= 6) break; o << (first ? "" : " + ") << m.m << "/" << m.n; first = false; }
        text = o.str();
    }

    // z, dz/dx, dz/dy of the figure from the tables of cos / sin(k pi x) (k = 0 .. max_n)
    inline void field(const float* cx, const float* sx, const float* cy, const float* sy, float& z, float& zx, float& zy) const {
        float zz = 0, ax = 0, ay = 0;
        for (const Act& a : act) {
            const float cxm = cx[a.m], cxn = cx[a.n], cym = cy[a.m], cyn = cy[a.n];
            zz += a.a * (cxm * cyn + a.b * cxn * cym);
            ax += a.a * (-static_cast<float>(a.m) * sx[a.m] * cyn - a.b * static_cast<float>(a.n) * sx[a.n] * cym);
            ay += a.a * (-static_cast<float>(a.n) * cxm * sy[a.n] - a.b * static_cast<float>(a.m) * cxn * sy[a.m]);
        }
        z = zz; zx = ax * static_cast<float>(kPi); zy = ay * static_cast<float>(kPi);
    }
    static inline void trig(float x, int n, float* c, float* s) {   // cos / sin(k pi x), k = 0 .. n (Chebyshev recurrence)
        const float th = static_cast<float>(kPi) * x, c1 = std::cos(th), s1 = std::sin(th);
        c[0] = 1.0f; s[0] = 0.0f; c[1] = c1; s[1] = s1;
        const float t2 = 2.0f * c1;
        for (int k = 2; k <= n; ++k) { c[k] = t2 * c[k - 1] - c[k - 2]; s[k] = t2 * s[k - 1] - s[k - 2]; }
    }

    void analyse(const float* mono, size_t n, int sr, const ChladniSettings& s, double dt) {
        rate = std::max(8000, sr);
        dt = std::clamp(dt, 0.001, 0.25);
        const size_t take = std::min<size_t>(n, kFft);
        std::fill(in.begin(), in.end(), 0.0f);
        if (take > 0 && mono) for (size_t i = 0; i < take; ++i) in[kFft - take + i] = mono[n - take + i] * win[kFft - take + i];
        // loudness (rms of the newest ~40 ms)
        double e = 0.0;
        const size_t rn = std::min<size_t>(take, static_cast<size_t>(rate / 25));
        for (size_t i = 0; i < rn; ++i) { const double v = mono[n - 1 - i]; e += v * v; }
        const double rms = rn ? std::sqrt(e / rn) : 0.0;
        const float db = static_cast<float>(20.0 * std::log10(std::max(rms, 1e-6)));
        const float lv_t = std::clamp((db + 48.0f) / 42.0f, 0.0f, 1.0f);
        level_fast += (lv_t - level_fast) * static_cast<float>(1.0 - std::exp(-dt / (lv_t > level_fast ? 0.03 : 0.25)));
        level += (lv_t - level) * static_cast<float>(1.0 - std::exp(-dt / 0.35));
        // spectrum
        const bool loud = db > -62.0f && take > kFft / 8;
        if (loud) {
            kiss_fftr(fft, in.data(), spec.data());
            const double binhz = static_cast<double>(rate) / kFft;
            const int lo = std::max(2, static_cast<int>(s.min_freq / binhz)), hi = std::min(kFft / 2 - 2, static_cast<int>(std::min<double>(s.max_freq * 1.1, rate * 0.48) / binhz));
            std::vector<float> mag(static_cast<size_t>(hi + 2), 0.0f);
            float mx = 0.0f;
            for (int b = lo - 1; b <= hi + 1; ++b) { mag[b] = std::sqrt(spec[b].r * spec[b].r + spec[b].i * spec[b].i); if (b >= lo && b <= hi) mx = std::max(mx, mag[b]); }
            struct Pk { double hz; float a; };
            std::vector<Pk> pk;
            for (int b = lo; b <= hi; ++b)
                if (mag[b] > mag[b - 1] && mag[b] >= mag[b + 1] && mag[b] > 0.04f * mx && mag[b] > 0.02f) {
                    const double la = std::log(mag[b - 1] + 1e-9), lb = std::log(mag[b] + 1e-9), lc = std::log(mag[b + 1] + 1e-9);
                    const double den = la - 2.0 * lb + lc;
                    const double off = std::fabs(den) > 1e-9 ? std::clamp(0.5 * (la - lc) / den, -0.5, 0.5) : 0.0;
                    pk.push_back({(b + off) * binhz, mag[b]});
                }
            std::sort(pk.begin(), pk.end(), [](const Pk& a, const Pk& b) { return a.a > b.a; });
            std::vector<Pk> chosen;
            for (const Pk& p : pk) {
                if (chosen.size() >= static_cast<size_t>(std::clamp(s.voices, 1, 8))) break;
                bool near = false;
                for (const Pk& c : chosen) if (std::fabs(std::log(p.hz / c.hz)) < 0.045) near = true;   // (a neighbour of a stronger peak: the same partial)
                if (!near) chosen.push_back(p);
            }
            if (!chosen.empty()) {
                std::fill(tgt.begin(), tgt.end(), 0.0f);
                have_target = true;
                for (const Pk& p : chosen) {
                    const float w = std::pow(p.a / mx, 0.6f);
                    const ModeShare ms = mode_share(p.hz, s);
                    if (ms.i < tgt.size()) tgt[ms.i] += w * static_cast<float>(1.0 - ms.frac);
                    if (ms.j < tgt.size() && ms.j != ms.i) tgt[ms.j] += w * static_cast<float>(ms.frac);
                    if (p.a == chosen[0].a) dom_hz = p.hz;
                }
                // the sum of the shares of one peak is w: normalise nothing (the strongest voice keeps its weight)
            }
        }
        // the shapes: the phase of every mode's mix drifts with the loudness, and a glide of the pitch turns it
        shape = s.shape == 0 ? 0 : 1;
        if (shape == 1 && !ph.empty()) {
            const float drive = 0.05f + 1.6f * level_fast;   // (a silent moment keeps the figure)
            for (size_t k = 0; k < ph.size(); ++k) {
                const float rate = 0.16f * (0.7f + 0.6f * std::fmod(static_cast<float>(k) * 0.618034f, 1.0f));   // rad/s, a little different per mode
                ph[k] += static_cast<float>(dt) * rate * drive * (1.0f + 1.5f * s.morph / 100.0f);   // (calm by default: about 0.1 rad/s on a loud note; Morph speed 0 .. 100 scales it 1/8 .. 8 times)
            }
            if (have_target && dom_hz > 0.0) {
                const double pos = chladni_mode_pos(dom_hz, s);
                if (last_pos >= 0.0 && loud) {
                    const float turn = static_cast<float>(std::clamp(pos - last_pos, -6.0, 6.0));
                    for (size_t k = 0; k < ph.size(); ++k) ph[k] += turn * (0.45f + 0.35f * std::fmod(static_cast<float>(k) * 0.381966f, 1.0f));
                }
                if (loud) last_pos = pos;
            }
            for (float& p : ph) if (p > 1000.0f || p < -1000.0f) p = std::fmod(p, static_cast<float>(2.0 * kPi));
        }
        // follow the target: attack faster than release; Morph speed 0 .. 100 -> attack time 0.5 s .. 0.02 s
                const double tau_a = 0.5 * std::pow(0.04, s.morph / 100.0), tau_r = tau_a * 1.8;   // Morph speed 0 .. 100: 1.2 s .. 0.02 s
        const float ka = static_cast<float>(1.0 - std::exp(-dt / tau_a)), kr = static_cast<float>(1.0 - std::exp(-dt / tau_r));
        if (have_target) {
            for (size_t k = 0; k < cur.size(); ++k) {
                const float t = tgt[k];
                cur[k] += (t - cur[k]) * (t > cur[k] ? ka : kr);
                if (cur[k] < 1e-4f && t == 0.0f) cur[k] = 0.0f;
            }
        }
        rebuild_active();
    }

    // ---- drawing ----------------------------------------------------------------------------------------------------
    struct Geo { int w, h; float cx, cy, unit; bool fill; };   // plate coordinates: x = (px - cx) / unit, y = (py - cy) / unit
    static Geo geo(int w, int h, const ChladniSettings& s) {
        Geo g;
        g.w = w; g.h = h; g.fill = s.layout == 1;
        g.cx = w * 0.5f; g.cy = h * 0.5f;
        g.unit = 0.5f * static_cast<float>(std::min(w, h)) * (s.layout == 1 ? 1.0f : 0.96f);   // (one plate keeps a small margin)
        return g;
    }

    void ensure_sand(int count) {
        if (ngr == count) return;
        gx.resize(count); gy.resize(count);
        for (int i = ngr; i < count; ++i) { gx[i] = frand() * 2.0f - 1.0f; gy[i] = frand() * 2.0f - 1.0f; }
        ngr = count;
    }

    void step_sand(const ChladniSettings& s, double dt, int steps, int cap_n) {
        if (ngr <= 0) return;
        float cx[kMaxMode + 2], sx[kMaxMode + 2], cy[kMaxMode + 2], sy[kMaxMode + 2];
        const int nmax = std::min(std::max(max_n, 2), kMaxMode);
        const float kappa = 15.0f;                                                   // 1/s: how fast sand runs to the lines
        const float sdt = static_cast<float>(dt / steps);
        const float inv_g2 = 1.0f / g2;
        const float inv_zs = 1.0f / zs;
        const float spacing = 1.0f / static_cast<float>(std::max(2, nmax));         // about half a nodal spacing, plate units
        const float lw = 0.3f + 1.6f * s.line_width / 100.0f;                        // sand lies tighter on the lines at low widths
        const float agit = s.agitation / 100.0f;
        // the jump of a grain per step (plate units): a base that lets the sand spread along the line, and a part that grows with
        // the plate's local vibration and the loudness (sand jumps about where the plate shakes hard)
        const float sig0 = 0.0016f * lw * spacing * 8.0f;
        const float sigv = (0.004f + 0.05f * agit * level_fast) * spacing * 4.0f;
        const float maxstep = 0.45f * spacing;
        for (int st = 0; st < steps; ++st) {
            for (int i = 0; i < ngr; ++i) {
                float x = gx[i], y = gy[i];
                trig(x, nmax, cx, sx);
                trig(y, nmax, cy, sy);
                float z, zx, zy;
                field(cx, sx, cy, sy, z, zx, zy);
                float dx = -kappa * sdt * z * zx * inv_g2, dy = -kappa * sdt * z * zy * inv_g2;
                const float dl = std::sqrt(dx * dx + dy * dy);
                if (dl > maxstep) { const float k = maxstep / dl; dx *= k; dy *= k; }
                const float az = std::fabs(z) * inv_zs;
                const float sg = sig0 + sigv * az * az;
                x += dx + sg * grand();
                y += dy + sg * grand();
                if (x > 1.0f) x -= 2.0f; else if (x < -1.0f) x += 2.0f;
                if (y > 1.0f) y -= 2.0f; else if (y < -1.0f) y += 2.0f;
                gx[i] = x; gy[i] = y;
            }
        }
        (void)cap_n;
    }

    // Adds the grains to `acc` (w * h): bilinear, with the plate repeated over the picture in fill layout.
    void deposit(const Geo& g, float weight) {
        const int w = g.w, h = g.h;
        const int tx0 = g.fill ? -static_cast<int>(std::ceil(g.cx / g.unit * 0.5f + 0.5f)) : 0, tx1 = g.fill ? -tx0 : 0;
        const int ty0 = g.fill ? -static_cast<int>(std::ceil(g.cy / g.unit * 0.5f + 0.5f)) : 0, ty1 = g.fill ? -ty0 : 0;
        for (int i = 0; i < ngr; ++i) {
            for (int ty = ty0; ty <= ty1; ++ty) {
                const float py = g.cy + (gy[i] + 2.0f * ty) * g.unit - 0.5f;
                if (py < 0 || py >= h - 1) continue;
                const int y0 = static_cast<int>(py);
                const float fy = py - y0;
                for (int tx = tx0; tx <= tx1; ++tx) {
                    const float px = g.cx + (gx[i] + 2.0f * tx) * g.unit - 0.5f;
                    if (px < 0 || px >= w - 1) continue;
                    const int x0 = static_cast<int>(px);
                    const float fx = px - x0;
                    float* a = &acc[static_cast<size_t>(y0) * w + x0];
                    a[0] += weight * (1 - fx) * (1 - fy); a[1] += weight * fx * (1 - fy);
                    a[w] += weight * (1 - fx) * fy;       a[w + 1] += weight * fx * fy;
                }
            }
        }
    }

    // Nodal lines per pixel: v = exp(-(d / half-width)^2), d = |z| / |grad z| in pixels, so every line has the same width.
    void lines(const Geo& g, const ChladniSettings& s, float* out) {
        const int w = g.w, h = g.h;
        const int nmax = std::min(std::max(max_n, 2), kMaxMode);
        const int stride = nmax + 1;
        tcx.assign(static_cast<size_t>(w) * stride, 0.0f); tsx = tcx;
        tcy.assign(static_cast<size_t>(h) * stride, 0.0f); tsy = tcy;
        for (int x = 0; x < w; ++x) trig((x + 0.5f - g.cx) / g.unit, nmax, &tcx[static_cast<size_t>(x) * stride], &tsx[static_cast<size_t>(x) * stride]);
        for (int y = 0; y < h; ++y) trig((y + 0.5f - g.cy) / g.unit, nmax, &tcy[static_cast<size_t>(y) * stride], &tsy[static_cast<size_t>(y) * stride]);
        const float scale_px = std::max(1.0f, g.unit / 180.0f);   // thicker lines on a bigger picture
        float hw = (0.55f + 1.9f * s.line_width / 100.0f) * scale_px;
        hw *= 1.0f + 0.9f * (s.agitation / 100.0f) * level_fast;
        const float gmin = 0.02f * std::sqrt(g2);
        const float inv_hw2 = 1.0f / (hw * hw);
        for (int y = 0; y < h; ++y) {
            const float yy = (y + 0.5f - g.cy) / g.unit;
            const bool y_in = g.fill || std::fabs(yy) <= 1.0f;
            for (int x = 0; x < w; ++x) {
                const float xx = (x + 0.5f - g.cx) / g.unit;
                if (!y_in || (!g.fill && std::fabs(xx) > 1.0f)) { out[static_cast<size_t>(y) * w + x] = 0.0f; continue; }
                float z, zx, zy;
                field(&tcx[static_cast<size_t>(x) * stride], &tsx[static_cast<size_t>(x) * stride], &tcy[static_cast<size_t>(y) * stride], &tsy[static_cast<size_t>(y) * stride], z, zx, zy);
                const float gm = std::max(std::sqrt(zx * zx + zy * zy), gmin);
                const float d = std::fabs(z) / gm * g.unit;   // pixels
                out[static_cast<size_t>(y) * w + x] = std::exp(-d * d * inv_hw2);
            }
        }
    }

    // Soft bloom: the picture is shrunk by 4, blurred twice and added back.
    void add_bloom(float* v, int w, int h, float strength) {
        if (strength <= 0.0f) return;
        const int bw = std::max(1, w / 4), bh = std::max(1, h / 4);
        bloom_a.assign(static_cast<size_t>(bw) * bh, 0.0f);
        for (int y = 0; y < h; ++y) { const int by = std::min(bh - 1, y / 4); for (int x = 0; x < w; ++x) bloom_a[static_cast<size_t>(by) * bw + std::min(bw - 1, x / 4)] += v[static_cast<size_t>(y) * w + x] * (1.0f / 16.0f); }
        bloom_b.assign(bloom_a.size(), 0.0f);
        for (int pass = 0; pass < 2; ++pass) {
            for (int y = 0; y < bh; ++y) for (int x = 0; x < bw; ++x) {
                const float a = bloom_a[static_cast<size_t>(y) * bw + std::max(0, x - 1)], b = bloom_a[static_cast<size_t>(y) * bw + x], c = bloom_a[static_cast<size_t>(y) * bw + std::min(bw - 1, x + 1)];
                bloom_b[static_cast<size_t>(y) * bw + x] = 0.25f * a + 0.5f * b + 0.25f * c;
            }
            for (int y = 0; y < bh; ++y) for (int x = 0; x < bw; ++x) {
                const float a = bloom_b[static_cast<size_t>(std::max(0, y - 1)) * bw + x], b = bloom_b[static_cast<size_t>(y) * bw + x], c = bloom_b[static_cast<size_t>(std::min(bh - 1, y + 1)) * bw + x];
                bloom_a[static_cast<size_t>(y) * bw + x] = 0.25f * a + 0.5f * b + 0.25f * c;
            }
        }
        const float k = strength * 1.6f;
        for (int y = 0; y < h; ++y) {
            const float fy = std::clamp((y + 0.5f) / 4.0f - 0.5f, 0.0f, static_cast<float>(bh - 1));
            const int y0 = static_cast<int>(fy), y1 = std::min(bh - 1, y0 + 1);
            const float ty = fy - y0;
            for (int x = 0; x < w; ++x) {
                const float fx = std::clamp((x + 0.5f) / 4.0f - 0.5f, 0.0f, static_cast<float>(bw - 1));
                const int x0 = static_cast<int>(fx), x1 = std::min(bw - 1, x0 + 1);
                const float tx = fx - x0;
                const float b = (bloom_a[static_cast<size_t>(y0) * bw + x0] * (1 - tx) + bloom_a[static_cast<size_t>(y0) * bw + x1] * tx) * (1 - ty) +
                                (bloom_a[static_cast<size_t>(y1) * bw + x0] * (1 - tx) + bloom_a[static_cast<size_t>(y1) * bw + x1] * tx) * ty;
                float& o = v[static_cast<size_t>(y) * w + x];
                o = std::min(1.0f, o + k * b * (1.0f - o));
            }
        }
    }

    // One picture: the brightness in `lv` (0 .. 1), w * h.
    void paint(int w, int h, const ChladniSettings& s, double dt) {
        dt = std::clamp(dt, 0.001, 0.25);
        const Geo g = geo(w, h, s);
        lv.assign(static_cast<size_t>(w) * h, 0.0f);
        const bool want_sand = true, want_lines = s.figure == 1;
        if (want_sand) {
            ensure_sand(std::clamp(s.grains, 5000, 200000));
            if (acc_w != w || acc_h != h) { acc.assign(static_cast<size_t>(w) * h, 0.0f); acc_w = w; acc_h = h; }
            // simulate in fixed steps of about 1/60 s, at most 5 per picture
            sand_clock += dt;
            const int steps = std::clamp(static_cast<int>(sand_clock * 60.0), 1, 5);
            sand_clock = std::max(0.0, sand_clock - steps / 60.0);
            step_sand(s, std::max(dt, steps / 60.0), steps, s.complexity);
            // afterglow: the old picture fades (per 1/30 s), then the grains are added
            const float keep = std::pow(std::clamp(s.persist, 0, 95) / 100.0f * 0.9f, static_cast<float>(dt * 30.0));
            for (float& a : acc) a *= keep;
            deposit(g, 1.0f);
            // auto exposure: the density of the pixels that hold grains
            double sum = 0.0; size_t cnt = 0;
            for (size_t i = 0; i < acc.size(); i += 3) if (acc[i] > 0.2f) { sum += acc[i]; ++cnt; }
            const float mean = cnt > 20 ? static_cast<float>(sum / cnt) : 2.0f;
            const float want = 1.25f / std::max(0.8f, mean * 1.1f);
            exposure += (want - exposure) * 0.15f;
            for (size_t i = 0; i < acc.size(); ++i) lv[i] = 1.0f - std::exp(-acc[i] * exposure);
        }
        if (want_lines) {
            std::vector<float> ln(static_cast<size_t>(w) * h);
            lines(g, s, ln.data());
            const float k = want_sand ? 0.55f : 1.0f;
            for (size_t i = 0; i < lv.size(); ++i) lv[i] = std::min(1.0f, lv[i] + k * ln[i] * (1.0f - lv[i] * 0.5f));
        }
        add_bloom(lv.data(), w, h, s.glow / 100.0f);
    }
};

ChladniEngine::ChladniEngine() : p_(new Impl) {}
ChladniEngine::~ChladniEngine() { delete p_; }
void ChladniEngine::reset() { p_->reset(); level_ = 0.0f; dominant_hz_ = 0.0; }
int ChladniEngine::active_modes() const { return static_cast<int>(p_->act.size()); }
std::string ChladniEngine::describe() const { return p_->text; }

void ChladniEngine::analyse(const float* mono, size_t n, int rate, const ChladniSettings& s, double dt) {
    p_->analyse(mono, n, rate, s, dt);
    level_ = p_->level;
    dominant_hz_ = p_->dom_hz;
}

void ChladniEngine::render_image(int w, int h, const ChladniSettings& s, double dt, std::vector<uint8_t>& level, std::vector<uint8_t>& hue) {
    w = std::max(8, w); h = std::max(8, h);
    p_->paint(w, h, s, dt);
    level.resize(static_cast<size_t>(w) * h);
    hue.resize(level.size());
    const Impl::Geo g = Impl::geo(w, h, s);
    for (int y = 0; y < h; ++y) {
        const float yy = (y + 0.5f - g.cy) / g.unit;
        for (int x = 0; x < w; ++x) {
            const size_t i = static_cast<size_t>(y) * w + x;
            level[i] = u8(p_->lv[i] * 255.0f);
            // the distance from the middle of the plate (0 .. 255 over one plate half): palettes other than "gradient" draw rings
            const float xx = (x + 0.5f - g.cx) / g.unit;
            hue[i] = u8(std::min(1.0f, std::sqrt(xx * xx + yy * yy) * 0.7071f * (s.layout == 1 ? 0.7f : 1.0f)) * 255.0f);
        }
    }
}

std::vector<std::vector<ChladniEngine::Cell>> ChladniEngine::render(int cols, int rows, const ChladniSettings& s, double dt) {
    cols = std::max(1, cols); rows = std::max(1, rows);
    const int w = cols * 2, h = rows * 4;
    p_->paint(w, h, s, dt);
    std::vector<std::vector<Cell>> out(static_cast<size_t>(rows), std::vector<Cell>(static_cast<size_t>(cols)));
    const float thr = std::clamp(s.threshold, 1, 100) / 100.0f;
    const Impl::Geo g = Impl::geo(w, h, s);
    static const uint8_t bit[4][2] = {{0x01, 0x08}, {0x02, 0x10}, {0x04, 0x20}, {0x40, 0x80}};
    for (int r = 0; r < rows; ++r) for (int c = 0; c < cols; ++c) {
        Cell& cell = out[static_cast<size_t>(r)][static_cast<size_t>(c)];
        uint8_t mx = 0;
        for (int dy = 0; dy < 4; ++dy) for (int dx = 0; dx < 2; ++dx) {
            const float v = p_->lv[static_cast<size_t>(r * 4 + dy) * w + c * 2 + dx];
            const uint8_t q = u8(v * 255.0f);
            cell.sub[static_cast<size_t>(dy * 2 + dx)] = v >= thr ? q : 0;
            if (v >= thr) cell.braille |= bit[dy][dx];
            mx = std::max(mx, q);
        }
        cell.level = mx;
        const float xx = (c * 2 + 1 - g.cx) / g.unit, yy = (r * 4 + 2 - g.cy) / g.unit;
        cell.hue = u8(std::min(1.0f, std::sqrt(xx * xx + yy * yy) * 0.7071f * (s.layout == 1 ? 0.7f : 1.0f)) * 255.0f);
    }
    return out;
}

double ChladniEngine::field_at(double x, double y) const {
    double z = 0.0;
    for (const auto& a : p_->act) z += a.a * (std::cos(a.m * kPi * x) * std::cos(a.n * kPi * y) + a.b * std::cos(a.n * kPi * x) * std::cos(a.m * kPi * y));
    return z;
}

double ChladniEngine::sand_nodal_ratio() const {
    if (p_->ngr <= 0) return 1.0;
    double sum = 0.0;
    for (int i = 0; i < p_->ngr; ++i) sum += std::fabs(field_at(p_->gx[i], p_->gy[i]));
    return sum / p_->ngr / p_->zs;
}

void ChladniEngine::set_modes_for_test(const std::vector<std::pair<int, int>>& mn, const std::vector<float>& amp) {
    const auto& md = chladni_modes();
    std::fill(p_->cur.begin(), p_->cur.end(), 0.0f);
    std::fill(p_->tgt.begin(), p_->tgt.end(), 0.0f);
    for (size_t i = 0; i < mn.size(); ++i)
        for (size_t k = 0; k < md.size(); ++k)
            if (md[k].m == mn[i].first && md[k].n == mn[i].second) { p_->cur[k] = p_->tgt[k] = i < amp.size() ? amp[i] : 1.0f; }
    p_->have_target = false;   // (the figure stays as set until sound arrives)
    p_->rebuild_active();
}

} // namespace muisc

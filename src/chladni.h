#pragma once
// Chladni figures from sound (the "Chladni" visual: the fifth picture of the lyrics field next to the sphere, the oscilloscope, the
// spectrogram and MilkDrop; full-screen view, options overlay and its own window like the oscilloscope).
//
// The physics is Chladni's: a square plate vibrating in the standing-wave mode (m, n) has the displacement
//     z(x, y) = cos(m pi x) cos(n pi y) - cos(n pi x) cos(m pi y)          x, y in [-1, 1]
// (the classic closed form that the textbook figures follow; a mode's eigenvalue is m^2 + n^2, and the plate's pitch grows with it).
// Sand on the plate is shaken off the antinodes and rests on the nodal lines, where z = 0 -- which is what the picture shows.
//
// The sound drives the figure the way a plate would be driven by it: ChladniEngine::analyse() takes the newest audio, finds the
// strongest spectral peaks (up to `voices`) and maps each to a mode by its pitch (the higher the note, the finer the figure; a pitch
// between two modes is shared between both, so a gliding voice morphs the figure smoothly). The mode amplitudes follow the music with
// an attack and release (`morph`), the figure of a silent moment stays, and the loudness shakes the sand (`agitation`).
//
// Shapes: a mode (m, n) of the plate is z = cos(m pi x) cos(n pi y) + b cos(n pi x) cos(m pi y). b = -1 is the classic figure (what the
// closed form above gives); a real plate can vibrate with any mix b of its two degenerate standing waves, and the figure changes its whole
// shape with it (crosses, diamonds, rings, stars, grids). "shifting" lets b of every mode wander (b = cos(phase)): slowly with the music's loudness,
// and a glide of the pitch turns the phases, so the shapes follow the melody. "classic" keeps b = -1.
//
// The plate is drawn as sand: grains that run down the gradient of z^2 and hop about where the plate shakes, so they pile up along the nodal
// lines like real sand (and jump when the music is loud).
//
// Output is the same kind the oscilloscope delivers (brightness 0..255 plus a "hue" 0..255 per pixel), so the terminal pictures
// (Kitty / Sixel), the braille cells, the palettes, the gradient and the video effects work on it unchanged.
#include <array>
#include <cstdint>
#include <iosfwd>
#include <string>
#include <vector>

namespace muisc {

// What differs between the two ways to draw (image / braille): the rows below are kept once for each. The braille grid has a few dozen dots
// where the image has hundreds of pixels, so it wants fewer grains, thinner lines, less glow and its own dot threshold.
struct ChladniLook {
    int grains = 25000;
    int line_width = 25;
    int glow = 10;
    int persist = 25;
    int palette = 0;
    int frame_rate = 30;
    int threshold = 40;     // braille: brightness (%) a dot needs to light
    int fx = 0;
    bool fx_on = true;
    int dither = 0;
};

struct ChladniSettings {
    int style = 1;          // 0 = braille, 1 = image (Kitty graphics / Sixel; braille where the terminal has neither)
    int shape = 1;          // 0 = classic: every mode keeps the same antisymmetric pattern (the cross-like figures); 1 = shifting: the mix of each mode's two standing waves drifts, so the figure changes its shape
    int grains = 60000;     // sand: number of grains, 5000 .. 200000 (steps of 5000)
    int voices = 4;         // how many spectral peaks drive the plate at once, 1 .. 8
    int morph = 50;         // 0 .. 100 %: how quickly the figure follows the music (0 = slow and calm, 100 = at once)
    int agitation = 50;     // 0 .. 100 %: how much loudness shakes the sand (and thickens the lines)
    int line_width = 40;    // 10 .. 100 %: width of the nodal lines / how tight the sand lies on them
    int glow = 60;          // 0 .. 100 %: bloom around the figure
    int persist = 30;       // 0 .. 95 %: afterglow (a grain leaves a short trail)
    int min_freq = 55;      // Hz: the lowest pitch that is mapped (the simplest figure)
    int max_freq = 3520;    // Hz: the highest pitch that is mapped (the finest figure)
    int complexity = 16;    // highest mode number, 6 .. 24 (the finest figure has about this many lines across)
    int win_res = 800;      // the extra window's picture: pixels across (4:3); the window scales it to its own size -- 640 | 800 | 1024 | 1280
    int layout = 0;         // 0 = one plate (square, in the middle), 1 = fill: the plate repeats (mirrored) to fill the whole picture
    int palette = 0;        // the oscilloscope's palettes: 0 = the VIZ gradient laid over the picture from left to right, the others by distance from the centre
    int frame_rate = 30;    // screen refresh while this visual is shown: 30 | 45 | 60 | 90 | 120 | 165 fps
    int threshold = 28;     // braille: brightness (%) a dot needs to light, 1 .. 100
    // The video effect over the picture (the same effects as the video's and MilkDrop's): off keeps the choice.
    int fx = 0;             // video_fx.h effect number (0 = none)
    bool fx_on = true;      // Use Effect
    int dither = 0;         // dither pattern for the looks that dither (0 = auto, see video_fx.h)
    // The rows that differ between the two styles (figure, grains, line width, glow, afterglow, colors, frame rate, dot threshold, effect, dither) hold
    // the values of the style in `style` (the code reads them as before); `alt` holds those of the other style. chladni_set_style() swaps them.
    ChladniLook alt;
};
void chladni_set_style(ChladniSettings& s, int style);   // 0 braille, 1 image: the style's own values move into the rows

enum ChladniRow { kChDisplay, kChStyle, kChShape, kChGrains, kChVoices, kChMorph, kChAgitation, kChLineWidth, kChGlow, kChPersist,
                  kChMinFreq, kChMaxFreq, kChComplexity, kChLayout, kChPalette, kChFrameRate, kChThreshold, kChUseFx, kChFx, kChDither, kChWinRes,
                  kChladniRowCount };
// The rows the overlay shows (after "Display"): grains only for sand, line width only for lines, the dot threshold only for braille.
bool chladni_row_visible(const ChladniSettings& s, int row);
std::vector<int> chladni_visible_rows(const ChladniSettings& s);
const char* chladni_row_label(int row);
std::string chladni_row_value(const ChladniSettings& s, int row);   // kChDisplay is the caller's; the effect rows are the caller's too (it has the names)
void chladni_adjust(ChladniSettings& s, int row, int dir);          // not the effect rows (the effect list is the caller's)
// Every value a row can take, in order (for the Settings screen's pick lists) and a row set from its text; false when the text is not one of them.
std::vector<std::string> chladni_row_options(int row);
bool chladni_row_set(ChladniSettings& s, int row, const std::string& text);
void chladni_reset(ChladniSettings& s);                             // the defaults (the style stays)
// config keys Chladni<Name>=; true = the key was one of them
bool chladni_config_key(ChladniSettings& s, const std::string& key, const std::string& value);
void chladni_config_write(std::ostream& out, const ChladniSettings& s, const char* comment_prefix, const char* key_prefix = "Chladni");

// The modes (m, n) with 1 <= m < n <= max_n, by eigenvalue m^2 + n^2 (the simplest first).
struct ChladniMode { int m, n; };
const std::vector<ChladniMode>& chladni_modes();
// Position (index, fractional) in chladni_modes() for a pitch, and the mode pair nearest to it; the figure of a note is always the same.
double chladni_mode_pos(double hz, const ChladniSettings& s);

class ChladniEngine {
public:
    struct Cell {
        uint8_t braille = 0;                 // U+2800 dot pattern, 0 = empty cell
        uint8_t level = 0;                   // 0..255 brightness of the brightest subpixel
        std::array<uint8_t, 8> sub{};        // brightness per subpixel (index = row * 2 + column)
        uint8_t hue = 0;                     // 0..255 colour index of the cell
    };
    ChladniEngine();
    ~ChladniEngine();
    ChladniEngine(const ChladniEngine&) = delete;
    ChladniEngine& operator=(const ChladniEngine&) = delete;
    void reset();
    // The newest `n` mono samples (n up to 8192; fewer are zero-padded) at `rate`, `dt` seconds since the last call. Render thread.
    void analyse(const float* mono, size_t n, int rate, const ChladniSettings& s, double dt);
    // w x h picture: `level` = brightness 0..255 (bloom included), `hue` = colour index 0..255 (the palette decides; 0 = left to right, filled by the caller).
    void render_image(int w, int h, const ChladniSettings& s, double dt, std::vector<uint8_t>& level, std::vector<uint8_t>& hue);
    // `cols` x `rows` braille cells (2 x 4 dots each).
    std::vector<std::vector<Cell>> render(int cols, int rows, const ChladniSettings& s, double dt);
    float loudness() const { return level_; }                 // smoothed 0 .. 1
    int active_modes() const;                                 // how many modes make the figure now
    std::string describe() const;                             // "2/7 + 5/8 ..." for the big view's caption
    double dominant_hz() const { return dominant_hz_; }
    // For tests: the displacement of the current figure at (x, y) in plate units, and the sand's mean |z| / rms(z) (a uniform spread gives about 0.8).
    double field_at(double x, double y) const;
    double sand_nodal_ratio() const;
    void set_modes_for_test(const std::vector<std::pair<int, int>>& mn, const std::vector<float>& amp);
private:
    struct Impl;
    Impl* p_;
    float level_ = 0.0f;
    double dominant_hz_ = 0.0;
};

} // namespace muisc

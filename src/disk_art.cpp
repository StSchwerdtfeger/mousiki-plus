// The ASCII disk: draws the spinning disk of the player as braille dots, rotating it by an angle and
// converting the dots to terminal cells.
#include "disk_art.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace mousiki {

namespace {


// Braille dot layout:
//   1 4
//   2 5
//   3 6
//   7 8
// Unicode Braille: U+2800 + dot bitmask

uint32_t decodeUTF8(const std::string& s, size_t& i) {
    unsigned char c = static_cast<unsigned char>(s[i]);
    if (c < 0x80) {
        ++i;
        return c;
    }
    if ((c & 0xE0) == 0xC0) {
        uint32_t r = ((c & 0x1F) << 6) | (static_cast<unsigned char>(s[i + 1]) & 0x3F);
        i += 2;
        return r;
    }
    if ((c & 0xF0) == 0xE0) {
        uint32_t r = ((c & 0x0F) << 12) | ((static_cast<unsigned char>(s[i + 1]) & 0x3F) << 6) | (static_cast<unsigned char>(s[i + 2]) & 0x3F);
        i += 3;
        return r;
    }
    uint32_t r = ((c & 0x07) << 18) | ((static_cast<unsigned char>(s[i + 1]) & 0x3F) << 12) | ((static_cast<unsigned char>(s[i + 2]) & 0x3F) << 6) |
        (static_cast<unsigned char>(s[i + 3]) & 0x3F);
    i += 4;
    return r;
}

bool brailleDots(uint32_t cp, bool dots[4][2]) {
    if (cp < 0x2800 || cp > 0x28FF) return false;
    uint8_t bits = static_cast<uint8_t>(cp - 0x2800);
    dots[0][0] = bits & (1 << 0);
    dots[1][0] = bits & (1 << 1);
    dots[2][0] = bits & (1 << 2);
    dots[0][1] = bits & (1 << 3);
    dots[1][1] = bits & (1 << 4);
    dots[2][1] = bits & (1 << 5);
    dots[3][0] = bits & (1 << 6);
    dots[3][1] = bits & (1 << 7);
    return true;
}

std::string encodeBraille(bool dots[4][2]) {
    uint8_t bits = 0;
    if (dots[0][0]) bits |= 1 << 0;
    if (dots[1][0]) bits |= 1 << 1;
    if (dots[2][0]) bits |= 1 << 2;
    if (dots[0][1]) bits |= 1 << 3;
    if (dots[1][1]) bits |= 1 << 4;
    if (dots[2][1]) bits |= 1 << 5;
    if (dots[3][0]) bits |= 1 << 6;
    if (dots[3][1]) bits |= 1 << 7;

    uint32_t cp = 0x2800 + bits;
    std::string out;
    out += static_cast<char>(0xE0 | (cp >> 12));
    out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
    out += static_cast<char>(0x80 | (cp & 0x3F));
    return out;
}

// The circular artwork from beta-ui.txt's disk rotation demo.
const char* kSourceArt = "⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⢀⣀⣠⣤⣤⣤⣤⣄⣀⡀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀\n"
                         "⠀⠀⠀⠀⠀⠀⠀⣠⣴⣾⣿⣿⣿⣿⣿⣿⣿⣿⣿⠃⠀⠀⢀⠀⠀⠀⠀⠀⠀⠀\n"
                         "⠀⠀⠀⠀⢀⣴⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⡏⠀⠀⣠⣿⣿⣦⡀⠀⠀⠀⠀\n"
                         "⠀⠀⠀⣠⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⠁⠀⣴⣿⣿⣿⣿⣿⣄⠀⠀⠀\n"
                         "⠀⠀⣰⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⡿⠿⠿⢿⠃⢀⣾⣿⣿⣿⣿⣿⣿⣿⣆⠀⠀\n"
                         "⠀⢰⣿⣿⣿⣿⣿⣿⣿⣿⡿⠋⣡⣤⣶⣶⣤⣄⠘⢿⣿⣿⣿⣿⣿⣿⣿⣿⡆⠀\n"
                         "⠀⣾⣿⣿⣿⣿⣿⣿⣿⡿⠀⣾⣿⠟⠉⠉⠻⣿⣷⠀⢿⣿⣿⣿⣿⣿⣿⣿⣷⠀\n"
                         "⠀⣿⣿⣿⣿⣿⣿⣿⣿⡇⢸⣿⡇⠀⠀⠀⠀⢸⣿⡇⢸⣿⣿⣿⣿⣿⣿⣿⣿⠀\n"
                         "⠀⠿⠿⠟⠛⠛⢉⣉⣡⡤⠀⢿⣿⣤⣀⣀⣤⣿⡿⠀⣾⣿⣿⣿⣿⣿⣿⣿⡿⠀\n"
                         "⠀⠀⣤⣴⣶⡿⠟⢋⣡⣶⣶⣄⠙⠛⠿⠿⠛⠋⣠⣾⣿⣿⣿⣿⣿⣿⣿⣿⠇⠀\n"
                         "⠀⠀⠙⠋⢁⣠⣶⣿⣿⣿⣿⣿⣿⣷⣶⣶⣾⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⠏⠀⠀\n"
                         "⠀⠀⠀⠰⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⠏⠀⠀⠀\n"
                         "⠀⠀⠀⠀⠈⠻⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⠟⠁⠀⠀⠀⠀\n"
                         "⠀⠀⠀⠀⠀⠀⠈⠙⠻⢿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⡿⠟⠋⠁⠀⠀⠀⠀⠀⠀\n"
                         "⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠈⠉⠙⛛⛛⛛⛛⛛⠉⠁⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀";

std::vector<std::string> split_lines(const std::string& source) {
    std::vector<std::string> lines;
    size_t start = 0;
    while (start <= source.size()) {
        size_t end = source.find('\n', start);
        if (end == std::string::npos) {
            lines.push_back(source.substr(start));
            break;
        }
        lines.push_back(source.substr(start, end - start));
        start = end + 1;
    }
    return lines;
}

} // namespace

DiskArt::DiskArt() {
    std::vector<std::string> lines = split_lines(kSourceArt);

    height_ = static_cast<int>(lines.size());
    width_ = 0;
    for (const auto& line : lines) {
        int cells = 0;
        for (size_t i = 0; i < line.size();) {
            decodeUTF8(line, i);
            ++cells;
        }
        width_ = std::max(width_, cells);
    }

    for (int row = 0; row < height_; ++row) {
        int col = 0;
        for (size_t i = 0; i < lines[row].size();) {
            uint32_t cp = decodeUTF8(lines[row], i);
            bool b[4][2]{};
            if (brailleDots(cp, b)) {
                for (int dy = 0; dy < 4; ++dy) {
                    for (int dx = 0; dx < 2; ++dx) {
                        if (!b[dy][dx]) continue;
                        dots_.push_back({col * 2.0 + dx, row * 4.0 + dy});
                    }
                }
            }
            ++col;
        }
    }
}

std::vector<unsigned char> DiskArt::dots(double angle, bool solid) const {
    const int pixelWidth = width_ * 2;
    const int pixelHeight = height_ * 4;
    std::vector<unsigned char> bitmap(static_cast<size_t>(pixelWidth) * pixelHeight, 0);
    const double cx = (pixelWidth - 1) / 2.0;
    const double cy = (pixelHeight - 1) / 2.0;
    const double c = std::cos(angle);
    const double s = std::sin(angle);
    if (solid) {   // backwards: where did the dot at this grid position come from? (the artwork at angle 0)
        std::vector<unsigned char> src(bitmap.size(), 0);
        for (const auto& p : dots_) src[static_cast<size_t>(p.y) * pixelWidth + static_cast<size_t>(p.x)] = 1;
        for (int ny = 0; ny < pixelHeight; ++ny)
            for (int nx = 0; nx < pixelWidth; ++nx) {
                const double x = nx - cx, y = ny - cy;
                const int sx = static_cast<int>(std::round(x * c + y * s + cx));
                const int sy = static_cast<int>(std::round(-x * s + y * c + cy));
                if (sx >= 0 && sx < pixelWidth && sy >= 0 && sy < pixelHeight)
                    bitmap[static_cast<size_t>(ny) * pixelWidth + nx] = src[static_cast<size_t>(sy) * pixelWidth + sx];
            }
        return bitmap;
    }
    for (const auto& p : dots_) {
        const double x = p.x - cx, y = p.y - cy;
        const int nx = static_cast<int>(std::round(x * c - y * s + cx));
        const int ny = static_cast<int>(std::round(x * s + y * c + cy));
        if (nx >= 0 && nx < pixelWidth && ny >= 0 && ny < pixelHeight) bitmap[static_cast<size_t>(ny) * pixelWidth + nx] = 1;
    }
    return bitmap;
}

std::vector<unsigned char> DiskArt::cells(double angle, bool solid) const {
    const int pixelWidth = width_ * 2;
    const std::vector<unsigned char> bitmap = dots(angle, solid);
    static const unsigned char kBit[4][2] = {{0x01, 0x08}, {0x02, 0x10}, {0x04, 0x20}, {0x40, 0x80}};   // (the Braille dot numbers)
    std::vector<unsigned char> out(static_cast<size_t>(width_) * height_, 0);
    for (int row = 0; row < height_; ++row)
        for (int col = 0; col < width_; ++col) {
            unsigned char bits = 0;
            for (int dy = 0; dy < 4; ++dy)
                for (int dx = 0; dx < 2; ++dx)
                    if (bitmap[static_cast<size_t>(row * 4 + dy) * pixelWidth + col * 2 + dx]) bits |= kBit[dy][dx];
            out[static_cast<size_t>(row) * width_ + col] = bits;
        }
    return out;
}

std::vector<DiskArt::RotatedDot> DiskArt::rotated_dots(double angle) const {
    const double cx = (width_ * 2 - 1) / 2.0;
    const double cy = (height_ * 4 - 1) / 2.0;
    const double c = std::cos(angle), s = std::sin(angle);
    std::vector<RotatedDot> out;
    out.reserve(dots_.size());
    for (const auto& p : dots_) {
        const double x = p.x - cx, y = p.y - cy;
        out.push_back({static_cast<float>(x * c - y * s + cx), static_cast<float>(x * s + y * c + cy)});
    }
    return out;
}

std::vector<std::string> DiskArt::frame(double angle) const {
    const int pixelWidth = width_ * 2;
    const int pixelHeight = height_ * 4;

    std::vector<std::vector<bool>> bitmap(pixelHeight, std::vector<bool>(pixelWidth, false));

    const double cx = (pixelWidth - 1) / 2.0;
    const double cy = (pixelHeight - 1) / 2.0;
    const double c = std::cos(angle);
    const double s = std::sin(angle);

    for (const auto& p : dots_) {
        double x = p.x - cx;
        double y = p.y - cy;
        // Clockwise in terminal coords (Y points down).
        double rx = x * c - y * s;
        double ry = x * s + y * c;
        int nx = static_cast<int>(std::round(rx + cx));
        int ny = static_cast<int>(std::round(ry + cy));
        if (nx >= 0 && nx < pixelWidth && ny >= 0 && ny < pixelHeight) { bitmap[ny][nx] = true; }
    }

    std::vector<std::string> result;
    result.reserve(height_);
    for (int row = 0; row < height_; ++row) {
        std::string line;
        for (int col = 0; col < width_; ++col) {
            bool dots[4][2]{};
            for (int dy = 0; dy < 4; ++dy) {
                for (int dx = 0; dx < 2; ++dx) {
                    int x = col * 2 + dx;
                    int y = row * 4 + dy;
                    if (x < pixelWidth && y < pixelHeight) dots[dy][dx] = bitmap[y][x];
                }
            }
            line += encodeBraille(dots);
        }
        result.push_back(std::move(line));
    }
    return result;
}

} // namespace mousiki

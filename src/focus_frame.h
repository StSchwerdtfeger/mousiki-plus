#pragma once
// Settings -> PANE FOCUS "Focus Highlight": the frame of the pane that has the keys is drawn in the focus colour. Works on finished lines: every
// border colour that stands directly in front of a frame glyph is swapped for the focus colour, so what is inside the pane keeps its colours.
#include <string>
#include <vector>

namespace mousiki {

inline void focus_frame(std::string& line, const std::vector<std::string>& border_escs, const std::string& focus_esc, const std::vector<std::string>& glyphs) {
    if (focus_esc.empty()) return;
    std::string out;
    size_t i = 0;
    while (i < line.size()) {
        bool done = false;
        for (const std::string& b : border_escs) {
            if (b.empty() || line.compare(i, b.size(), b) != 0) continue;
            for (const std::string& g : glyphs)
                if (!g.empty() && line.compare(i + b.size(), g.size(), g) == 0) {
                    out += focus_esc;
                    i += b.size();
                    done = true;
                    break;
                }
            if (done) break;
        }
        if (!done) out += line[i++];
    }
    line.swap(out);
}

} // namespace mousiki

#pragma once
// The ffmpeg calls that write a file again with its streams copied (saving tags, cutting chapters). In one header so that the tests
// run exactly what the program runs.
#include <cctype>
#include <string>
#include <vector>

namespace mousiki {

// "ffmpeg ... -i <in> -map 0 -map -0:d": every stream (also the embedded cover) but no data streams. An .m4b keeps the titles of its
// chapters in such a stream, which ffmpeg cannot write back ("could not write header"); the chapters themselves are copied anyway.
inline std::vector<std::string> ffmpeg_copy_input(const std::string& in, const std::vector<std::string>& before_input = {}) {
    std::vector<std::string> cmd = {"ffmpeg", "-y", "-v", "error"};
    cmd.insert(cmd.end(), before_input.begin(), before_input.end());
    cmd.insert(cmd.end(), {"-i", in, "-map", "0", "-map", "-0:d"});
    return cmd;
}

// The codec part of a cut. A copied FLAC part would still say the length of the whole file in its header, so FLAC is encoded anew
// (lossless); everything else is copied.
inline std::vector<std::string> ffmpeg_cut_codec(const std::string& in) {
    std::string ext = in.size() > 5 ? in.substr(in.size() - 5) : in;
    for (char& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    std::vector<std::string> cmd = {"-map_chapters", "-1", "-map_metadata", "0", "-c", "copy"};
    if (ext == ".flac") cmd.insert(cmd.end(), {"-c:a", "flac"});
    return cmd;
}

} // namespace mousiki

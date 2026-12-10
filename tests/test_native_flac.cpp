// The length of a FLAC file comes from its STREAMINFO block (native_duration.h): 20 bits of sample rate, 3 of channels, 5 of bits per sample, then 36 bits of
// the number of samples. The fields were once read one byte too early, so the lengths shown were wrong.
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>

#include "native_duration.h"
#include "test_framework.h"

using namespace mousiki;
namespace fs = std::filesystem;

namespace {
fs::path flac_with(const fs::path& dir, const char* name, uint32_t rate, uint32_t channels, uint32_t bits, uint64_t samples) {
    std::string s = "fLaC";
    s += std::string("\x80\x00\x00\x22", 4);   // the last metadata block, STREAMINFO, 34 bytes
    s += std::string("\x10\x00\x10\x00", 4);   // minimum and maximum block size 4096
    s += std::string(6, '\0');                 // minimum and maximum frame size (unknown)
    const uint64_t packed = (uint64_t(rate) << 44) | (uint64_t(channels - 1) << 41) | (uint64_t(bits - 1) << 36) | samples;
    for (int i = 7; i >= 0; --i) s += static_cast<char>((packed >> (8 * i)) & 0xFF);
    s += std::string(16, '\x5A');   // the MD5 of the audio
    const fs::path p = dir / name;
    std::ofstream(p, std::ios::binary) << s;
    return p;
}
}  // namespace

TEST(native_flac_duration_is_the_samples_divided_by_the_rate) {
    mt::TempHome home;
    CHECK_EQ(probe_duration_native(flac_with(home.path(), "a.flac", 44100, 2, 16, 44100ull * 215)), 215u);   // 3:35
    CHECK_EQ(probe_duration_native(flac_with(home.path(), "b.flac", 96000, 2, 24, 96000ull * 61 + 500)), 61u);
    CHECK_EQ(probe_duration_native(flac_with(home.path(), "c.flac", 48000, 1, 16, 48000ull * 7200)), 7200u);   // two hours
    CHECK_EQ(probe_duration_native(flac_with(home.path(), "d.flac", 44100, 2, 16, (1ull << 34) + 44100ull * 3)),
             uint32_t(((1ull << 34) + 44100ull * 3) / 44100));   // samples above 32 bits
}

#pragma once
// The radio's timeshift buffer and the sizes of a recording's WAV header. In a header of their own so that the tests can fill a
// buffer that cannot be written and check a recording of more than 4 GB.
#include "path_utf8.h"
#include <algorithm>
#include <atomic>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <mutex>
#include <string>
#include <vector>

namespace mousiki::radio {

inline constexpr int kRate = 48000;
inline constexpr int kChannels = 2;

// The data size a WAV header can hold: a longer recording gets the largest value (never a wrapped, small one).
inline uint32_t wav_data_bytes(long long frames) {
    const uint64_t bytes = static_cast<uint64_t>(std::max(0LL, frames)) * kChannels * 2;
    return static_cast<uint32_t>(std::min<uint64_t>(bytes, 0xFFFFFFFFu - 36u));
}

// ---------------------------------------------------------------------------
// Timeshift store: the last N minutes of the tuned station as 16-bit stereo PCM in a ring FILE on disk
// (~/.cache/mousiki/radio_timeshift.pcm; 48 kHz * 4 bytes = 11.5 MB per minute, so 30 min = 345 MB). On disk rather
// than in memory so a long buffer costs no RAM, and the write rate (192 KB/s) is nothing for any disk. Frames are
// numbered from the first audio of the tune (`end` = frames written so far); the file keeps
// [max(0, end - cap), end). The worker writes, the timeshift feeder and the recorder read -- one FILE under a mutex,
// with a seek before every access.
// ---------------------------------------------------------------------------
struct TimeshiftStore {
    mutable std::mutex m;
    FILE* f = nullptr;
    std::string path;
    long long cap = 0;                    // frames the file holds
    std::atomic<long long> end{0};        // frames written since the tune
    unsigned gen = 0;                     // bumped by reset(): a stale worker's writes are refused
    std::vector<int16_t> scratch;
    // The first stream position that could not be written (a full disk): nothing from there on is read back. LLONG_MAX = all is well,
    // 0 = the file could not be opened at all (a missing or read-only folder).
    std::atomic<long long> bad_from{LLONG_MAX};
    bool failed() const { return bad_from.load() != LLONG_MAX; }

    bool open(const std::string& p, long long cap_frames) {
        std::lock_guard<std::mutex> lk(m);
        if (f) {
            std::fclose(f);
            f = nullptr;
        }
        path = p;
        cap = std::max<long long>(cap_frames, kRate * 60);
        std::error_code ec;
        std::filesystem::create_directories(mousiki::path_from_utf8(p).parent_path(), ec);
        f = mousiki::fopen_utf8(p, "w+b");
        end.store(0);
        bad_from.store(f ? LLONG_MAX : 0);
        return f != nullptr;
    }
    void close_and_remove() {
        std::lock_guard<std::mutex> lk(m);
        if (f) {
            std::fclose(f);
            f = nullptr;
        }
        std::error_code ec;
        if (!path.empty()) std::filesystem::remove(mousiki::path_from_utf8(path), ec);
    }
    unsigned reset() {
        std::lock_guard<std::mutex> lk(m);
        end.store(0);
        bad_from.store(f ? LLONG_MAX : 0);
        return ++gen;
    }
    long long oldest() const { return std::max<long long>(0, end.load() - cap); }
    // Appends `frames` (float stereo); false if `g` is stale.
    bool write(unsigned g, const float* in, size_t frames) {
        std::lock_guard<std::mutex> lk(m);
        if (g != gen) return false;
        if (!f || frames == 0) {
            if (g == gen) end.fetch_add(static_cast<long long>(frames));
            return true;
        }
        scratch.resize(frames * kChannels);
        for (size_t i = 0; i < scratch.size(); ++i) scratch[i] = static_cast<int16_t>(std::lround(std::clamp(in[i], -1.0f, 1.0f) * 32767.0f));
        long long pos = end.load();
        size_t done = 0;
        while (done < frames) {
            const long long slot = pos % cap;
            const size_t n = static_cast<size_t>(std::min<long long>(static_cast<long long>(frames - done), cap - slot));
            fseek_abs(slot);
            const size_t put = std::fwrite(scratch.data() + done * kChannels, sizeof(int16_t) * kChannels, n, f);
            if ((put != n || std::fflush(f) != 0) && !failed()) {
                bad_from.store(end.load());
                std::clearerr(f);
            }
            done += n;
            pos += static_cast<long long>(n);
        }
        end.store(pos);
        return true;
    }
    // Reads up to `frames` frames starting at stream position `abs` as raw 16-bit (the recorder) -- clamped to what is
    // still stored. Returns the frames read.
    size_t read_raw(long long abs, int16_t* out, size_t frames) {
        std::lock_guard<std::mutex> lk(m);
        if (!f) return 0;
        const long long o = std::max<long long>(0, end.load() - cap), e = std::min(end.load(), bad_from.load());
        if (abs < o || abs >= e) return 0;
        frames = static_cast<size_t>(std::min<long long>(static_cast<long long>(frames), e - abs));
        size_t done = 0;
        while (done < frames) {
            const long long slot = (abs + static_cast<long long>(done)) % cap;
            const size_t n = static_cast<size_t>(std::min<long long>(static_cast<long long>(frames - done), cap - slot));
            fseek_abs(slot);
            const size_t got = std::fread(out + done * kChannels, sizeof(int16_t) * kChannels, n, f);
            done += got;
            if (got < n) break;
        }
        return done;
    }
    size_t read(long long abs, float* out, size_t frames) {
        std::vector<int16_t> tmp(frames * kChannels);
        const size_t n = read_raw(abs, tmp.data(), frames);
        for (size_t i = 0; i < n * kChannels; ++i) out[i] = static_cast<float>(tmp[i]) / 32768.0f;
        return n;
    }

private:
    void fseek_abs(long long slot) {
        const long long byte = slot * static_cast<long long>(sizeof(int16_t) * kChannels);
#if defined(_WIN32)
        _fseeki64(f, byte, SEEK_SET);
#else
        fseeko(f, static_cast<off_t>(byte), SEEK_SET);
#endif
    }
};

} // namespace mousiki::radio

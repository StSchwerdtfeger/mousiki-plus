// What LISTEN records from on Windows (the list of sources, everything the computer plays, one program alone). The parts that need a
// sound card only check that they fail cleanly, unless MOUSIKI_AUDIO_TEST=1 (tools/test_windows.ps1 sets it on a real computer): then a
// quiet tone is played for a second and must arrive through both kinds of loopback.
#include "test_framework.h"

#ifdef _WIN32
#include "mic_capture.h"
#include "win_process_loopback.h"

#include "miniaudio.h"

#include <windows.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>
#include <vector>

using namespace mousiki;

namespace {
bool sound_card_test() {
    const char* e = std::getenv("MOUSIKI_AUDIO_TEST");
    return e && *e == '1';
}

struct Tone { // 440 Hz on the default output, while it lives
    ma_device device{};
    double phase = 0.0;
    bool playing = false;
    static void fill(ma_device* d, void* out, const void*, ma_uint32 frames) {
        auto* self = static_cast<Tone*>(d->pUserData);
        auto* o = static_cast<float*>(out);
        for (ma_uint32 i = 0; i < frames; ++i) {
            o[2 * i] = o[2 * i + 1] = static_cast<float>(0.2 * std::sin(self->phase));
            self->phase += 6.283185307179586 * 440.0 / d->sampleRate;
        }
    }
    Tone() {
        ma_device_config cfg = ma_device_config_init(ma_device_type_playback);
        cfg.playback.format = ma_format_f32;
        cfg.playback.channels = 2;
        cfg.dataCallback = fill;
        cfg.pUserData = this;
        if (ma_device_init(nullptr, &cfg, &device) != MA_SUCCESS) return;
        playing = ma_device_start(&device) == MA_SUCCESS;
        if (!playing) ma_device_uninit(&device);
    }
    ~Tone() {
        if (playing) ma_device_uninit(&device);
    }
};

// Another test of this program switches the silent stand-in device on for good (MOUSIKI_NULL_AUDIO=1): the sound card test needs the real
// one, so it is off while this lives.
struct RealAudio {
    std::string was;
    RealAudio() {
        const char* e = std::getenv("MOUSIKI_NULL_AUDIO");
        was = e ? e : "";
        _putenv_s("MOUSIKI_NULL_AUDIO", "");
    }
    ~RealAudio() { _putenv_s("MOUSIKI_NULL_AUDIO", was.c_str()); }
};

float loudest(MicCapture& capture) {
    std::vector<float> lr;
    float peak = 0.0f;
    for (int i = 0; i < 30; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        lr.clear();
        capture.read(lr);
        for (float v : lr) peak = std::max(peak, std::fabs(v));
    }
    return peak;
}
} // namespace

TEST(win_listen_list_starts_with_everything_and_names_are_clean) {
    std::string note;
    const auto list = list_capture_sources(note);
    if (list.empty()) return; // (a machine without any audio backend)
    CHECK(list.front().kind == CaptureSource::Kind::Output);
    for (const CaptureSource& s : list) {
        CHECK(!s.name.empty());
        for (char c : s.name) CHECK(static_cast<unsigned char>(c) >= 0x20); // (window titles are someone else's text)
        if (s.kind == CaptureSource::Kind::Window) CHECK(s.pid != 0 && s.pid != GetCurrentProcessId());
    }
    CHECK(!note.empty());
}

TEST(win_listen_a_process_that_is_not_there_fails_or_stops_cleanly) {
    StereoRing ring(4096);
    ProcessLoopback loopback;
    std::string error;
    const auto from = std::chrono::steady_clock::now();
    const bool ok = loopback.start(0xFFFFFFF0u, ring, error); // (Windows may accept it and record silence)
    CHECK(ok || !error.empty());
    loopback.stop();
    loopback.stop(); // (twice is fine)
    CHECK(std::chrono::steady_clock::now() - from < std::chrono::seconds(12));
}

TEST(win_listen_hears_a_tone_through_both_loopbacks) {
    if (!sound_card_test()) return;
    const RealAudio real;
    Tone tone;
    CHECK(tone.playing);
    if (!tone.playing) return;
    CaptureSource all;
    all.kind = CaptureSource::Kind::Output;
    all.name = "Everything this computer plays";
    MicCapture capture;
    std::string error;
    const bool everything = capture.start_source(all, 48000, error);
    if (!everything) std::printf("  everything: %s\n", error.c_str());
    CHECK(everything);
    if (everything) {
        const float heard = loudest(capture);
        std::printf("  everything: loudest sample %.3f\n", heard);
        CHECK(heard > 0.02f);
    }
    capture.stop();

    CaptureSource one;
    one.kind = CaptureSource::Kind::Window;
    one.pid = GetCurrentProcessId(); // (the tone is this program's own)
    one.name = "this test";
    const bool program = capture.start_source(one, 48000, error);
    if (!program) std::printf("  one program: %s\n", error.c_str());
    CHECK(program);
    if (program) {
        const float heard = loudest(capture);
        std::printf("  one program: loudest sample %.3f\n", heard);
        CHECK(heard > 0.02f);
    }
    capture.stop();
}
#endif

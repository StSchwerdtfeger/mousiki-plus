#pragma once
// Sound coming INTO Mousiki through miniaudio: the microphone of the creator (the ^ overlay) and the sources of LISTEN (CTRL+a: what the computer
// plays, one window of it, an input),
// delivered to the UI thread as interleaved stereo frames. A mono microphone arrives as the same signal on both channels.
#include <atomic>
#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace mousiki {

// A lock-free ring of stereo frames (interleaved L, R) for ONE producer thread (the audio callback) and ONE consumer (the UI).
// The producer never waits: when the consumer is too slow the newest frames are dropped and counted.
class StereoRing {
public:
    explicit StereoRing(size_t frames);
    size_t write(const float* lr, size_t frames);   // producer; returns the frames stored
    size_t read(float* lr, size_t max_frames);      // consumer; returns the frames copied
    size_t available() const;                       // frames waiting
    size_t dropped() const { return dropped_.load(std::memory_order_relaxed); }
    size_t capacity() const { return cap_ - 1; }

private:
    std::vector<float> buf_;
    size_t cap_;                                    // frames in buf_ (one stays free to tell full from empty)
    std::atomic<size_t> w_{0}, r_{0};
    std::atomic<size_t> dropped_{0};
};

// What LISTEN can be fed from.
struct CaptureSource {
    enum class Kind { Output, Window, Input }; // everything the computer plays, one program's window, a recording device
    Kind kind = Kind::Input;
    std::string name;     // as the list shows it
    std::string device;   // the recording device's name (Input, and Output where that is a "monitor" device); else empty
    unsigned long pid = 0; // Window: the process (with its child processes) whose sound is taken
    unsigned long long window = 0; // Window: its handle, for the picture (0: none)
};
// The sources on this computer. Windows: everything, every window with a title, the inputs. Linux (PulseAudio / PipeWire): everything (the
// monitor of the default output), the other monitors and inputs. macOS has no way to record its output: the inputs, among them a virtual
// device such as BlackHole. `note` gets a line for the list when something a user may look for is missing.
std::vector<CaptureSource> list_capture_sources(std::string& note);
// The size of a listed window's content (false: gone, or minimised).
bool capture_window_size(unsigned long long window, int& w, int& h);

class MicCapture {
public:
    MicCapture();
    ~MicCapture();
    MicCapture(const MicCapture&) = delete;
    MicCapture& operator=(const MicCapture&) = delete;
    // Opens the default microphone at about `rate` Hz and starts capturing. False with a short reason in `error` (no device,
    // access refused ...).
    bool start(int rate, std::string& error);
    // The same for a source of list_capture_sources().
    bool start_source(const CaptureSource& src, int rate, std::string& error);
    void stop();
    bool running() const;
    int rate() const;                                // the rate of the frames read() gives (after start())
    std::string device_name() const;
    // New frames since the last call, interleaved L/R, appended to `out` (at most `max_frames`). Returns the frames added.
    size_t read(std::vector<float>& out, size_t max_frames = 1u << 16);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace mousiki

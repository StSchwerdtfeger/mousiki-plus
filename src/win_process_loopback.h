#pragma once
// Windows only: the sound of ONE program (and of the processes it started), for LISTEN. miniaudio has a setting for it
// (wasapi.loopbackProcessID) but opens the virtual loopback device the way it opens a real one, which desktop Windows refuses; the
// device can only be activated with ActivateAudioInterfaceAsync, as done here (Windows 10 build 20348 / Windows 11 and newer).
#ifdef _WIN32
#include <atomic>
#include <set>
#include <string>
#include <thread>

namespace mousiki {

class StereoRing;

// The processes that have opened a sound output (their audio sessions), with the programs that started them: a browser plays from
// a helper process, and it is the parent that has the window.
std::set<unsigned long> audio_program_pids();

class ProcessLoopback {
public:
    static constexpr int kRate = 44100;
    ProcessLoopback() = default;
    ~ProcessLoopback() { stop(); }
    ProcessLoopback(const ProcessLoopback&) = delete;
    ProcessLoopback& operator=(const ProcessLoopback&) = delete;
    // Captures process `pid` into `ring` (stereo, kRate) on a thread of its own. False with the reason in `error`.
    bool start(unsigned long pid, StereoRing& ring, std::string& error);
    void stop();

private:
    std::thread thread_;
    std::atomic<bool> quit_{false};
};

} // namespace mousiki
#endif

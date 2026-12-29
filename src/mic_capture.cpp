// Microphone input for the visualisations: a lock-free stereo ring buffer that the capture thread
// fills and the visualisers read.
#include "mic_capture.h"
#include "window_capture.h"
#include "audio_backend.h"
#include "win_process_loopback.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <set>

#include "miniaudio.h"

#include <cstdlib>
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace mousiki {

StereoRing::StereoRing(size_t frames) : buf_((frames + 1) * 2, 0.0f), cap_(frames + 1) {}

size_t StereoRing::available() const {
    const size_t w = w_.load(std::memory_order_acquire), r = r_.load(std::memory_order_acquire);
    return (w + cap_ - r) % cap_;
}

size_t StereoRing::write(const float* lr, size_t frames) {
    const size_t w = w_.load(std::memory_order_relaxed), r = r_.load(std::memory_order_acquire);
    const size_t free_frames = (r + cap_ - w - 1) % cap_;
    const size_t n = std::min(frames, free_frames);
    if (n < frames) dropped_.fetch_add(frames - n, std::memory_order_relaxed);
    const size_t first = std::min(n, cap_ - w);
    std::memcpy(&buf_[w * 2], lr, first * 2 * sizeof(float));
    if (n > first) std::memcpy(&buf_[0], lr + first * 2, (n - first) * 2 * sizeof(float));
    w_.store((w + n) % cap_, std::memory_order_release);
    return n;
}

size_t StereoRing::read(float* lr, size_t max_frames) {
    const size_t r = r_.load(std::memory_order_relaxed), w = w_.load(std::memory_order_acquire);
    const size_t avail = (w + cap_ - r) % cap_;
    const size_t n = std::min(max_frames, avail);
    const size_t first = std::min(n, cap_ - r);
    std::memcpy(lr, &buf_[r * 2], first * 2 * sizeof(float));
    if (n > first) std::memcpy(lr + first * 2, &buf_[0], (n - first) * 2 * sizeof(float));
    r_.store((r + n) % cap_, std::memory_order_release);
    return n;
}

struct MicCapture::Impl {
    StereoRing ring{1u << 17};      // about 3 s at 44.1 kHz
    ma_device device{};
    ma_context context{}; // (only for a device chosen by name: it has to live as long as the device)
    bool own_context = false;
    bool started = false;
#ifdef _WIN32
    ProcessLoopback process; // one program's sound (instead of a miniaudio device)
    bool process_capture = false;
#endif
    int rate = 44100;
    std::string name;
    static void callback(ma_device* dev, void*, const void* input, ma_uint32 frames) {
        auto* self = static_cast<Impl*>(dev->pUserData);
        if (input && frames) self->ring.write(static_cast<const float*>(input), frames);
    }
};

MicCapture::MicCapture() : impl_(new Impl) {}
MicCapture::~MicCapture() { stop(); }

bool MicCapture::start(int rate, std::string& error) {
    stop();
    ma_device_config cfg = ma_device_config_init(ma_device_type_capture);
    cfg.capture.format = ma_format_f32;
    cfg.capture.channels = 2;                 // a mono microphone is duplicated by miniaudio
    cfg.sampleRate = static_cast<ma_uint32>(std::clamp(rate, 8000, 96000));
    cfg.dataCallback = Impl::callback;
    cfg.pUserData = impl_.get();
    const ma_result init = ma_device_init(nullptr, &cfg, &impl_->device);
    if (init != MA_SUCCESS) {
        error = std::string("no microphone could be opened (") + ma_result_description(init) + ")";
        return false;
    }
    const ma_result run = ma_device_start(&impl_->device);
    if (run != MA_SUCCESS) {
        ma_device_uninit(&impl_->device);
        error = std::string("the microphone could not be started (") + ma_result_description(run) + ")";
        return false;
    }
    impl_->started = true;
    impl_->rate = static_cast<int>(impl_->device.sampleRate);
    impl_->name = impl_->device.capture.name;
    float drain[512];
    while (impl_->ring.read(drain, 256) > 0) {}   // nothing from before
    return true;
}

void MicCapture::stop() {
#ifdef _WIN32
    if (impl_ && impl_->process_capture) {
        impl_->process.stop();
        impl_->process_capture = false;
        impl_->started = false;
    }
#endif
    if (impl_ && impl_->started) {
        ma_device_uninit(&impl_->device);
        impl_->started = false;
    }
    if (impl_ && impl_->own_context) {
        ma_context_uninit(&impl_->context);
        impl_->own_context = false;
    }
}

namespace {
bool null_audio() {
    const char* e = std::getenv("MOUSIKI_NULL_AUDIO");
    return e && *e == '1';
}
bool open_context(ma_context& ctx) {
    if (!null_audio()) return init_platform_audio_context(ctx);
    ma_backend nb[] = {ma_backend_null};
    return ma_context_init(nb, 1, nullptr, &ctx) == MA_SUCCESS;
}

#ifdef _WIN32
std::string utf8_of(const wchar_t* w) {
    const int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
    if (n <= 1) return {};
    std::string s(static_cast<size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w, -1, s.data(), n, nullptr, nullptr);
    s.resize(static_cast<size_t>(n) - 1);
    for (char& c : s)
        if (static_cast<unsigned char>(c) < 0x20) c = ' '; // (a title is someone else's text: no control characters reach the terminal)
    return s;
}
BOOL CALLBACK add_window(HWND hwnd, LPARAM arg) {
    auto& out = *reinterpret_cast<std::vector<CaptureSource>*>(arg);
    if (!IsWindowVisible(hwnd) || GetWindow(hwnd, GW_OWNER) || (GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_TOOLWINDOW)) return TRUE;
    wchar_t title[256] = {};
    if (GetWindowTextW(hwnd, title, 256) <= 0) return TRUE;
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (!pid || pid == GetCurrentProcessId()) return TRUE;
    std::string exe;
    if (HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid)) {
        wchar_t path[1024] = {};
        DWORD len = 1024;
        if (QueryFullProcessImageNameW(p, 0, path, &len)) {
            const wchar_t* base = path;
            for (const wchar_t* c = path; *c; ++c)
                if (*c == L'\\') base = c + 1;
            exe = utf8_of(base);
        }
        CloseHandle(p);
    }
    CaptureSource s;
    s.kind = CaptureSource::Kind::Window;
    s.pid = pid;
    s.window = static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(hwnd)); // (one row a window: the picture is per window)
    s.name = (exe.empty() ? std::string() : exe + ": ") + utf8_of(title);
    out.push_back(s);
    return TRUE;
}
#endif
} // namespace

std::vector<CaptureSource> list_capture_sources(std::string& note) {
    std::vector<CaptureSource> out;
    note.clear();
    const auto everything = [&](const std::string& device) {
        CaptureSource s;
        s.kind = CaptureSource::Kind::Output;
        s.name = "Everything this computer plays";
        s.device = device;
        out.insert(out.begin(), s);
    };
    ma_context ctx;
    if (!open_context(ctx)) {
        note = "no audio backend available";
        return out;
    }
    ma_device_info* play = nullptr;
    ma_device_info* rec = nullptr;
    ma_uint32 n_play = 0, n_rec = 0;
    std::string default_output;
    if (ma_context_get_devices(&ctx, &play, &n_play, &rec, &n_rec) == MA_SUCCESS) {
        for (ma_uint32 i = 0; i < n_play; ++i)
            if (play[i].isDefault) default_output = play[i].name;
        for (ma_uint32 i = 0; i < n_rec; ++i) {
            CaptureSource s;
            s.name = s.device = rec[i].name;
            out.push_back(s);
        }
    }
    ma_context_uninit(&ctx);
#ifdef _WIN32
    std::vector<CaptureSource> windows;
    EnumWindows(add_window, reinterpret_cast<LPARAM>(&windows));
    const std::set<unsigned long> audible = audio_program_pids(); // (a program without sound has nothing to show)
    windows.erase(std::remove_if(windows.begin(), windows.end(), [&](const CaptureSource& s) { return !audible.count(s.pid); }), windows.end());
    note = "A program is listed once it has played sound (r: look again).";
    out.insert(out.begin(), windows.begin(), windows.end());
    everything({});
#else
    // the monitor of the default output (PulseAudio / PipeWire), or a virtual device that carries the output (macOS)
    std::string monitor;
    for (const CaptureSource& s : out) {
        const bool mon = s.device.rfind("Monitor of ", 0) == 0;
        if (mon && (monitor.empty() || s.device == "Monitor of " + default_output)) monitor = s.device;
        else if (monitor.empty() && (s.device.find("BlackHole") != std::string::npos || s.device.find("Soundflower") != std::string::npos)) monitor = s.device;
    }
    if (null_audio()) everything({});
    if (null_audio() && std::getenv("MOUSIKI_FAKE_WINDOW")) { // (tests only: a window that shows a test picture)
        CaptureSource s;
        s.kind = CaptureSource::Kind::Window;
        s.window = 1;
        s.name = "test: a moving picture";
        out.insert(out.begin() + 1, s);
    }
    if (!null_audio() && !monitor.empty()) everything(monitor);
    else if (!null_audio())
        note = "To see what the computer plays, a device that records the output is needed (PulseAudio / PipeWire: a \"Monitor of\" device; "
               "macOS: a virtual device such as BlackHole).";
    // the windows, for their pictures (after "everything", which also gives their sound)
    std::vector<CaptureSource> windows;
    if (!null_audio() || std::getenv("MOUSIKI_TEST_WINDOWS")) list_picture_windows(windows); // (tests look for them only when asked)
    out.insert(out.begin() + (!out.empty() && out.front().kind == CaptureSource::Kind::Output ? 1 : 0), windows.begin(), windows.end());
#if defined(__linux__)
    if (std::getenv("WAYLAND_DISPLAY") && note.empty()) note = "Wayland: only the windows of X11 programs (XWayland) can be listed and shown.";
#endif
#endif
    return out;
}

bool capture_window_size(unsigned long long window, int& w, int& h) {
    if (window == 0) return false;
    if (null_audio() && std::getenv("MOUSIKI_FAKE_WINDOW")) {
        w = 640;
        h = 360;
        return true;
    }
#ifdef _WIN32
    const HWND hwnd = reinterpret_cast<HWND>(static_cast<uintptr_t>(window));
    RECT r{};
    if (!IsWindow(hwnd) || IsIconic(hwnd) || !GetClientRect(hwnd, &r) || r.right <= r.left || r.bottom <= r.top) return false;
    w = static_cast<int>(r.right - r.left);
    h = static_cast<int>(r.bottom - r.top);
    return true;
#else
    return picture_window_size(window, w, h);
#endif
}

bool MicCapture::start_source(const CaptureSource& src, int rate, std::string& error) {
    stop();
    bool loopback = false;
#ifdef _WIN32
    loopback = !null_audio() && src.kind != CaptureSource::Kind::Input;
    if (loopback && src.kind == CaptureSource::Kind::Window) {
        if (!impl_->process.start(src.pid, impl_->ring, error)) return false;
        impl_->process_capture = true;
        impl_->started = true;
        impl_->rate = ProcessLoopback::kRate;
        impl_->name = src.name;
        float old[512];
        while (impl_->ring.read(old, 256) > 0) {} // nothing from before
        return true;
    }
#endif
    ma_device_config cfg = ma_device_config_init(loopback ? ma_device_type_loopback : ma_device_type_capture);
    cfg.capture.format = ma_format_f32;
    cfg.capture.channels = 2;
    cfg.sampleRate = static_cast<ma_uint32>(std::clamp(rate, 8000, 96000));
    cfg.dataCallback = Impl::callback;
    cfg.pUserData = impl_.get();
    ma_device_id id;
    ma_result res = MA_SUCCESS;
    if (loopback) {
#ifdef _WIN32
        ma_backend wasapi[] = {ma_backend_wasapi};
        res = ma_device_init_ex(wasapi, 1, nullptr, &cfg, &impl_->device);
#endif
    } else {
        if (!open_context(impl_->context)) {
            error = "no audio backend available";
            return false;
        }
        impl_->own_context = true;
        if (!src.device.empty()) {
            ma_device_info* rec = nullptr;
            ma_uint32 n_rec = 0;
            bool found = false;
            if (ma_context_get_devices(&impl_->context, nullptr, nullptr, &rec, &n_rec) == MA_SUCCESS)
                for (ma_uint32 i = 0; i < n_rec && !found; ++i)
                    if (src.device == rec[i].name) {
                        id = rec[i].id;
                        cfg.capture.pDeviceID = &id;
                        found = true;
                    }
            if (!found) {
                error = "that device is not there any more";
                stop();
                return false;
            }
        }
        res = ma_device_init(&impl_->context, &cfg, &impl_->device);
    }
    if (res == MA_SUCCESS) {
        res = ma_device_start(&impl_->device);
        if (res != MA_SUCCESS) ma_device_uninit(&impl_->device);
    }
    if (res != MA_SUCCESS) {
        error = std::string(ma_result_description(res));
        stop();
        return false;
    }
    impl_->started = true;
    impl_->rate = static_cast<int>(impl_->device.sampleRate);
    impl_->name = src.name;
    float drain[512];
    while (impl_->ring.read(drain, 256) > 0) {} // nothing from before
    return true;
}

bool MicCapture::running() const { return impl_ && impl_->started; }
int MicCapture::rate() const { return impl_->rate; }
std::string MicCapture::device_name() const { return impl_->name; }

size_t MicCapture::read(std::vector<float>& out, size_t max_frames) {
    const size_t n = std::min(max_frames, impl_->ring.available());
    if (n == 0) return 0;
    const size_t at = out.size();
    out.resize(at + n * 2);
    return impl_->ring.read(out.data() + at, n);
}

} // namespace mousiki

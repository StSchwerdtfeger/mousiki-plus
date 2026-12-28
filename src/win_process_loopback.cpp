// win_process_loopback.cpp
// See win_process_loopback.h. Follows Microsoft's "ApplicationLoopback" sample.
#include "win_process_loopback.h"

#ifdef _WIN32
#include "mic_capture.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <audioclient.h>
#include <audiopolicy.h>
#include <mmdeviceapi.h>
#include <objbase.h>
#include <tlhelp32.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cwchar>
#include <future>
#include <map>
#include <vector>

namespace mousiki {

namespace {

template <class T> struct Com { // (releases what it holds)
    T* p = nullptr;
    Com() = default;
    Com(const Com&) = delete;
    Com& operator=(const Com&) = delete;
    ~Com() {
        if (p) p->Release();
    }
    T* operator->() const { return p; }
    void** out() { return reinterpret_cast<void**>(&p); }
};

// AUDIOCLIENT_ACTIVATION_PARAMS, written out here (older SDKs do not have the header)
struct LoopbackActivation {
    int type;  // 1 = process loopback
    DWORD pid;
    int mode;  // 0 = this process and the ones it started
};

class Activated final : public IActivateAudioInterfaceCompletionHandler, public IAgileObject {
public:
    HANDLE done = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** out) override {
        if (iid == __uuidof(IUnknown) || iid == __uuidof(IActivateAudioInterfaceCompletionHandler))
            *out = static_cast<IActivateAudioInterfaceCompletionHandler*>(this);
        else if (iid == __uuidof(IAgileObject)) *out = static_cast<IAgileObject*>(this);
        else {
            *out = nullptr;
            return E_NOINTERFACE;
        }
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs_; }
    ULONG STDMETHODCALLTYPE Release() override {
        const ULONG n = --refs_;
        if (n == 0) delete this;
        return n;
    }
    HRESULT STDMETHODCALLTYPE ActivateCompleted(IActivateAudioInterfaceAsyncOperation*) override {
        SetEvent(done);
        return S_OK;
    }

private:
    ~Activated() { CloseHandle(done); }
    std::atomic<ULONG> refs_{1};
};

std::string failed(const char* what, HRESULT hr) {
    char buf[96];
    std::snprintf(buf, sizeof buf, "%s failed (0x%08lX)", what, static_cast<unsigned long>(hr));
    return buf;
}

// the audio client of the process, initialised; "" or the reason
std::string open_client(unsigned long pid, Com<IAudioClient>& client) {
    using ActivateFn = HRESULT(WINAPI*)(LPCWSTR, REFIID, PROPVARIANT*, IActivateAudioInterfaceCompletionHandler*, IActivateAudioInterfaceAsyncOperation**);
    const HMODULE dll = LoadLibraryW(L"Mmdevapi.dll"); // (kept loaded)
    const auto activate = dll ? reinterpret_cast<ActivateFn>(reinterpret_cast<void*>(GetProcAddress(dll, "ActivateAudioInterfaceAsync"))) : nullptr;
    if (!activate) return "this Windows cannot record one program alone";

    LoopbackActivation params{1, static_cast<DWORD>(pid), 0};
    PROPVARIANT var{};
    var.vt = VT_BLOB;
    var.blob.cbSize = sizeof params;
    var.blob.pBlobData = reinterpret_cast<BYTE*>(&params);

    Com<Activated> handler;
    handler.p = new Activated;
    Com<IActivateAudioInterfaceAsyncOperation> op;
    HRESULT hr = activate(L"VAD\\Process_Loopback", __uuidof(IAudioClient), &var, handler.p, &op.p);
    if (FAILED(hr)) return failed("activating", hr);
    if (WaitForSingleObject(handler->done, 5000) != WAIT_OBJECT_0) return "Windows did not answer";
    HRESULT result = E_FAIL;
    Com<IUnknown> unknown;
    hr = op->GetActivateResult(&result, &unknown.p);
    if (FAILED(hr) || FAILED(result) || !unknown.p) return failed("activating", FAILED(hr) ? hr : result);
    hr = unknown->QueryInterface(__uuidof(IAudioClient), client.out());
    if (FAILED(hr)) return failed("activating", hr);

    WAVEFORMATEX wf{};
    wf.wFormatTag = WAVE_FORMAT_PCM;
    wf.nChannels = 2;
    wf.nSamplesPerSec = ProcessLoopback::kRate;
    wf.wBitsPerSample = 16;
    wf.nBlockAlign = 4;
    wf.nAvgBytesPerSec = wf.nSamplesPerSec * wf.nBlockAlign;
    hr = client->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK | AUDCLNT_STREAMFLAGS_EVENTCALLBACK | AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM,
                            200000, 0, &wf, nullptr);
    return FAILED(hr) ? failed("opening the stream", hr) : std::string();
}

void capture(unsigned long pid, StereoRing& ring, const std::atomic<bool>& quit, std::promise<std::string>& ready) {
    const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    const HANDLE event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    {
        Com<IAudioClient> client;
        Com<IAudioCaptureClient> reader;
        std::string error = open_client(pid, client);
        if (error.empty()) {
            HRESULT hr = client->SetEventHandle(event);
            if (SUCCEEDED(hr)) hr = client->GetService(__uuidof(IAudioCaptureClient), reader.out());
            if (SUCCEEDED(hr)) hr = client->Start();
            if (FAILED(hr)) error = failed("starting the stream", hr);
        }
        const bool ok = error.empty();
        ready.set_value(error); // (`ready` is not touched after this: start() returns)
        std::vector<float> block;
        while (ok && !quit.load()) {
            WaitForSingleObject(event, 100);
            UINT32 next = 0;
            while (!quit.load() && SUCCEEDED(reader->GetNextPacketSize(&next)) && next > 0) {
                BYTE* data = nullptr;
                UINT32 frames = 0;
                DWORD flags = 0;
                if (FAILED(reader->GetBuffer(&data, &frames, &flags, nullptr, nullptr))) break;
                block.assign(static_cast<size_t>(frames) * 2, 0.0f);
                if (!(flags & AUDCLNT_BUFFERFLAGS_SILENT) && data) {
                    const auto* s = reinterpret_cast<const std::int16_t*>(data);
                    for (size_t i = 0; i < block.size(); ++i) block[i] = static_cast<float>(s[i]) / 32768.0f;
                }
                ring.write(block.data(), frames);
                reader->ReleaseBuffer(frames);
            }
        }
        if (ok) client->Stop();
    }
    if (event) CloseHandle(event);
    if (SUCCEEDED(com)) CoUninitialize();
}

} // namespace

bool ProcessLoopback::start(unsigned long pid, StereoRing& ring, std::string& error) {
    stop();
    quit_ = false;
    std::promise<std::string> ready;
    std::future<std::string> answer = ready.get_future();
    thread_ = std::thread([this, pid, &ring, &ready] { capture(pid, ring, quit_, ready); });
    error = answer.get();
    if (error.empty()) return true;
    stop();
    return false;
}

void ProcessLoopback::stop() {
    quit_ = true;
    if (thread_.joinable()) thread_.join();
}

std::set<unsigned long> audio_program_pids() {
    std::set<unsigned long> playing;
    const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    {
        Com<IMMDeviceEnumerator> devices;
        Com<IMMDeviceCollection> outputs;
        UINT count = 0;
        if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), devices.out())) &&
            SUCCEEDED(devices->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &outputs.p)) && SUCCEEDED(outputs->GetCount(&count))) {
            for (UINT d = 0; d < count; ++d) {
                Com<IMMDevice> device;
                Com<IAudioSessionManager2> manager;
                Com<IAudioSessionEnumerator> sessions;
                int n = 0;
                if (FAILED(outputs->Item(d, &device.p)) || FAILED(device->Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, nullptr, manager.out())) ||
                    FAILED(manager->GetSessionEnumerator(&sessions.p)) || FAILED(sessions->GetCount(&n)))
                    continue;
                for (int i = 0; i < n; ++i) {
                    Com<IAudioSessionControl> control;
                    Com<IAudioSessionControl2> session;
                    DWORD pid = 0;
                    if (FAILED(sessions->GetSession(i, &control.p)) || FAILED(control->QueryInterface(__uuidof(IAudioSessionControl2), session.out())))
                        continue;
                    if (session->IsSystemSoundsSession() != S_OK && SUCCEEDED(session->GetProcessId(&pid)) && pid) playing.insert(pid);
                }
            }
        }
    }
    if (SUCCEEDED(com)) CoUninitialize();

    struct Process {
        DWORD parent = 0;
        bool shell = false; // the desktop or a service host: it starts everything, so it does not count as "the program"
    };
    std::map<DWORD, Process> all;
    const HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32W e{};
        e.dwSize = sizeof e;
        for (BOOL more = Process32FirstW(snap, &e); more; more = Process32NextW(snap, &e)) {
            Process p;
            p.parent = e.th32ParentProcessID;
            for (const wchar_t* name : {L"explorer.exe", L"svchost.exe", L"services.exe", L"wininit.exe"})
                if (_wcsicmp(e.szExeFile, name) == 0) p.shell = true;
            all[e.th32ProcessID] = p;
        }
        CloseHandle(snap);
    }
    const DWORD self = GetCurrentProcessId();
    std::set<unsigned long> out;
    for (const unsigned long first : playing) {
        DWORD pid = static_cast<DWORD>(first);
        if (pid == self) continue;
        for (int depth = 0; depth < 8 && pid; ++depth) {
            out.insert(pid);
            const auto it = all.find(pid);
            if (it == all.end()) break;
            const auto up = all.find(it->second.parent);
            if (up == all.end() || up->second.shell || up->first == self) break;
            pid = up->first;
        }
    }
    return out;
}

} // namespace mousiki
#endif

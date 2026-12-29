// window_capture.h: the X11 part (Linux). The macOS part is window_capture_mac.mm; without it (and on Windows) nothing is listed.
#include "window_capture.h"

#if defined(__linux__)
#include <dlfcn.h>
#include <unistd.h>

#include <cstdlib>
#include <cstring>
#endif

namespace mousiki {

#if defined(__linux__)

namespace {

// The few pieces of Xlib that are needed, declared here: nothing of X11 is needed to build or to start Mousiki.
using XDisplay = void;
using XId = unsigned long;
struct X11 {
    XDisplay* (*open)(const char*) = nullptr;
    int (*close)(XDisplay*) = nullptr;
    XId (*root)(XDisplay*) = nullptr;
    XId (*atom)(XDisplay*, const char*, int) = nullptr;
    int (*property)(XDisplay*, XId, XId, long, long, int, XId, XId*, int*, unsigned long*, unsigned long*, unsigned char**) = nullptr;
    int (*tree)(XDisplay*, XId, XId*, XId*, XId**, unsigned int*) = nullptr;
    int (*geometry)(XDisplay*, XId, XId*, int*, int*, unsigned int*, unsigned int*, unsigned int*, unsigned int*) = nullptr;
    int (*free)(void*) = nullptr;
    using ErrorHandler = int (*)(XDisplay*, void*);
    ErrorHandler (*set_error_handler)(ErrorHandler) = nullptr;
    bool ok = false;
};

template <class F> bool load(void* lib, F& f, const char* name) {
    f = reinterpret_cast<F>(dlsym(lib, name));
    return f != nullptr;
}

const X11& x11() {
    static const X11 api = [] {
        X11 x;
        void* lib = dlopen("libX11.so.6", RTLD_NOW | RTLD_LOCAL);
        if (!lib) return x;
        x.ok = load(lib, x.open, "XOpenDisplay") && load(lib, x.close, "XCloseDisplay") && load(lib, x.root, "XDefaultRootWindow") &&
            load(lib, x.atom, "XInternAtom") && load(lib, x.property, "XGetWindowProperty") && load(lib, x.tree, "XQueryTree") &&
            load(lib, x.geometry, "XGetGeometry") && load(lib, x.free, "XFree") && load(lib, x.set_error_handler, "XSetErrorHandler");
        return x;
    }();
    return api;
}

int ignore_error(XDisplay*, void*) { return 0; } // (a window that just went away: Xlib's own handler would end the program)

// An open display for one question, with errors ignored meanwhile.
struct Display {
    XDisplay* d = nullptr;
    X11::ErrorHandler before = nullptr;
    Display() {
        if (!std::getenv("DISPLAY") || !x11().ok) return;
        d = x11().open(nullptr);
        if (d) before = x11().set_error_handler(ignore_error);
    }
    ~Display() {
        if (!d) return;
        x11().close(d);
        x11().set_error_handler(before);
    }
    Display(const Display&) = delete;
    Display& operator=(const Display&) = delete;
};

// A property as bytes (format 8) or as longs (format 32).
std::string prop_text(XDisplay* d, XId w, const char* name) {
    XId type = 0;
    int format = 0;
    unsigned long n = 0, rest = 0;
    unsigned char* data = nullptr;
    std::string out;
    if (x11().property(d, w, x11().atom(d, name, 0), 0, 256, 0, 0, &type, &format, &n, &rest, &data) == 0 && data && format == 8)
        out.assign(reinterpret_cast<const char*>(data), n);
    if (data) x11().free(data);
    return out;
}

std::vector<unsigned long> prop_longs(XDisplay* d, XId w, const char* name) {
    XId type = 0;
    int format = 0;
    unsigned long n = 0, rest = 0;
    unsigned char* data = nullptr;
    std::vector<unsigned long> out;
    if (x11().property(d, w, x11().atom(d, name, 0), 0, 4096, 0, 0, &type, &format, &n, &rest, &data) == 0 && data && format == 32) {
        out.resize(n);
        std::memcpy(out.data(), data, n * sizeof(unsigned long));
    }
    if (data) x11().free(data);
    return out;
}

bool size_of(XDisplay* d, XId w, int& width, int& height) {
    XId root = 0;
    int x = 0, y = 0;
    unsigned int uw = 0, uh = 0, border = 0, depth = 0;
    if (!x11().geometry(d, w, &root, &x, &y, &uw, &uh, &border, &depth) || uw == 0 || uh == 0) return false;
    width = static_cast<int>(uw);
    height = static_cast<int>(uh);
    return true;
}

} // namespace

void list_picture_windows(std::vector<CaptureSource>& out) {
    Display dp;
    if (!dp.d) return;
    const XId root = x11().root(dp.d);
    // the window manager's list of windows; without one, the named windows right under the root
    std::vector<unsigned long> ids = prop_longs(dp.d, root, "_NET_CLIENT_LIST");
    if (ids.empty()) {
        XId r = 0, parent = 0;
        XId* children = nullptr;
        unsigned int n = 0;
        if (x11().tree(dp.d, root, &r, &parent, &children, &n) && children) ids.assign(children, children + n);
        if (children) x11().free(children);
    }
    for (const unsigned long id : ids) {
        std::string title = prop_text(dp.d, id, "_NET_WM_NAME");
        if (title.empty()) title = prop_text(dp.d, id, "WM_NAME");
        if (title.empty()) continue;
        const std::vector<unsigned long> pid = prop_longs(dp.d, id, "_NET_WM_PID");
        if (!pid.empty() && pid[0] == static_cast<unsigned long>(getpid())) continue;
        int w = 0, h = 0;
        if (!size_of(dp.d, id, w, h) || w < 64 || h < 48) continue;
        const std::string cls = prop_text(dp.d, id, "WM_CLASS"); // "instance\0class\0"
        const size_t nul = cls.find('\0');
        std::string program = nul == std::string::npos ? cls : cls.substr(nul + 1);
        program = program.substr(0, program.find('\0'));
        CaptureSource s;
        s.kind = CaptureSource::Kind::Window;
        s.window = id;
        s.pid = pid.empty() ? 0 : pid[0];
        s.name = (program.empty() ? std::string() : program + ": ") + title;
        for (char& c : s.name)
            if (static_cast<unsigned char>(c) < 0x20 || c == 0x7F) c = ' '; // (someone else's text: no control characters reach the terminal)
        out.push_back(s);
    }
}

bool picture_window_size(unsigned long long window, int& w, int& h) {
    Display dp;
    return dp.d && size_of(dp.d, static_cast<XId>(window), w, h);
}

#elif !defined(__APPLE__) || !defined(MOUSIKI_MAC_WINDOW_CAPTURE)

void list_picture_windows(std::vector<CaptureSource>&) {}
bool picture_window_size(unsigned long long, int&, int&) { return false; }
#ifdef __APPLE__
std::string mac_own_program() { return std::string(); }
int mac_window_capture_run(unsigned long long, int, int, int) { return 1; }
#endif

#endif

} // namespace mousiki

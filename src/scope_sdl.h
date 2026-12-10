#pragma once
// SDL2, loaded at run time for the scope window (scope_window_app.cpp). Only the handful of functions, constants and
// struct layouts the window uses are declared here, taken from the SDL2 headers (SDL 2.0.18 or newer: SDL_RenderGeometry).
// SDL2's ABI is stable across all 2.x releases, and sdl2-compat (SDL2 on top of SDL3) provides the same.
#include <cstdint>
#include <string>
#include <cctype>
#include <cstdlib>
#include <type_traits>
#include <vector>

#if defined(_WIN32)
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace mousiki::sdl {

struct Window;
struct Renderer;
struct Texture;
struct Rect {
    int x, y, w, h;
};
struct Point {
    int x, y;
};
struct Vertex {
    float x, y;
    uint8_t r, g, b, a;
    float u, v;
};   // SDL_Vertex: SDL_FPoint, SDL_Color, SDL_FPoint
struct Version {
    uint8_t major, minor, patch;
};
// SDL_HitTest: where a point of a window without a border counts as the window's edge (SDL_HitTestResult)
using HitTestFn = int (*)(Window*, const Point*, void*);
constexpr int kHitNormal = 0, kHitResizeTopLeft = 2, kHitResizeTop = 3, kHitResizeTopRight = 4, kHitResizeRight = 5, kHitResizeBottomRight = 6,
              kHitResizeBottom = 7, kHitResizeBottomLeft = 8, kHitResizeLeft = 9;

constexpr uint32_t kInitVideo = 0x20;
constexpr uint32_t kWinFullscreenDesktop = 0x1001, kWinResizable = 0x20, kWinHighDpi = 0x2000, kWinShown = 0x4;
constexpr uint32_t kWinMinimized = 0x40, kWinHidden = 0x8, kWinMouseFocus = 0x400;
constexpr int kPosCentered = 0x2FFF0000;
constexpr uint32_t kRenAccelerated = 0x2, kRenVsync = 0x4, kRenTarget = 0x8;
constexpr uint32_t kFmtARGB8888 = 0x16362004;
constexpr int kTexStatic = 0, kTexTarget = 2;
constexpr int kBlendNone = 0, kBlendBlend = 1, kBlendAdd = 2;
constexpr int kFactorOne = 2, kOpRevSubtract = 3;
constexpr int kScaleNearest = 0;
constexpr int kScaleLinear = 1;
// events
constexpr uint32_t kEvQuit = 0x100, kEvWindow = 0x200, kEvKeyDown = 0x300, kEvMouseDown = 0x401;
constexpr uint32_t kEvTargetsReset = 0x2000, kEvDeviceReset = 0x2001;
constexpr uint8_t kWinEvResized = 5, kWinEvSizeChanged = 6, kWinEvClose = 14;
constexpr int32_t kKeyEsc = 27, kKeyF11 = 0x40000044;

struct Api {
    void* lib = nullptr;
    int (*Init)(uint32_t) = nullptr;
    void (*Quit)() = nullptr;
    const char* (*GetError)() = nullptr;
    int (*SetHint)(const char*, const char*) = nullptr;
    void (*GetVersion)(Version*) = nullptr;
    Window* (*CreateWin)(const char*, int, int, int, int, uint32_t) = nullptr;
    void (*DestroyWindow)(Window*) = nullptr;
    int (*SetWindowFullscreen)(Window*, uint32_t) = nullptr;
    uint32_t (*GetWindowFlags)(Window*) = nullptr;
    void (*GetWindowPosition)(Window*, int*, int*) = nullptr;
    void (*GetWindowSize)(Window*, int*, int*) = nullptr;
    void (*SetWindowSize)(Window*, int, int) = nullptr;
    void (*SetWindowTitle)(Window*, const char*) = nullptr;
    void (*SetWindowAlwaysOnTop)(Window*, int) = nullptr;            // 2.0.16, optional
    Renderer* (*CreateRenderer)(Window*, int, uint32_t) = nullptr;
    void (*DestroyRenderer)(Renderer*) = nullptr;
    int (*GetRendererOutputSize)(Renderer*, int*, int*) = nullptr;
    int (*GetRendererInfo)(Renderer*, void*) = nullptr;
    Texture* (*CreateTexture)(Renderer*, uint32_t, int, int, int) = nullptr;
    void (*DestroyTexture)(Texture*) = nullptr;
    int (*UpdateTexture)(Texture*, const Rect*, const void*, int) = nullptr;
    int (*SetTextureBlendMode)(Texture*, int) = nullptr;
    int (*SetTextureAlphaMod)(Texture*, uint8_t) = nullptr;
    int (*SetTextureScaleMode)(Texture*, int) = nullptr;            // 2.0.12, optional
    int (*SetRenderTarget)(Renderer*, Texture*) = nullptr;
    int (*SetRenderDrawColor)(Renderer*, uint8_t, uint8_t, uint8_t, uint8_t) = nullptr;
    int (*SetRenderDrawBlendMode)(Renderer*, int) = nullptr;
    int (*RenderClear)(Renderer*) = nullptr;
    int (*RenderFillRect)(Renderer*, const Rect*) = nullptr;
    int (*RenderDrawLines)(Renderer*, const Point*, int) = nullptr;
    int (*RenderCopy)(Renderer*, Texture*, const Rect*, const Rect*) = nullptr;
    int (*RenderGeometry)(Renderer*, Texture*, const Vertex*, int, const int*, int) = nullptr;
    void (*RenderPresent)(Renderer*) = nullptr;
    int (*RenderReadPixels)(Renderer*, const Rect*, uint32_t, void*, int) = nullptr;
    int (*ComposeCustomBlendMode)(int, int, int, int, int, int) = nullptr;
    int (*PollEvent)(void*) = nullptr;
    uint64_t (*GetPerformanceCounter)() = nullptr;
    uint64_t (*GetPerformanceFrequency)() = nullptr;
    void (*Delay)(uint32_t) = nullptr;
    int (*GetNumVideoDisplays)() = nullptr;
    int (*GetDisplayBounds)(int, Rect*) = nullptr;
    void (*SetWindowBordered)(Window*, int) = nullptr;               // 2.0.0, optional
    void (*SetWindowPosition)(Window*, int, int) = nullptr;          // optional
    uint32_t (*GetGlobalMouseState)(int*, int*) = nullptr;           // 2.0.4, optional
    int (*SetWindowHitTest)(Window*, HitTestFn, void*) = nullptr;    // 2.0.4, optional
};

inline void* lib_open() {
#if defined(_WIN32)
    if (HMODULE h = LoadLibraryA("SDL2.dll")) return reinterpret_cast<void*>(h);
    return nullptr;
#elif defined(__APPLE__)
    for (const char* n : {"libSDL2-2.0.0.dylib", "libSDL2.dylib", "/opt/homebrew/lib/libSDL2-2.0.0.dylib", "/usr/local/lib/libSDL2-2.0.0.dylib",
                          "/opt/local/lib/libSDL2-2.0.0.dylib"})
        if (void* h = dlopen(n, RTLD_NOW | RTLD_LOCAL)) return h;
    return nullptr;
#else
    for (const char* n : {"libSDL2-2.0.so.0", "libSDL2-2.0.so", "libSDL2.so"})
        if (void* h = dlopen(n, RTLD_NOW | RTLD_LOCAL)) return h;
    return nullptr;
#endif
}
inline void* lib_sym(void* lib, const char* name) {
#if defined(_WIN32)
    return reinterpret_cast<void*>(GetProcAddress(reinterpret_cast<HMODULE>(lib), name));
#else
    return dlsym(lib, name);
#endif
}
inline void lib_close(void* lib) {
    if (!lib) return;
#if defined(_WIN32)
    FreeLibrary(reinterpret_cast<HMODULE>(lib));
#else
    dlclose(lib);
#endif
}

inline const char* missing_hint() {
#if defined(_WIN32)
    return "the scope window needs SDL2.dll (2.0.18+) next to mousiki.exe: get SDL2-<version>-win32-x64.zip from github.com/libsdl-org/SDL/releases";
#elif defined(__APPLE__)
    return "the scope window needs SDL2 (2.0.18+): brew install sdl2";
#else
    return "the scope window needs SDL2 (2.0.18+): install the package libsdl2-2.0-0 (Debian/Ubuntu), SDL2 (Fedora/Arch)";
#endif
}

// Loads SDL2 and every function. False (with `err`) when the library or a required function is missing.
inline bool load(Api& a, std::string* err) {
    a.lib = lib_open();
    if (!a.lib) {
        if (err) *err = missing_hint();
        return false;
    }
    bool ok = true;
    std::string missing;
    auto get = [&](auto& fn, const char* name, bool required) {
        fn = reinterpret_cast<std::remove_reference_t<decltype(fn)>>(lib_sym(a.lib, name));
        if (!fn && required) {
            ok = false;
            if (missing.empty()) missing = name;
        }
    };
    get(a.Init, "SDL_Init", true);
    get(a.Quit, "SDL_Quit", true);
    get(a.GetError, "SDL_GetError", true);
    get(a.SetHint, "SDL_SetHint", true);
    get(a.GetVersion, "SDL_GetVersion", true);
    get(a.CreateWin, "SDL_CreateWindow", true);
    get(a.DestroyWindow, "SDL_DestroyWindow", true);
    get(a.SetWindowFullscreen, "SDL_SetWindowFullscreen", true);
    get(a.GetWindowFlags, "SDL_GetWindowFlags", true);
    get(a.GetWindowPosition, "SDL_GetWindowPosition", true);
    get(a.GetWindowSize, "SDL_GetWindowSize", true);
    get(a.SetWindowSize, "SDL_SetWindowSize", false);
    get(a.SetWindowTitle, "SDL_SetWindowTitle", true);
    get(a.SetWindowAlwaysOnTop, "SDL_SetWindowAlwaysOnTop", false);
    get(a.CreateRenderer, "SDL_CreateRenderer", true);
    get(a.DestroyRenderer, "SDL_DestroyRenderer", true);
    get(a.GetRendererOutputSize, "SDL_GetRendererOutputSize", true);
    get(a.GetRendererInfo, "SDL_GetRendererInfo", true);
    get(a.CreateTexture, "SDL_CreateTexture", true);
    get(a.DestroyTexture, "SDL_DestroyTexture", true);
    get(a.UpdateTexture, "SDL_UpdateTexture", true);
    get(a.SetTextureBlendMode, "SDL_SetTextureBlendMode", true);
    get(a.SetTextureAlphaMod, "SDL_SetTextureAlphaMod", true);
    get(a.SetTextureScaleMode, "SDL_SetTextureScaleMode", false);
    get(a.SetRenderTarget, "SDL_SetRenderTarget", true);
    get(a.SetRenderDrawColor, "SDL_SetRenderDrawColor", true);
    get(a.SetRenderDrawBlendMode, "SDL_SetRenderDrawBlendMode", true);
    get(a.RenderClear, "SDL_RenderClear", true);
    get(a.RenderFillRect, "SDL_RenderFillRect", true);
    get(a.RenderDrawLines, "SDL_RenderDrawLines", true);
    get(a.RenderCopy, "SDL_RenderCopy", true);
    get(a.RenderGeometry, "SDL_RenderGeometry", true);
    get(a.RenderPresent, "SDL_RenderPresent", true);
    get(a.RenderReadPixels, "SDL_RenderReadPixels", true);
    get(a.ComposeCustomBlendMode, "SDL_ComposeCustomBlendMode", true);
    get(a.PollEvent, "SDL_PollEvent", true);
    get(a.GetPerformanceCounter, "SDL_GetPerformanceCounter", true);
    get(a.GetPerformanceFrequency, "SDL_GetPerformanceFrequency", true);
    get(a.Delay, "SDL_Delay", true);
    get(a.GetNumVideoDisplays, "SDL_GetNumVideoDisplays", true);
    get(a.GetDisplayBounds, "SDL_GetDisplayBounds", true);
    get(a.SetWindowBordered, "SDL_SetWindowBordered", false);
    get(a.SetWindowPosition, "SDL_SetWindowPosition", false);
    get(a.GetGlobalMouseState, "SDL_GetGlobalMouseState", false);
    get(a.SetWindowHitTest, "SDL_SetWindowHitTest", false);
    if (!ok) {
        if (err) *err = "SDL2 is too old (" + missing + " is missing); " + missing_hint();
        lib_close(a.lib);
        a.lib = nullptr;
    }
    return ok;
}

// The window bar and the moving of the windows (the same in the four window processes).
//   ExtraWindowBar= always (the system's title bar and border, as before), auto (no bar; it comes when the mouse touches the top edge of the window and
//   goes when the mouse leaves it), never (no bar at all). Where there is no bar a click on the picture and a drag moves the window (a double click
//   is still the full screen). Everything is polled from the global mouse state each frame: no event of the non-client area is needed.
//   Without the bar the window has no border either, and so nothing the system resizes it by: the edges of the picture are made the
//   window's edges (SDL_SetWindowHitTest; the system shows its size arrows there and resizes the window). In auto mode the top edge
//   is left to bringing the bar back.
struct Chrome {
    static constexpr int kEdge = 8, kCorner = 16;   // how far into the picture an edge / a corner reaches (window points)
    int mode = 0;            // 0 always, 1 auto, 2 never
    bool shown = true;
    Api* api = nullptr;
    bool drag = false, moved = false;
    bool was_down = false;   // the left button at the last update(): a press is seen as a change, whatever events SDL sent for it
    int gx0 = 0, gy0 = 0, wx0 = 0, wy0 = 0;
    uint64_t away = 0;
    static int parse(const std::string& v) {
        std::string l;
        for (char c : v) l += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return (l == "auto" || l == "auto-hide" || l == "autohide" || l == "hidden") ? 1 : (l == "never" || l == "off" || l == "none") ? 2 : 0;
    }
    void init(Api& A, Window* win, const std::string& value) {
        mode = parse(value);
        if (const char* e = std::getenv("MOUSIKI_WINDOW_BAR")) mode = parse(e);
        if (mode != 0 && A.SetWindowBordered) {
            A.SetWindowBordered(win, 0);
            // The click that gives a window the focus is passed on as a click too (SDL drops it by default): the first click on a
            // window already moves it, as it did with the bar.
            if (A.SetHint) A.SetHint("SDL_MOUSE_FOCUS_CLICKTHROUGH", "1");
            shown = false;
            api = &A;
            if (A.SetWindowHitTest) A.SetWindowHitTest(win, &Chrome::hit_test, this);   // (-1 where the system has no hit test: no resizing then)
        } else {
            mode = 0;
            shown = true;
        }
    }
    // Which edge a point of a window of w x h is on (kHitNormal: none). `top`: the top edge counts too (not in auto mode, where it
    // brings the bar).
    static int edge_at(int x, int y, int w, int h, bool top) {
        const bool l = x < kEdge, r = x >= w - kEdge, t = top && y < kEdge, b = y >= h - kEdge;
        const bool lc = x < kCorner, rc = x >= w - kCorner, tc = top && y < kCorner, bc = y >= h - kCorner;
        if ((t && lc) || (l && tc)) return kHitResizeTopLeft;
        if ((t && rc) || (r && tc)) return kHitResizeTopRight;
        if ((b && lc) || (l && bc)) return kHitResizeBottomLeft;
        if ((b && rc) || (r && bc)) return kHitResizeBottomRight;
        if (l) return kHitResizeLeft;
        if (r) return kHitResizeRight;
        if (t) return kHitResizeTop;
        if (b) return kHitResizeBottom;
        return kHitNormal;
    }
    static int hit_test(Window* win, const Point* p, void* data) {
        const auto* c = static_cast<const Chrome*>(data);
        if (!c || !c->api || !p || c->shown || c->drag) return kHitNormal;   // (with the bar the system's own border resizes)
        if ((c->api->GetWindowFlags(win) & kWinFullscreenDesktop) == kWinFullscreenDesktop) return kHitNormal;
        int w = 0, h = 0;
        c->api->GetWindowSize(win, &w, &h);
        return edge_at(p->x, p->y, w, h, c->mode != 1);
    }
    void mouse_down(Api& A, Window* win, const unsigned char* ev) {   // the left button once: a drag may start
        if (ev[16] != 1 || ev[18] != 1 || !A.GetGlobalMouseState || !A.SetWindowPosition) return;
        if ((A.GetWindowFlags(win) & kWinFullscreenDesktop) == kWinFullscreenDesktop) return;
        A.GetGlobalMouseState(&gx0, &gy0);
        A.GetWindowPosition(win, &wx0, &wy0);
        drag = true;
        moved = false;
    }
    void update(Api& A, Window* win, uint64_t now, double freq) {
        if (!A.GetGlobalMouseState) return;
        const uint32_t fl = A.GetWindowFlags(win);
        const bool full = (fl & kWinFullscreenDesktop) == kWinFullscreenDesktop;
        int gx = 0, gy = 0;
        const uint32_t btn = A.GetGlobalMouseState(&gx, &gy);
        // A press on the picture starts a drag here too, from the mouse state itself: the click that only focuses a window may send no
        // button event at all, and then the window would move only from the second click.
        if ((btn & 1) && !was_down && !drag && !full && A.SetWindowPosition && (fl & kWinMouseFocus) && mode != 0) {
            int px = 0, py = 0, pw = 0, ph = 0;
            A.GetWindowPosition(win, &px, &py);
            A.GetWindowSize(win, &pw, &ph);
            const bool inside = gx >= px && gx < px + pw && gy >= py && gy < py + ph;
            if (inside && (shown || edge_at(gx - px, gy - py, pw, ph, mode != 1) == kHitNormal)) {
                gx0 = gx;
                gy0 = gy;
                wx0 = px;
                wy0 = py;
                drag = true;
                moved = false;
            }
        }
        was_down = (btn & 1) != 0;
        if (drag) {
            if (!(btn & 1) || full) drag = false;
            else if (moved || std::abs(gx - gx0) + std::abs(gy - gy0) >= 4) {
                moved = true;
                A.SetWindowPosition(win, wx0 + gx - gx0, wy0 + gy - gy0);
            }
        }
        if (mode != 1 || full || !A.SetWindowBordered) return;
        int wx = 0, wy = 0, ww = 0, wh = 0;
        A.GetWindowPosition(win, &wx, &wy);
        A.GetWindowSize(win, &ww, &wh);
        const bool in_x = gx >= wx && gx < wx + ww;
        if (!shown) {
            if (!drag && (fl & kWinMouseFocus) && in_x && gy >= wy && gy < wy + 6) {
                A.SetWindowBordered(win, 1);
                shown = true;
                away = 0;
            }
        } else {
            const bool close_by = in_x && gy >= wy - 80 && gy < wy + 80;   // (the bar sits above the picture; 80 px covers it and a little of the picture)
            if (close_by || (btn & 1)) away = 0;
            else if (!away) away = now;
            else if (static_cast<double>(now - away) / freq > 0.7) {
                A.SetWindowBordered(win, 0);
                shown = false;
                away = 0;
            }
        }
    }
};

} // namespace mousiki::sdl

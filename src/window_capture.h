#pragma once
// The picture of another program's window (LISTEN, CTRL+a) outside Windows: which windows there are, their sizes, and on macOS the
// helper that reads one. Linux: X11 (libX11 is loaded when asked for; under Wayland only the XWayland windows are there). macOS:
// CoreGraphics for the list, ScreenCaptureKit for the picture (src/window_capture_mac.mm). Windows: see mic_capture.cpp.
#include <string>
#include <vector>

#include "mic_capture.h"

namespace mousiki {

// Appends the windows that can be shown (Kind::Window, `window` set). Adds nothing on Windows or without a display.
void list_picture_windows(std::vector<CaptureSource>& out);
// The size of a window's content (false: gone, or not to be had).
bool picture_window_size(unsigned long long window, int& w, int& h);

#ifdef __APPLE__
std::string mac_own_program(); // the full path of the running mousiki
// `mousiki --window-capture <window> <w> <h> <fps>`: writes the window's pictures to stdout as raw RGB frames until the window or the
// reader is gone. Returns the exit code.
int mac_window_capture_run(unsigned long long window, int w, int h, int fps);
#endif

} // namespace mousiki

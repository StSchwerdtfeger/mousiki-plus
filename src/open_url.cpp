// Opens a web address in the default browser. Only plain https addresses without spaces or control
// characters are passed on. (& and % are fine in a query string: the address goes to the opener as one argument, never through a shell.)
#include "bg_tasks.h"
#include "open_url.h"

#include <cstdint>
#include <thread>

#include "process_util.h"
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>
#endif

namespace mousiki {

bool url_is_safe(const std::string& url) {
    if (url.size() < 12 || url.size() > 300 || url.compare(0, 8, "https://") != 0) return false;
    for (unsigned char c : url) {
        if (c <= 0x20 || c >= 0x7F) return false;                                   // spaces, control and non-ASCII characters
        if (c == '"' || c == '\'' || c == '`' || c == '$' || c == '\\' || c == '<' || c == '>' || c == '|' || c == ';' || c == '^') return false;
    }
    return true;
}

bool open_url(const std::string& url, bool quiet) {
    if (!url_is_safe(url)) return false;
#if defined(_WIN32)
    (void)quiet;   // (ShellExecute writes nothing into the log)
    const std::wstring w(url.begin(), url.end());   // plain ASCII (url_is_safe)
    return reinterpret_cast<intptr_t>(ShellExecuteW(nullptr, L"open", w.c_str(), nullptr, nullptr, SW_SHOWNORMAL)) > 32;
#else
#if defined(__APPLE__)
    const Args cmd = {"open", url};
#else
    const Args cmd = {"xdg-open", url};
#endif
    bg_async([cmd, quiet] {
        if (quiet) run_capture_input(cmd, std::string(), 4096);   // (not logged)
        else run_capture(cmd, /*merge_stderr=*/false);
        return 0;
    });   // a browser that starts up may not return at once
    return true;
#endif
}

} // namespace mousiki

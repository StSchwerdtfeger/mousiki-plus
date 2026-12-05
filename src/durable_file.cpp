// Saving a file so that a power cut cannot leave it empty (durable_file.h).
#include "durable_file.h"

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

namespace mousiki {

namespace fs = std::filesystem;

bool flush_file_to_disk(const fs::path& file) {
#if defined(_WIN32)
    HANDLE h = CreateFileW(file.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL,
                           nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    const bool ok = FlushFileBuffers(h) != 0;
    CloseHandle(h);
    return ok;
#else
    const int fd = ::open(file.c_str(), O_RDONLY | O_CLOEXEC);
    if (fd < 0) return false;
    const bool ok = ::fsync(fd) == 0;
    ::close(fd);
    return ok;
#endif
}

void flush_folder_to_disk(const fs::path& folder) {
#if defined(_WIN32)
    (void)folder;   // (a folder cannot be flushed this way on Windows: the rename is written through instead)
#else
    const fs::path dir = folder.empty() ? fs::path(".") : folder;
    const int fd = ::open(dir.c_str(),
                          O_RDONLY | O_CLOEXEC
#if defined(O_DIRECTORY)
                              | O_DIRECTORY
#endif
    );
    if (fd < 0) return;
    (void)::fsync(fd);
    ::close(fd);
#endif
}

void durable_rename(const fs::path& tmp, const fs::path& dst, std::error_code& ec) {
    (void)flush_file_to_disk(tmp);
#if defined(_WIN32)
    if (MoveFileExW(tmp.c_str(), dst.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        ec.clear();
        return;
    }
    fs::rename(tmp, dst, ec);   // (what it was before; also sets ec the way the callers know)
#else
    fs::rename(tmp, dst, ec);
    if (!ec) flush_folder_to_disk(dst.parent_path());
#endif
}

}  // namespace mousiki

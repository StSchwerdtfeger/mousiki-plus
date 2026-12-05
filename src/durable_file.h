// Saving a file so that a power cut cannot leave it empty or cut off: the new content is written to a temp file, its data is flushed
// to the disk, and only then is it renamed over the old file (and, on Linux / macOS, the folder is flushed too, so the rename itself
// is on the disk). Without the flush a file system with delayed allocation (ext4, XFS, APFS) can put the rename on the disk before
// the data -- after a crash at the wrong moment the file is there, but empty. (tests: tests/test_durable_file.cpp)
//
// macOS: fsync() puts the data into the drive, not through the drive's own cache (that would be F_FULLFSYNC, tens of milliseconds a
// save); that covers a crash of the system and a power cut on most drives without making every save in Settings slow.
#pragma once
#include <filesystem>
#include <system_error>

namespace mousiki {

// Flushes the data of a file that was just written (and closed) to the disk. false when it cannot be opened or flushed.
bool flush_file_to_disk(const std::filesystem::path& file);
// Linux / macOS: flushes a folder (a rename or a new file in it). Windows: nothing (see durable_rename()).
void flush_folder_to_disk(const std::filesystem::path& folder);
// flush_file_to_disk(tmp), then the rename over `dst` (Windows: MoveFileEx with MOVEFILE_WRITE_THROUGH), then the folder. `ec` as
// std::filesystem::rename sets it; the flushes never make it fail (a file system that cannot flush still gets the rename).
void durable_rename(const std::filesystem::path& tmp, const std::filesystem::path& dst, std::error_code& ec);

}  // namespace mousiki

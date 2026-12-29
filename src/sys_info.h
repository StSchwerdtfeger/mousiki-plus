#pragma once
// Everything about this Mousiki and what it runs with, as text for a person or a bug report: `mousiki --info` (no running
// Mousiki needed) and `info` in the command line.
#include <string>
#include <utility>
#include <vector>

namespace mousiki {

// `running`: lines only the running program knows (label, value), e.g. the sound device in use. Takes a moment: every
// external tool is asked for its version.
std::string system_info_text(const std::vector<std::pair<std::string, std::string>>& running = {});

} // namespace mousiki

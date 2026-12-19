#pragma once

#include <filesystem>
#include <optional>

namespace g2t::platform {

// The log of a program that nobody sees run (C36): opened from the Finder,
// Windows' Explorer or a desktop launcher, its output goes nowhere. Then the
// log (standard output and errors) goes to `folder/log.txt`, written anew at
// each launch; the previous launch's is kept as `log-previous.txt` (a crash,
// then a second try). Nothing changes when the output is a terminal (the
// game started from a shell sees its log there), nor in the browser or on
// Android. The file's path, when the log goes there.
[[nodiscard]] std::optional<std::filesystem::path>
send_log_to_file_without_terminal(const std::filesystem::path& folder);

} // namespace g2t::platform

#pragma once

#include <g2t/core/types.hpp>

#include <span>
#include <string_view>

namespace g2t::platform {

// A file copied into the program when it was compiled (C36, decision 2;
// cmake/EmbedFiles.cmake).
struct EmbeddedFile {
    std::string_view path;  // relative, `/` separators: « assets/catalog.json »
    std::string_view bytes; // its bytes, as they are (any value, zeros included)
};

// The game's data inside the program: `assets/` and `CHANGELOG.md`, sorted by
// path. Only in the distribution builds (presets dist-*, G2T_DISTRIBUTION), whose
// FileLoader reads them instead of the disk; empty in the others (`just dev`,
// tests, the web, Android), which read their files where they are.
[[nodiscard]] std::span<const EmbeddedFile> embedded_files() noexcept;

// The file of `files` (sorted by path) at `path`, once `.` and `..` are
// resolved (« assets/../CHANGELOG.md » is « CHANGELOG.md »); nullptr if none.
[[nodiscard]] const EmbeddedFile* find_embedded_file(std::span<const EmbeddedFile> files,
                                                     std::string_view              path);

// How much data embedded_files() holds, for the log and --version.
struct EmbeddedSize {
    usize files = 0;
    usize bytes = 0;
};
[[nodiscard]] EmbeddedSize embedded_size(std::span<const EmbeddedFile> files) noexcept;

} // namespace g2t::platform

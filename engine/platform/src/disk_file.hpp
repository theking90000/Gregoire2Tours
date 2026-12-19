#pragma once

// Reading a whole file natively: the assets (file_disk.cpp) and the save's
// blocks (storage_disk.cpp). Not in the browser.
#ifndef __EMSCRIPTEN__

#include <g2t/core/types.hpp>

#include <cstddef>
#include <cstdio>
#include <expected>
#include <filesystem>
#include <memory>
#include <vector>

namespace g2t::platform {

struct FileCloser {
    void operator()(std::FILE* file) const noexcept {
        std::fclose(file); // NOLINT(cppcoreguidelines-owning-memory): owned by FileHandle
    }
};
using FileHandle = std::unique_ptr<std::FILE, FileCloser>;

enum class FileMode : u8 { Read, Write };

// Opens the file at `path` in binary mode. On Windows, through its wide
// path: any character of the user's folder name, not only those of the
// system's code page.
[[nodiscard]] FileHandle open_file(const std::filesystem::path& path, FileMode mode) noexcept;

struct DiskReadError {
    bool not_found = false; // no such file (else: it exists, but could not be read)
    int  error     = 0;     // errno, 0 when unknown
};

// All the bytes of the file at `path`. A folder, a file without permission
// or a failing disk give an error that is not `not_found`: never mistaken
// for a missing file.
[[nodiscard]] std::expected<std::vector<std::byte>, DiskReadError>
read_disk_file(const std::filesystem::path& path) noexcept;

} // namespace g2t::platform

#endif

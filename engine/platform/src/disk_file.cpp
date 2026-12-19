#ifndef __EMSCRIPTEN__

#include "disk_file.hpp"

#include <array>
#include <cerrno>
#include <span>
#include <system_error>

namespace g2t::platform {

FileHandle open_file(const std::filesystem::path& path, FileMode mode) noexcept {
#ifdef _WIN32
    return FileHandle{_wfopen(path.c_str(), mode == FileMode::Read ? L"rb" : L"wb")};
#else
    return FileHandle{std::fopen(path.c_str(), mode == FileMode::Read ? "rb" : "wb")};
#endif
}

std::expected<std::vector<std::byte>, DiskReadError>
read_disk_file(const std::filesystem::path& path) noexcept {
    // A folder opens fine on Linux, and its "size" means nothing there
    // (C09: the test of a folder failed on Linux): refused before opening.
    std::error_code not_a_folder;
    if (std::filesystem::is_directory(path, not_a_folder)) {
        return std::unexpected(DiskReadError{.not_found = false, .error = EISDIR});
    }
    errno                 = 0;
    const FileHandle file = open_file(path, FileMode::Read);
    if (!file) {
        return std::unexpected(DiskReadError{.not_found = errno == ENOENT, .error = errno});
    }
    // In chunks until the end, without asking for the size first: only
    // reading tells a file that cannot be read.
    std::vector<std::byte> bytes;
    std::error_code        no_size;
    if (const auto size = std::filesystem::file_size(path, no_size); !no_size) {
        bytes.reserve(size); // a hint only (a regular file)
    }
    std::array<std::byte, 65536> chunk{};
    for (;;) {
        const usize count = std::fread(chunk.data(), 1, chunk.size(), file.get());
        const auto  read  = std::span(chunk).first(count);
        bytes.insert(bytes.end(), read.begin(), read.end());
        if (count < chunk.size()) {
            break;
        }
    }
    if (std::ferror(file.get()) != 0) {
        return std::unexpected(DiskReadError{.not_found = false, .error = errno});
    }
    return bytes;
}

} // namespace g2t::platform

#endif

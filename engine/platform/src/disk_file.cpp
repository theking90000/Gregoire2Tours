#ifndef __EMSCRIPTEN__

#include "disk_file.hpp"

#include <array>
#include <cerrno>
#include <span>
#include <system_error>

namespace g2t::platform {

std::expected<std::vector<std::byte>, DiskReadError>
read_disk_file(const std::filesystem::path& path) noexcept {
    errno = 0;
    const FileHandle file{std::fopen(path.c_str(), "rb")};
    if (!file) {
        return std::unexpected(DiskReadError{.not_found = errno == ENOENT, .error = errno});
    }
    // In chunks until the end, without asking for the size first: a folder
    // opens fine on some systems, and its "size" means nothing; only
    // reading it fails.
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

#include <g2t/platform/embedded_files.hpp>

#include <algorithm>
#include <filesystem>
#include <string>

namespace g2t::platform {

#ifndef G2T_EMBED_DATA
// Development builds read the disk: no data inside (the distribution builds
// generate this function, engine/platform/CMakeLists.txt).
std::span<const EmbeddedFile> embedded_files() noexcept {
    return {};
}
#endif

const EmbeddedFile* find_embedded_file(std::span<const EmbeddedFile> files, std::string_view path) {
    const std::string normal = std::filesystem::path(path).lexically_normal().generic_string();
    const auto        found =
        std::ranges::lower_bound(files, std::string_view(normal), {}, &EmbeddedFile::path);
    return found != files.end() && found->path == normal ? &*found : nullptr;
}

EmbeddedSize embedded_size(std::span<const EmbeddedFile> files) noexcept {
    EmbeddedSize size{.files = files.size()};
    for (const EmbeddedFile& file : files) {
        size.bytes += file.bytes.size();
    }
    return size;
}

} // namespace g2t::platform

#include <g2t/platform/storage.hpp>

#include "storage_error.hpp"

#include <array>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <format>
#include <system_error>
#include <utility>

#ifndef __EMSCRIPTEN__
#ifdef _WIN32
#include <io.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif
#endif

namespace g2t::platform {

#ifdef __EMSCRIPTEN__

std::unique_ptr<Storage> make_disk_storage(std::filesystem::path /*directory*/) {
    return nullptr; // the browser has localStorage (BrowserStorage)
}

#else

namespace {

using Fail = std::unexpected<StorageError>;

[[nodiscard]] std::string reason(int error) {
    return std::system_category().message(error);
}

struct FileCloser {
    // NOLINTNEXTLINE(cppcoreguidelines-owning-memory): this is the owner
    void operator()(std::FILE* file) const noexcept { std::fclose(file); }
};
using File = std::unique_ptr<std::FILE, FileCloser>;

// Forces what was written to `file` onto the disk: without it, a power cut
// after the rename could leave an empty file under the final name.
[[nodiscard]] bool flush_to_disk(std::FILE* file) noexcept {
    if (std::fflush(file) != 0) {
        return false;
    }
#ifdef _WIN32
    return _commit(_fileno(file)) == 0;
#else
    return ::fsync(::fileno(file)) == 0;
#endif
}

// The rename itself is only durable once the folder's entry is on disk.
// Best effort: some file systems refuse to sync a folder.
void flush_folder(const std::filesystem::path& folder) noexcept {
#ifndef _WIN32
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg): POSIX open()
    const int descriptor = ::open(folder.c_str(), O_RDONLY);
    if (descriptor >= 0) {
        ::fsync(descriptor);
        ::close(descriptor);
    }
#else
    (void)folder;
#endif
}

class DiskStorage final : public Storage {
public:
    explicit DiskStorage(std::filesystem::path folder) : folder_(std::move(folder)) {}

    [[nodiscard]] std::expected<StorageData, StorageError>
    read(std::string_view name) const override {
        if (!is_valid_storage_name(name)) {
            return invalid_storage_name(name);
        }
        const std::filesystem::path path = folder_ / name;
        std::error_code             error;
        if (!std::filesystem::exists(path, error)) {
            return Fail({
                .kind   = StorageErrorKind::NotFound,
                .detail = path.string() + ": none",
            });
        }
        const File file{std::fopen(path.c_str(), "rb")};
        if (!file) {
            return Fail({
                .kind   = StorageErrorKind::ReadFailed,
                .detail = std::format("{}: {}", path.string(), reason(errno)),
            });
        }
        StorageData                 bytes;
        std::array<std::byte, 4096> chunk{};
        for (;;) {
            const usize count = std::fread(chunk.data(), 1, chunk.size(), file.get());
            const auto  read  = std::span(chunk).first(count);
            bytes.insert(bytes.end(), read.begin(), read.end());
            if (count < chunk.size()) {
                break;
            }
        }
        if (std::ferror(file.get()) != 0) {
            return Fail({
                .kind   = StorageErrorKind::ReadFailed,
                .detail = path.string() + ": read error (a folder?)",
            });
        }
        return bytes;
    }

    [[nodiscard]] std::expected<void, StorageError>
    write(std::string_view name, std::span<const std::byte> bytes) override {
        if (!is_valid_storage_name(name)) {
            return invalid_storage_name(name);
        }
        const std::filesystem::path path = folder_ / name;
        // Never a valid name (it starts with a dot): no block can be called so.
        const std::filesystem::path temporary = folder_ / std::format(".{}.tmp", name);
        const auto                  failed    = [&](std::string_view what, int error) {
            std::error_code ignored;
            std::filesystem::remove(temporary, ignored);
            return Fail({
                .kind   = StorageErrorKind::WriteFailed,
                .detail = std::format("{}: {} ({})", path.string(), what, reason(error)),
            });
        };

        {
            const File file{std::fopen(temporary.c_str(), "wb")};
            if (!file) {
                return failed("cannot create the temporary file", errno);
            }
            if (std::fwrite(bytes.data(), 1, bytes.size(), file.get()) != bytes.size()) {
                return failed("cannot write", errno);
            }
            if (!flush_to_disk(file.get())) {
                return failed("cannot flush to disk", errno);
            }
        }
        // Atomic: the old file stays whole until the new one replaces it.
        std::error_code error;
        std::filesystem::rename(temporary, path, error);
        if (error) {
            return failed("cannot replace the file", error.value());
        }
        flush_folder(folder_);
        return {};
    }

    [[nodiscard]] std::expected<void, StorageError> remove(std::string_view name) override {
        if (!is_valid_storage_name(name)) {
            return invalid_storage_name(name);
        }
        const std::filesystem::path path = folder_ / name;
        std::error_code             error;
        std::filesystem::remove(path, error);
        if (error) {
            return Fail({
                .kind   = StorageErrorKind::RemoveFailed,
                .detail = std::format("{}: {}", path.string(), error.message()),
            });
        }
        return {};
    }

    [[nodiscard]] StorageKind kind() const noexcept override { return StorageKind::Disk; }

    [[nodiscard]] std::string location(std::string_view name) const override {
        return (folder_ / name).string();
    }

private:
    std::filesystem::path folder_;
};

} // namespace

std::unique_ptr<Storage> make_disk_storage(std::filesystem::path directory) {
    std::error_code error;
    std::filesystem::create_directories(directory, error);
    return std::make_unique<DiskStorage>(std::move(directory));
}

#endif

} // namespace g2t::platform

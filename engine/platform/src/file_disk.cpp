// Native file reading: from disk, during FileLoader::update().
#ifndef __EMSCRIPTEN__

#include "file_state.hpp"

#include <cerrno>
#include <cstdio>

namespace g2t::platform::file_backend {

namespace {

struct FileCloser {
    void operator()(std::FILE* file) const noexcept {
        std::fclose(file); // NOLINT(cppcoreguidelines-owning-memory): owned by FileHandle
    }
};
using FileHandle = std::unique_ptr<std::FILE, FileCloser>;

void read(FileSlot& slot) noexcept {
    errno = 0;
    const FileHandle file{std::fopen(slot.location.c_str(), "rb")};
    if (!file) {
        slot.fail(errno == ENOENT ? FileErrorKind::NotFound : FileErrorKind::ReadFailed);
        return;
    }
    // A directory opens fine on some systems: only reading it fails.
    if (std::fseek(file.get(), 0, SEEK_END) != 0) {
        slot.fail(FileErrorKind::ReadFailed);
        return;
    }
    const long size = std::ftell(file.get());
    if (size < 0 || std::fseek(file.get(), 0, SEEK_SET) != 0) {
        slot.fail(FileErrorKind::ReadFailed);
        return;
    }
    FileData data(static_cast<usize>(size));
    if (std::fread(data.data(), 1, data.size(), file.get()) != data.size() ||
        std::ferror(file.get()) != 0) {
        slot.fail(FileErrorKind::ReadFailed);
        return;
    }
    slot.succeed(std::move(data));
}

} // namespace

void start(FileSlot& /*slot*/) noexcept {
    // Read on the next update(), like a download arriving between frames.
}

void update(std::span<FileSlot> slots) noexcept {
    for (FileSlot& slot : slots) {
        if (slot.used && slot.status == FileStatus::Pending) {
            read(slot);
        }
    }
}

void abort(FileSlot& /*slot*/) noexcept {
}

} // namespace g2t::platform::file_backend

#endif

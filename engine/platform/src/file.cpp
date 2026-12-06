#include <g2t/core/assert.hpp>
#include <g2t/platform/file.hpp>

#include "file_state.hpp"

#include <format>
#include <utility>

namespace g2t::platform {

namespace {

[[nodiscard]] constexpr std::string_view describe(FileErrorKind kind) noexcept {
    switch (kind) {
    case FileErrorKind::NotFound: return "not found";
    case FileErrorKind::ReadFailed: return "could not be read";
    case FileErrorKind::Network: return "download failed";
    }
    return "error";
}

} // namespace

std::string FileError::message() const {
    if (http_status != 0) {
        return std::format("{}: {} (HTTP {})", location, describe(kind), http_status);
    }
    return std::format("{}: {}", location, describe(kind));
}

void FileSlot::succeed(FileData bytes) noexcept {
    data            = std::move(bytes);
    progress.loaded = data.size();
    progress.total  = data.size();
    status          = FileStatus::Ready;
    download        = nullptr;
}

void FileSlot::fail(FileErrorKind kind, u16 http_status) noexcept {
    error    = {.kind = kind, .location = location, .http_status = http_status};
    status   = FileStatus::Failed;
    download = nullptr;
}

std::string_view default_asset_root() noexcept {
    return G2T_ASSET_ROOT;
}

FileLoader::FileLoader(std::string root) : state_(std::make_unique<State>()) {
    if (!root.empty() && root.back() != '/') {
        root.push_back('/');
    }
    state_->root = std::move(root);
}

FileLoader::~FileLoader() {
    for (FileSlot& slot : state_->slots) {
        if (slot.used && slot.status == FileStatus::Pending) {
            file_backend::abort(slot);
        }
    }
}

std::optional<FileRequest> FileLoader::request(std::string_view path) {
    for (u32 index = 0; index < kMaxRequests; ++index) {
        FileSlot& slot = state_->slots[index];
        if (slot.used) {
            continue;
        }
        slot.used     = true;
        slot.status   = FileStatus::Pending;
        slot.path     = path;
        slot.location = state_->root + slot.path;
        slot.progress = {};
        slot.data     = {};
        slot.error    = {};
        slot.staged   = false;
        file_backend::start(slot);
        return FileRequest{.slot = index, .generation = slot.generation};
    }
    return std::nullopt;
}

void FileLoader::update() noexcept {
    file_backend::update(state_->slots, state_->network);
}

namespace {

[[nodiscard]] FileSlot& slot_of(FileLoader::State& state, FileRequest request) noexcept {
    G2T_ASSERT(request.slot < FileLoader::kMaxRequests, "not a file request");
    FileSlot& slot = state.slots[request.slot];
    G2T_ASSERT(slot.used && slot.generation == request.generation,
               "file request already taken or cancelled");
    return slot;
}

} // namespace

FileStatus FileLoader::status(FileRequest request) const noexcept {
    return slot_of(*state_, request).status;
}

FileProgress FileLoader::progress(FileRequest request) const noexcept {
    return slot_of(*state_, request).progress;
}

std::string_view FileLoader::path(FileRequest request) const noexcept {
    return slot_of(*state_, request).path;
}

std::expected<FileData, FileError> FileLoader::take(FileRequest request) noexcept {
    FileSlot& slot = slot_of(*state_, request);
    G2T_ASSERT(slot.status != FileStatus::Pending, "taking a file still being read");
    std::expected<FileData, FileError> result =
        slot.status == FileStatus::Ready
            ? std::expected<FileData, FileError>(std::move(slot.data))
            : std::expected<FileData, FileError>(std::unexpect, std::move(slot.error));
    slot.used = false;
    ++slot.generation;
    return result;
}

void FileLoader::cancel(FileRequest request) noexcept {
    FileSlot& slot = slot_of(*state_, request);
    if (slot.status == FileStatus::Pending) {
        file_backend::abort(slot);
    }
    slot.used = false;
    slot.data = {};
    ++slot.generation;
}

usize FileLoader::active_count() const noexcept {
    usize count = 0;
    for (const FileSlot& slot : state_->slots) {
        count += slot.used ? 1 : 0;
    }
    return count;
}

void FileLoader::simulate_network(SimulatedNetwork network) noexcept {
    state_->network = network;
}

std::string_view FileLoader::root() const noexcept {
    return state_->root;
}

} // namespace g2t::platform

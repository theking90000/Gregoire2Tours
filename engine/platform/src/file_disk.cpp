// Native file reading: from disk, during FileLoader::update().
#ifndef __EMSCRIPTEN__

#include "file_state.hpp"

#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <expected>

namespace g2t::platform::file_backend {

namespace {

struct FileCloser {
    void operator()(std::FILE* file) const noexcept {
        std::fclose(file); // NOLINT(cppcoreguidelines-owning-memory): owned by FileHandle
    }
};
using FileHandle = std::unique_ptr<std::FILE, FileCloser>;

[[nodiscard]] std::expected<FileData, FileErrorKind> read(const std::string& path) noexcept {
    errno = 0;
    const FileHandle file{std::fopen(path.c_str(), "rb")};
    if (!file) {
        return std::unexpected(errno == ENOENT ? FileErrorKind::NotFound
                                               : FileErrorKind::ReadFailed);
    }
    // A directory opens fine on some systems: only reading it fails.
    if (std::fseek(file.get(), 0, SEEK_END) != 0) {
        return std::unexpected(FileErrorKind::ReadFailed);
    }
    const long size = std::ftell(file.get());
    if (size < 0 || std::fseek(file.get(), 0, SEEK_SET) != 0) {
        return std::unexpected(FileErrorKind::ReadFailed);
    }
    FileData data(static_cast<usize>(size));
    if (std::fread(data.data(), 1, data.size(), file.get()) != data.size() ||
        std::ferror(file.get()) != 0) {
        return std::unexpected(FileErrorKind::ReadFailed);
    }
    return data;
}

[[nodiscard]] f64 seconds_now() noexcept {
    using Clock = std::chrono::steady_clock;
    return std::chrono::duration<f64>(Clock::now().time_since_epoch()).count();
}

void read_at_once(FileSlot& slot) noexcept {
    auto data = read(slot.location);
    if (data) {
        slot.succeed(std::move(*data));
    } else {
        slot.fail(data.error());
    }
}

// Like a download: nothing during the latency (an error shows up after it,
// like a 404), then the bytes arrive at the simulated speed.
void read_slowly(FileSlot& slot, const SimulatedNetwork& network, f64 now) noexcept {
    const f64 elapsed = now - slot.requested_at - network.latency;
    if (elapsed < 0.0) {
        return;
    }
    if (!slot.staged) {
        auto data = read(slot.location);
        if (!data) {
            slot.fail(data.error());
            return;
        }
        slot.data           = std::move(*data);
        slot.staged         = true;
        slot.progress.total = slot.data.size();
    }
    const auto size = static_cast<f64>(slot.data.size());
    const f64  sent = network.bytes_per_second > 0.0 ? elapsed * network.bytes_per_second : size;
    if (sent >= size) {
        slot.succeed(std::move(slot.data));
    } else {
        slot.progress.loaded = static_cast<u64>(sent);
    }
}

} // namespace

void start(FileSlot& slot) noexcept {
    // Read on the next update(), like a download arriving between frames.
    slot.requested_at = seconds_now();
}

void update(std::span<FileSlot> slots, const SimulatedNetwork& network) noexcept {
    const f64 now = network.is_active() ? seconds_now() : 0.0;
    for (FileSlot& slot : slots) {
        if (!slot.used || slot.status != FileStatus::Pending) {
            continue;
        }
        if (network.is_active()) {
            read_slowly(slot, network, now);
        } else {
            read_at_once(slot);
        }
    }
}

void abort(FileSlot& /*slot*/) noexcept {
}

} // namespace g2t::platform::file_backend

namespace g2t::platform {

namespace {

[[nodiscard]] f64 environment_number(const char* name) noexcept {
    const char* value = std::getenv(name); // NOLINT(concurrency-mt-unsafe): read at startup
    if (value == nullptr) {
        return 0.0;
    }
    char*     end    = nullptr;
    const f64 number = std::strtod(value, &end);
    return end != value && number > 0.0 ? number : 0.0;
}

} // namespace

SimulatedNetwork simulated_network_from_environment() noexcept {
    return {
        .latency          = environment_number("G2T_NETWORK_LATENCY_MS") / 1000.0,
        .bytes_per_second = environment_number("G2T_NETWORK_KBPS") * 1024.0,
    };
}

} // namespace g2t::platform

#endif

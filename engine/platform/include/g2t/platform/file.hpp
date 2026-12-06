#pragma once

#include <g2t/core/types.hpp>

#include <cstddef>
#include <expected>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace g2t::platform {

// The bytes of a file, as read.
using FileData = std::vector<std::byte>;

enum class FileStatus : u8 {
    Pending, // being read or downloaded
    Ready,   // read: take() gives the bytes
    Failed,  // could not be read: take() gives the error
};

enum class FileErrorKind : u8 {
    NotFound,   // no such file on disk, or HTTP 404
    ReadFailed, // the file exists but could not be read (a directory, no permission…)
    Network,    // the download failed: offline, server error, CORS…
};

struct FileError {
    FileErrorKind kind = FileErrorKind::ReadFailed;
    std::string   location;        // the disk path or URL that was tried
    u16           http_status = 0; // in the browser, 0 when the server never answered

    // One readable line for the log: `<location>: not found (HTTP 404)`.
    [[nodiscard]] std::string message() const;
};

// How much of a file has arrived, in bytes. `total` stays 0 while the size
// is unknown (a server that sends no Content-Length).
struct FileProgress {
    u64 loaded = 0;
    u64 total  = 0;

    // In [0, 1]; 0 while the size is unknown.
    [[nodiscard]] constexpr f32 fraction() const noexcept {
        return total == 0 ? 0.0f
                          : static_cast<f32>(static_cast<f64>(loaded) / static_cast<f64>(total));
    }

    friend constexpr bool operator==(const FileProgress&, const FileProgress&) noexcept = default;
};

// A file asked to a FileLoader. Valid until it is taken or cancelled; using
// it afterwards is a bug (caught by an assertion).
struct FileRequest {
    u32 slot       = 0;
    u32 generation = 0;

    friend constexpr bool operator==(const FileRequest&, const FileRequest&) noexcept = default;
};

// Makes native disk reads behave like downloads, to see loading screens and
// background streaming without a slow network: each file waits `latency`,
// then arrives at `bytes_per_second` (0: at once), with its progress. No
// effect in the browser, where the browser's own throttling does that.
struct SimulatedNetwork {
    Seconds latency          = 0.0;
    f64     bytes_per_second = 0.0;

    [[nodiscard]] constexpr bool is_active() const noexcept {
        return latency > 0.0 || bytes_per_second > 0.0;
    }
};

// The simulated network asked for by the environment, natively:
// G2T_NETWORK_LATENCY_MS (per file) and G2T_NETWORK_KBPS (kilobytes per
// second), e.g. `G2T_NETWORK_LATENCY_MS=800 G2T_NETWORK_KBPS=20 just dev`.
// Inactive when neither is set, and always in the browser.
[[nodiscard]] SimulatedNetwork simulated_network_from_environment() noexcept;

// Where the game's assets live: `assets/` of the source tree in a native
// build, `<web base>assets/` (`/greg/assets/`) in the browser.
[[nodiscard]] std::string_view default_asset_root() noexcept;

// Reads files without blocking the frame: request() returns at once, the
// result is polled with status() and collected with take().
//
// Natively the files are read from disk by update(), which the game calls
// once per frame. In the browser they are downloaded with fetch in the
// background, between frames; update() does nothing there. Either way a
// result only ever changes between two calls of the game's frame, on the
// main thread.
//
// Paths are relative to the root, with `/` separators. The loader holds at
// most kMaxRequests requests not taken yet; storage is allocated once, but
// the bytes of each file are allocated when they arrive.
class FileLoader {
public:
    static constexpr usize kMaxRequests = 64;

    explicit FileLoader(std::string root = std::string(default_asset_root()));
    ~FileLoader(); // aborts the downloads still running

    // Browser callbacks hold the address of the loader's requests.
    FileLoader(const FileLoader&)            = delete;
    FileLoader& operator=(const FileLoader&) = delete;
    FileLoader(FileLoader&&)                 = delete;
    FileLoader& operator=(FileLoader&&)      = delete;

    // Starts reading `path`. Nothing when kMaxRequests requests are already
    // waiting to be taken.
    [[nodiscard]] std::optional<FileRequest> request(std::string_view path);

    // Natively, reads the files requested since the last call. Call it once
    // per frame.
    void update() noexcept;

    // Natively, from now on, files arrive like downloads (see
    // SimulatedNetwork). Ignored in the browser.
    void simulate_network(SimulatedNetwork network) noexcept;

    [[nodiscard]] FileStatus   status(FileRequest request) const noexcept;
    [[nodiscard]] FileProgress progress(FileRequest request) const noexcept;

    // The path given to request(), for messages.
    [[nodiscard]] std::string_view path(FileRequest request) const noexcept;

    // The bytes or the error of a finished request (not Pending), which is
    // then forgotten.
    [[nodiscard]] std::expected<FileData, FileError> take(FileRequest request) noexcept;

    // Forgets a request, finished or not; a running download is aborted.
    void cancel(FileRequest request) noexcept;

    // Requests not taken nor cancelled yet.
    [[nodiscard]] usize active_count() const noexcept;

    [[nodiscard]] std::string_view root() const noexcept;

    struct State; // defined in src/file_state.hpp

private:
    std::unique_ptr<State> state_;
};

} // namespace g2t::platform

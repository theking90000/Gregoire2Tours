#pragma once

#include <g2t/platform/file.hpp>

#include <array>
#include <span>

namespace g2t::platform {

// One request of a FileLoader. A slot is reused once its request is taken or
// cancelled; the generation tells an old FileRequest from the new one.
struct FileSlot {
    u32          generation = 1;
    bool         used       = false;
    FileStatus   status     = FileStatus::Pending;
    std::string  path;     // as given to request()
    std::string  location; // root + path: what the backend opens
    FileProgress progress;
    FileData     data;
    FileError    error;
    void*        download     = nullptr; // the browser's fetch while it runs
    f64          requested_at = 0.0;     // natively, for a simulated network (seconds)
    bool         staged       = false;   // natively: read, `data` arriving slowly

    void succeed(FileData bytes) noexcept;
    void fail(FileErrorKind kind, u16 http_status = 0) noexcept;
};

struct FileLoader::State {
    std::string                                    root;
    SimulatedNetwork                               network;
    std::array<FileSlot, FileLoader::kMaxRequests> slots;
};

// How files are read: from disk natively (file_disk.cpp), with fetch in the
// browser (web/file_fetch.cpp).
namespace file_backend {

// The slot was just requested.
void start(FileSlot& slot) noexcept;

// Called by FileLoader::update().
void update(std::span<FileSlot> slots, const SimulatedNetwork& network) noexcept;

// The slot is forgotten while still Pending.
void abort(FileSlot& slot) noexcept;

} // namespace file_backend

} // namespace g2t::platform

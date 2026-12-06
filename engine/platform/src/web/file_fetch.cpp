// Browser file reading: downloads with Emscripten's fetch, which calls back
// on the main thread between frames.
#ifdef __EMSCRIPTEN__

#include "file_state.hpp"
#include <emscripten/fetch.h>

#include <cstring>

namespace g2t::platform::file_backend {

namespace {

[[nodiscard]] FileSlot& slot_of(emscripten_fetch_t* fetch) noexcept {
    return *static_cast<FileSlot*>(fetch->userData);
}

void on_success(emscripten_fetch_t* fetch) {
    FileSlot&  slot = slot_of(fetch);
    const auto size = static_cast<usize>(fetch->numBytes);
    FileData   data(size);
    std::memcpy(data.data(), fetch->data, size);
    emscripten_fetch_close(fetch);
    slot.succeed(std::move(data));
}

void on_error(emscripten_fetch_t* fetch) {
    FileSlot&  slot   = slot_of(fetch);
    const u16  status = fetch->status;
    const auto kind   = status == 404 || status == 410 ? FileErrorKind::NotFound
                        : status == 403                ? FileErrorKind::ReadFailed
                                                       : FileErrorKind::Network;
    emscripten_fetch_close(fetch);
    slot.fail(kind, status);
}

void on_progress(emscripten_fetch_t* fetch) {
    FileSlot& slot = slot_of(fetch);
    // Without streaming, dataOffset is the byte count received so far.
    slot.progress.loaded = fetch->dataOffset + fetch->numBytes;
    slot.progress.total  = fetch->totalBytes;
}

} // namespace

void start(FileSlot& slot) noexcept {
    emscripten_fetch_attr_t attributes;
    emscripten_fetch_attr_init(&attributes);
    std::strcpy(attributes.requestMethod, "GET");
    attributes.attributes = EMSCRIPTEN_FETCH_LOAD_TO_MEMORY;
    attributes.userData   = &slot;
    attributes.onsuccess  = on_success;
    attributes.onerror    = on_error;
    attributes.onprogress = on_progress;
    slot.download         = emscripten_fetch(&attributes, slot.location.c_str());
}

void update(std::span<FileSlot> /*slots*/, const SimulatedNetwork& /*network*/) noexcept {
    // The browser delivers the downloads by itself.
}

void abort(FileSlot& slot) noexcept {
    if (slot.download != nullptr) {
        emscripten_fetch_close(static_cast<emscripten_fetch_t*>(slot.download));
        slot.download = nullptr;
    }
}

} // namespace g2t::platform::file_backend

namespace g2t::platform {

SimulatedNetwork simulated_network_from_environment() noexcept {
    return {}; // the browser has its own throttling (developer tools)
}

} // namespace g2t::platform

#endif

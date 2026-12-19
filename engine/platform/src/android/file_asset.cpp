// Android file reading (C35): the game's data from the APK's assets, through
// the AAssetManager, during FileLoader::update(), like the disk natively.
#ifdef __ANDROID__

#include "../file_state.hpp"
#include "android.hpp"
#include <android/asset_manager.h>

#include <filesystem>
#include <memory>
#include <string>
#include <utility>

namespace g2t::platform::file_backend {

namespace {

// The AAssetManager knows no "..": `assets/../CHANGELOG.md` (the news
// screen's path) is `CHANGELOG.md` at the root of the APK's assets.
[[nodiscard]] std::string asset_path(const std::string& location) {
    return std::filesystem::path(location).lexically_normal().generic_string();
}

struct AssetCloser {
    void operator()(AAsset* asset) const noexcept { AAsset_close(asset); }
};
using AssetHandle = std::unique_ptr<AAsset, AssetCloser>;

void read(FileSlot& slot) noexcept {
    const AssetHandle asset{AAssetManager_open(
        android::asset_manager(), asset_path(slot.location).c_str(), AASSET_MODE_BUFFER)};
    if (!asset) {
        slot.fail(FileErrorKind::NotFound);
        return;
    }
    const off64_t length = AAsset_getLength64(asset.get());
    if (length < 0) {
        slot.fail(FileErrorKind::ReadFailed);
        return;
    }
    FileData data(static_cast<usize>(length));
    usize    done = 0;
    while (done < data.size()) {
        const int count = AAsset_read(asset.get(), data.data() + done, data.size() - done);
        if (count <= 0) {
            slot.fail(FileErrorKind::ReadFailed);
            return;
        }
        done += static_cast<usize>(count);
    }
    slot.succeed(std::move(data));
}

} // namespace

void start(FileSlot& /*slot*/) noexcept {
    // Read on the next update(), like a download arriving between frames.
}

void update(std::span<FileSlot> slots, const SimulatedNetwork& /*network*/) noexcept {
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

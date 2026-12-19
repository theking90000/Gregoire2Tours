#ifdef __ANDROID__

#include "android.hpp"

#include <g2t/core/log.hpp>
#include <g2t/core/types.hpp>

#include <GLES3/gl3.h>
#include <android/api-level.h>
#include <android/native_activity.h>
#include <sokol_app.h>
#include <sys/system_properties.h>

#include <array>
#include <span>
#include <string_view>

namespace g2t::platform::android {

namespace {

[[nodiscard]] std::string_view gl_string(GLenum name) noexcept {
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): GL gives bytes of text
    const auto* text = reinterpret_cast<const char*>(glGetString(name));
    return text != nullptr ? std::string_view(text) : std::string_view("?");
}

// A system property ("ro.product.model"…), or empty.
[[nodiscard]] std::string_view property(const char* name, std::span<char> buffer) noexcept {
    const int length = __system_property_get(name, buffer.data());
    return {buffer.data(), length > 0 ? static_cast<usize>(length) : 0};
}

[[nodiscard]] const ANativeActivity& activity() noexcept {
    // Set by sokol_app before it calls sokol_main(), for the whole process.
    return *static_cast<const ANativeActivity*>(sapp_android_get_native_activity());
}

} // namespace

AAssetManager* asset_manager() noexcept {
    return activity().assetManager;
}

std::filesystem::path internal_data_path() {
    const char* path = activity().internalDataPath;
    return path != nullptr ? std::filesystem::path(path) : std::filesystem::path();
}

void log_start() noexcept {
    std::array<char, PROP_VALUE_MAX> maker{};
    std::array<char, PROP_VALUE_MAX> model{};
    std::array<char, PROP_VALUE_MAX> release{};
    log::info("android: {} {}, Android {} (API {})", property("ro.product.manufacturer", maker),
              property("ro.product.model", model), property("ro.build.version.release", release),
              android_get_device_api_level());
    log::info("android: {} / {} / {}", gl_string(GL_VERSION), gl_string(GL_RENDERER),
              gl_string(GL_VENDOR));
}

} // namespace g2t::platform::android

#endif

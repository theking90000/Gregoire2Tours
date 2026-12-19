#ifdef __ANDROID__

#include "android.hpp"

#include <g2t/core/log.hpp>
#include <g2t/core/types.hpp>

#include <GLES3/gl3.h>
#include <android/api-level.h>
#include <android/native_activity.h>
#include <android/native_window.h>
#include <jni.h>
#include <sokol_app.h>
#include <sys/system_properties.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <mutex>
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

// Written by GameActivity on Android's UI thread, read by the frames.
struct Shared {
    std::mutex        mutex;
    SafeArea          insets; // in window pixels, under `mutex`
    std::atomic<bool> insets_changed{false};
    std::atomic<bool> focus_lost{false};
};

[[nodiscard]] Shared& shared() noexcept {
    static Shared instance;
    return instance;
}

// The window and its buffers, on sokol_app's thread only.
struct Screen {
    f32            max_ratio     = 2.0f;
    bool           refit         = true;    // the cap changed
    ANativeWindow* window        = nullptr; // the one last sized
    i32            width         = 0;       // its size, in pixels
    i32            height        = 0;
    i32            buffer_width  = 0; // what it was given; 0: its own size
    i32            buffer_height = 0;
};

[[nodiscard]] Screen& screen() noexcept {
    static Screen instance;
    return instance;
}

} // namespace

SafeArea safe_area(Vec2 framebuffer) noexcept {
    SafeArea insets;
    {
        const std::scoped_lock lock(shared().mutex);
        insets = shared().insets;
    }
    // Window pixels to framebuffer pixels (the cap may shrink the buffers).
    const Screen& current = screen();
    const f32 scale_x = current.width > 0 ? framebuffer.x / static_cast<f32>(current.width) : 1.0f;
    const f32 scale_y =
        current.height > 0 ? framebuffer.y / static_cast<f32>(current.height) : 1.0f;
    return {
        .top    = insets.top * scale_y,
        .right  = insets.right * scale_x,
        .bottom = insets.bottom * scale_y,
        .left   = insets.left * scale_x,
    };
}

bool take_insets_change() noexcept {
    return shared().insets_changed.exchange(false);
}

bool take_focus_loss() noexcept {
    return shared().focus_lost.exchange(false);
}

void set_max_pixel_ratio(f32 ratio) noexcept {
    Screen& current = screen();
    if (ratio != current.max_ratio) {
        current.max_ratio = ratio;
        current.refit     = true;
    }
}

void forget_window() noexcept {
    screen().window = nullptr;
}

void fit_framebuffer() noexcept {
    auto* window = static_cast<ANativeWindow*>(const_cast<void*>(sapp_android_get_native_window()));
    if (window == nullptr) {
        return;
    }
    const i32 width   = ANativeWindow_getWidth(window);
    const i32 height  = ANativeWindow_getHeight(window);
    Screen&   current = screen();
    if (width <= 0 || height <= 0 ||
        (!current.refit && window == current.window && width == current.width &&
         height == current.height)) {
        return;
    }
    current.refit  = false;
    current.window = window;
    current.width  = width;
    current.height = height;

    const f32 density       = sapp_dpi_scale();
    const f32 scale         = density > current.max_ratio ? current.max_ratio / density : 1.0f;
    i32       buffer_width  = 0; // 0, 0: the window's own size
    i32       buffer_height = 0;
    if (scale < 0.99f) {
        buffer_width = std::max(1, static_cast<i32>(std::lround(static_cast<f32>(width) * scale)));
        buffer_height =
            std::max(1, static_cast<i32>(std::lround(static_cast<f32>(height) * scale)));
    }
    current.buffer_width  = buffer_width;
    current.buffer_height = buffer_height;
    const i32 result = ANativeWindow_setBuffersGeometry(window, buffer_width, buffer_height, 0);
    log::info("android: framebuffer {}x{} for a {}x{} window (density {:.2f}, pixel ratio up to "
              "{:.2f}){}",
              buffer_width > 0 ? buffer_width : width, buffer_height > 0 ? buffer_height : height,
              width, height, density, current.max_ratio,
              result == 0 ? "" : " -- refused by the window");
}

f32 pixel_scale() noexcept {
    const Screen& current = screen();
    if (current.width <= 0) {
        return sapp_dpi_scale();
    }
    return sapp_dpi_scale() * sapp_widthf() / static_cast<f32>(current.width);
}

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

// GameActivity's native methods (android/app/src/main/java/…), on Android's
// UI thread.
extern "C" {

JNIEXPORT void JNICALL Java_be_theking90000_greg2_GameActivity_nativeSetInsets(
    JNIEnv* /*env*/, jclass /*type*/, jint left, jint top, jint right, jint bottom) {
    using g2t::platform::android::shared;
    {
        const std::scoped_lock lock(shared().mutex);
        shared().insets = {
            .top    = static_cast<g2t::f32>(top),
            .right  = static_cast<g2t::f32>(right),
            .bottom = static_cast<g2t::f32>(bottom),
            .left   = static_cast<g2t::f32>(left),
        };
    }
    shared().insets_changed.store(true);
}

JNIEXPORT void JNICALL Java_be_theking90000_greg2_GameActivity_nativeFocusLost(JNIEnv* /*env*/,
                                                                               jclass /*type*/) {
    g2t::platform::android::shared().focus_lost.store(true);
}

} // extern "C"

#endif

#include <g2t/platform/app.hpp>

#include <sokol_app.h>
#include <sokol_log.h>

namespace g2t::platform {

namespace {

[[nodiscard]] Application& app_from(void* user_data) noexcept {
    return *static_cast<Application*>(user_data);
}

} // namespace

int run(const WindowConfig& config, Application& app) {
    sapp_desc desc{};
    desc.user_data           = &app;
    desc.init_userdata_cb    = [](void* user) { app_from(user).init(); };
    desc.frame_userdata_cb   = [](void* user) { app_from(user).frame(sapp_frame_duration()); };
    desc.cleanup_userdata_cb = [](void* user) { app_from(user).shutdown(); };
    desc.window_title        = config.title;
    desc.width               = config.width;
    desc.height              = config.height;
    desc.high_dpi            = true;
    desc.logger.func         = slog_func;
    sapp_run(&desc);
    return 0;
}

f32 aspect_ratio() noexcept {
    return sapp_widthf() / sapp_heightf();
}

} // namespace g2t::platform

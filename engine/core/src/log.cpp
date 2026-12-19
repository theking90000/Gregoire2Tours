#include <g2t/core/log.hpp>

#include <cstdio>

#ifdef __ANDROID__
#include <android/log.h>
#endif

namespace g2t::log {

#ifndef __ANDROID__
namespace {

[[nodiscard]] constexpr std::string_view prefix(Level level) noexcept {
    switch (level) {
    case Level::Info: return "[info] ";
    case Level::Warning: return "[warn] ";
    case Level::Error: return "[error] ";
    }
    return "";
}

} // namespace
#endif

void write(Level level, std::string_view message) noexcept {
#ifdef __ANDROID__
    // No console on Android: logcat, tag g2t (`adb logcat -s g2t sokol`, C35).
    const int priority = level == Level::Info      ? ANDROID_LOG_INFO
                         : level == Level::Warning ? ANDROID_LOG_WARN
                                                   : ANDROID_LOG_ERROR;
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg): the NDK's printf-like logger
    __android_log_print(priority, "g2t", "%.*s", static_cast<int>(message.size()), message.data());
#else
    // Flushed on every line: in the browser, Emscripten only forwards complete
    // lines to the console, and a crash must not swallow the last messages.
    std::FILE*             out = level == Level::Info ? stdout : stderr;
    const std::string_view tag = prefix(level);
    std::fwrite(tag.data(), 1, tag.size(), out);
    std::fwrite(message.data(), 1, message.size(), out);
    std::fputc('\n', out);
    std::fflush(out);
#endif
}

} // namespace g2t::log

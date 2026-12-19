#include <g2t/platform/log_file.hpp>

#include <cstdio>
#include <system_error>

#if defined(__EMSCRIPTEN__) || defined(__ANDROID__)
#elifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

namespace g2t::platform {

#if defined(__EMSCRIPTEN__) || defined(__ANDROID__)

std::optional<std::filesystem::path>
send_log_to_file_without_terminal(const std::filesystem::path& /*folder*/) {
    return std::nullopt; // the browser's console, logcat
}

#else

namespace {

[[nodiscard]] bool writes_to_terminal() noexcept {
#ifdef _WIN32
    return _isatty(_fileno(stdout)) != 0;
#else
    return ::isatty(::fileno(stdout)) != 0;
#endif
}

// Reopens `stream` on the file at `path`.
[[nodiscard]] bool reopen(const std::filesystem::path& path, bool append, std::FILE* stream) {
#ifdef _WIN32
    return _wfreopen(path.c_str(), append ? L"a" : L"w", stream) != nullptr;
#else
    // NOLINTNEXTLINE(cppcoreguidelines-owning-memory): the standard stream keeps its FILE
    return std::freopen(path.c_str(), append ? "a" : "w", stream) != nullptr;
#endif
}

} // namespace

std::optional<std::filesystem::path>
send_log_to_file_without_terminal(const std::filesystem::path& folder) {
    if (folder.empty() || writes_to_terminal()) {
        return std::nullopt;
    }
    std::error_code error;
    std::filesystem::create_directories(folder, error);
    std::filesystem::path log = folder / "log.txt";
    std::filesystem::rename(log, folder / "log-previous.txt", error); // none the first time
    // Emptied once, then both streams append: each line lands at the end,
    // whichever stream writes it (the log flushes every line).
    if (!reopen(log, false, stdout) || !reopen(log, true, stdout) || !reopen(log, true, stderr)) {
        return std::nullopt;
    }
    return log;
}

#endif

} // namespace g2t::platform

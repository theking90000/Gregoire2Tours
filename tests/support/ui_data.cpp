#include <g2t/platform/file.hpp>

#include <doctest/doctest.h>
#include <support/ui_data.hpp>

#include <cstring>
#include <optional>
#include <string>
#include <utility>

namespace g2t::testing {

const ui::LoadedFont& game_font() {
    static const std::optional<ui::LoadedFont> font = [] -> std::optional<ui::LoadedFont> {
        platform::FileLoader files{std::string(G2T_SOURCE_DIR) + "assets"};
        ui::FontLoader       loader("fonts/titan-one.json");
        // Natively the files are read at each update: a few frames.
        for (int frame = 0; frame < 10; ++frame) {
            files.update();
            if (std::optional<ui::FontResult> result = loader.poll(files)) {
                if (!result->has_value()) {
                    MESSAGE(result->error().message);
                    return std::nullopt;
                }
                return std::move(**result);
            }
        }
        return std::nullopt;
    }();
    REQUIRE_MESSAGE(font.has_value(), "cannot read the game's font");
    return *font; // NOLINT(bugprone-unchecked-optional-access): REQUIRE stops before
}

std::string_view changelog_text() {
    static const std::optional<std::string> text = [] -> std::optional<std::string> {
        platform::FileLoader                       files{std::string(G2T_SOURCE_DIR) + "assets"};
        const std::optional<platform::FileRequest> request = files.request("../CHANGELOG.md");
        if (!request) {
            return std::nullopt;
        }
        for (int frame = 0; frame < 10; ++frame) {
            files.update();
            if (files.status(*request) != platform::FileStatus::Pending) {
                auto data = files.take(*request);
                if (!data) {
                    MESSAGE(data.error().message());
                    return std::nullopt;
                }
                std::string text(data->size(), '\0');
                std::memcpy(text.data(), data->data(), data->size());
                return text;
            }
        }
        return std::nullopt;
    }();
    REQUIRE_MESSAGE(text.has_value(), "cannot read CHANGELOG.md");
    return *text; // NOLINT(bugprone-unchecked-optional-access): REQUIRE stops before
}

} // namespace g2t::testing

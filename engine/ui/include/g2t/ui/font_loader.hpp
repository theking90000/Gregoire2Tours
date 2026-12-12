#pragma once

#include <g2t/platform/file.hpp>
#include <g2t/ui/font.hpp>

#include <expected>
#include <optional>
#include <string>
#include <string_view>

namespace g2t::ui {

// A font read from its atlas files: the layout data and the image for the
// GPU.
struct LoadedFont {
    Font      font;
    FontImage image;
};

using FontResult = std::expected<LoadedFont, FontError>;

// Reads a font's atlas without blocking the frame, through the FileLoader
// (disk natively, fetch in the browser): its JSON, then the image it names,
// next to it.
//
//     ui::FontLoader loader("fonts/titan-one.json");
//     if (auto result = loader.poll(files)) { ... } // once per frame until it gives one
class FontLoader {
public:
    explicit FontLoader(std::string_view json_path);

    // Moves the loading on. Nothing while the files are on their way; then
    // the font, or why it could not be read, once (then nothing again).
    [[nodiscard]] std::optional<FontResult> poll(platform::FileLoader& files);

private:
    [[nodiscard]] std::optional<FontResult> finish(FontResult result);

    std::string                          json_path_;
    std::optional<platform::FileRequest> request_;
    std::optional<Font>                  font_; // read, waiting for its image
    bool                                 done_ = false;
};

} // namespace g2t::ui

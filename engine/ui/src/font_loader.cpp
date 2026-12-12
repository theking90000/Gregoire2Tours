#include <g2t/ui/font_loader.hpp>

#include <cstring>
#include <format>
#include <utility>

namespace g2t::ui {

namespace {

// The image's path: its name in the JSON, in the JSON's directory.
[[nodiscard]] std::string beside(std::string_view json_path, std::string_view name) {
    const usize slash = json_path.rfind('/');
    return slash == std::string_view::npos ? std::string(name)
                                           : std::format("{}/{}", json_path.substr(0, slash), name);
}

[[nodiscard]] std::string text_of(const platform::FileData& data) {
    std::string text(data.size(), '\0');
    std::memcpy(text.data(), data.data(), data.size());
    return text;
}

// The font with its image, which must be the size its JSON says.
[[nodiscard]] FontResult with_image(Font font, const platform::FileData& png,
                                    std::string_view path) {
    auto image = decode_font_image(png, path);
    if (!image) {
        return std::unexpected(std::move(image.error()));
    }
    if (image->width != font.atlas().width || image->height != font.atlas().height) {
        return std::unexpected(FontError{
            std::format("{}: {}x{} texels, its font says {}x{}", path, image->width, image->height,
                        font.atlas().width, font.atlas().height),
        });
    }
    return LoadedFont{.font = std::move(font), .image = std::move(*image)};
}

} // namespace

FontLoader::FontLoader(std::string_view json_path) : json_path_(json_path) {
}

std::optional<FontResult> FontLoader::finish(FontResult result) {
    done_ = true;
    return result;
}

std::optional<FontResult> FontLoader::poll(platform::FileLoader& files) {
    if (done_) {
        return std::nullopt;
    }
    if (!request_) {
        // The JSON first, then the image it names. Nothing when the
        // loader is full: asked again at the next poll.
        request_ = files.request(font_ ? beside(json_path_, font_->atlas().image) : json_path_);
        return std::nullopt;
    }
    if (files.status(*request_) == platform::FileStatus::Pending) {
        return std::nullopt;
    }
    const std::string path(files.path(*request_));
    auto              data = files.take(*request_);
    request_.reset();
    if (!data) {
        return finish(std::unexpected(FontError{data.error().message()}));
    }
    if (font_) {
        return finish(with_image(std::move(*font_), *data, path));
    }
    auto font = Font::parse(text_of(*data), path);
    if (!font) {
        return finish(std::unexpected(std::move(font.error())));
    }
    font_.emplace(std::move(*font));
    return std::nullopt;
}

} // namespace g2t::ui

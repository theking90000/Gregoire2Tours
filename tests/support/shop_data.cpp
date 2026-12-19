#include <g2t/platform/file.hpp>

#include <doctest/doctest.h>
#include <support/shop_data.hpp>

#include <cstdlib>
#include <cstring>

namespace g2t::testing {

std::string game_asset(std::string_view path) {
    platform::FileLoader loader; // the game's asset root
    const auto           request = loader.request(path);
    REQUIRE(request.has_value());
    loader.update();
    auto bytes = loader.take(request.value_or(platform::FileRequest{}));
    REQUIRE_MESSAGE(bytes.has_value(), (bytes ? std::string{} : bytes.error().message()));
    std::string text(bytes ? bytes->size() : 0, '\0');
    if (bytes) {
        std::memcpy(text.data(), bytes->data(), bytes->size());
    }
    return text;
}

const progress::LiveryCatalog& game_liveries() {
    static const progress::LiveryCatalog catalog = [] {
        auto parsed = progress::LiveryCatalog::parse(game_asset("liveries.json"), "liveries.json");
        REQUIRE_MESSAGE(parsed.has_value(), (parsed ? std::string{} : parsed.error()));
        if (!parsed) {
            std::abort();
        }
        return std::move(*parsed);
    }();
    return catalog;
}

const progress::CraftCatalog& game_crafts() {
    static const progress::CraftCatalog catalog = [] {
        auto parsed = progress::CraftCatalog::parse(game_asset("crafts.json"), "crafts.json");
        REQUIRE_MESSAGE(parsed.has_value(), (parsed ? std::string{} : parsed.error()));
        if (!parsed) {
            std::abort();
        }
        return std::move(*parsed);
    }();
    return catalog;
}

} // namespace g2t::testing

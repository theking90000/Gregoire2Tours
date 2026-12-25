#include <g2t/view/biome_layout.hpp>
#include <g2t/world/decor.hpp>

#include <algorithm>
#include <format>

namespace g2t::view {

std::expected<world::BiomeLayout, world::Error> biome_layout(const world::Biome&          biome,
                                                             const world::SegmentLibrary& library,
                                                             const assets::Catalog&       catalog) {
    const auto opening = biome.opening_segment(library);
    if (!opening) {
        return std::unexpected(opening.error());
    }
    const auto streamed = [&](AssetId id) -> const assets::Entry* {
        const auto* entry = catalog.find(id);
        if (entry == nullptr || entry->on_demand ||
            !std::ranges::any_of(entry->biomes, [&](const auto& tag) {
                return tag == "*" || tag == biome.models;
            })) {
            return nullptr;
        }
        return entry;
    };
    const auto invalid = [&](std::string_view role) {
        return std::unexpected(world::Error{std::format(
            "{}: invalid or unavailable model for {} (tag '{}')", biome.name, role, biome.models)});
    };
    const auto* runway = streamed(biome.runway);
    if (runway == nullptr || runway->category != assets::Category::Building) {
        return invalid("runway");
    }
    // Some variant indices encode the number of lanes or a stair height.
    // Reject incomplete kits before ShapeTable::find can wrap the index.
    constexpr world::PieceModels kDefaults;
    for (const auto& role : world::kPieceRoles) {
        const auto* reference = catalog.find(kDefaults.*role.field);
        const auto* chosen    = streamed(biome.scene.pieces.*role.field);
        if (reference == nullptr || chosen == nullptr || chosen->category != reference->category ||
            chosen->variants.size() != reference->variants.size()) {
            return invalid(role.name);
        }
    }
    world::BiomeLayout layout{.segments    = biome.segments,
                              .runway      = biome.runway,
                              .runway_lift = biome.runway_lift,
                              .opening     = *opening,
                              .scene       = biome.scene};
    if (layout.scene.layers.empty() && (streamed(world::models::kDecor) == nullptr ||
                                        streamed(world::models::kSkyline) == nullptr)) {
        return invalid("towers");
    }
    for (auto* layers : {&layout.scene.layers, &layout.scene.departure}) {
        for (usize i = 0; i < layers->size(); ++i) {
            auto&       layer = layers->at(i);
            const auto* model = streamed(layer.model);
            if (model == nullptr || model->category != assets::Category::Scenery ||
                model->variants.size() > 32 ||
                layer.variant.value_or(0) >= model->variants.size()) {
                return invalid(std::format(
                    "{}[{}]", layers == &layout.scene.layers ? "layers" : "departure", i));
            }
            layer.variants = static_cast<u32>(model->variants.size());
        }
    }
    return layout;
}

} // namespace g2t::view

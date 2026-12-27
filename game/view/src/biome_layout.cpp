#include <g2t/core/math/box.hpp>
#include <g2t/sim/lanes.hpp>
#include <g2t/view/biome_layout.hpp>
#include <g2t/world/decor.hpp>

#include <algorithm>
#include <format>

namespace g2t::view {

namespace {

[[nodiscard]] const assets::Entry* streamed_entry(const assets::Catalog& catalog, AssetId id,
                                                  std::string_view biome) noexcept {
    const auto* entry = catalog.find(id);
    if (entry == nullptr || entry->on_demand ||
        !std::ranges::any_of(entry->biomes,
                             [&](const auto& tag) { return tag == "*" || tag == biome; })) {
        return nullptr;
    }
    return entry;
}

[[nodiscard]] bool valid_edge(const world::Biome& biome, const assets::Catalog& catalog) noexcept {
    const auto& edge = biome.scene.edge;
    if (!edge) {
        return true;
    }
    const auto* model = streamed_entry(catalog, edge->model, biome.models);
    return model != nullptr && model->category == assets::Category::Scenery &&
           model->variants.size() == 1 && model->variants.front().bounds.max.y + edge->y <= 0;
}

[[nodiscard]] bool valid_layer(const world::DecorLayer& layer,
                               const assets::Entry*     model) noexcept {
    return model != nullptr && model->category == assets::Category::Scenery &&
           model->variants.size() <= 32 && layer.variant.value_or(0) < model->variants.size();
}

// Keep even the streaming silhouette outside all three lanes.
[[nodiscard]] bool valid_bank(const world::BiomeScene& scene, const world::DecorPiece& piece,
                              const assets::Entry* model) noexcept {
    if (model == nullptr || model->category != assets::Category::Scenery ||
        piece.variant >= model->variants.size() ||
        scene.rotor(piece.model, piece.variant) != nullptr) {
        return false;
    }
    const Box bounds =
        quarter_turned(model->variants[piece.variant].bounds, static_cast<u32>(piece.turn));
    constexpr f32 kEdge = 1.5f * sim::kLanes.lane_spacing;
    return piece.position.x + bounds.min.x * piece.scale >= kEdge ||
           piece.position.x + bounds.max.x * piece.scale <= -kEdge;
}

[[nodiscard]] bool has_parent(const world::BiomeScene& scene, const world::Rotor& rotor) noexcept {
    const auto matches = [&](const world::DecorLayer& layer) {
        return layer.model == rotor.parent && (!layer.variant || *layer.variant == rotor.variant);
    };
    return scene.pieces.tower == rotor.parent || std::ranges::any_of(scene.layers, matches) ||
           std::ranges::any_of(scene.departure, matches);
}

[[nodiscard]] bool valid_rotor(const world::Biome& biome, const assets::Catalog& catalog,
                               const world::Rotor& rotor) noexcept {
    const auto* parent = streamed_entry(catalog, rotor.parent, biome.models);
    const auto* child  = streamed_entry(catalog, rotor.model, biome.models);
    return has_parent(biome.scene, rotor) && parent != nullptr &&
           rotor.variant < parent->variants.size() && child != nullptr &&
           child->category == assets::Category::Scenery && child->variants.size() == 1 &&
           child->variants.front().bounds.contains(rotor.pivot);
}

} // namespace

std::expected<world::BiomeLayout, world::Error> biome_layout(const world::Biome&          biome,
                                                             const world::SegmentLibrary& library,
                                                             const assets::Catalog&       catalog) {
    const auto opening = biome.opening_segment(library);
    if (!opening) {
        return std::unexpected(opening.error());
    }
    const auto streamed = [&](AssetId id) { return streamed_entry(catalog, id, biome.models); };
    const auto invalid  = [&](std::string_view role) {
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
    if (!valid_edge(biome, catalog)) {
        return invalid("edge");
    }
    for (usize i = 0; i < layout.scene.crossing.size(); ++i) {
        const auto& piece = layout.scene.crossing[i];
        if (!valid_bank(layout.scene, piece, streamed(piece.model))) {
            return invalid(std::format("crossing[{}]", i));
        }
    }
    for (auto* layers : {&layout.scene.layers, &layout.scene.departure}) {
        for (usize i = 0; i < layers->size(); ++i) {
            auto&       layer = layers->at(i);
            const auto* model = streamed(layer.model);
            if (!valid_layer(layer, model)) {
                return invalid(std::format(
                    "{}[{}]", layers == &layout.scene.layers ? "layers" : "departure", i));
            }
            layer.variants = static_cast<u32>(model->variants.size());
        }
    }
    if (!std::ranges::all_of(layout.scene.rotors, [&](const world::Rotor& rotor) {
            return valid_rotor(biome, catalog, rotor);
        })) {
        return invalid("rotor or parent");
    }
    return layout;
}

} // namespace g2t::view

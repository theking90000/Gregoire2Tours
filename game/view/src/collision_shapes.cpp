#include <g2t/core/log.hpp>
#include <g2t/view/collision_shapes.hpp>

namespace g2t::view {

std::optional<CollisionShapes> collision_shapes(const assets::Catalog& catalog, AssetId plane) {
    std::optional<CollisionShapes> shapes{std::in_place};
    for (const assets::Entry& entry : catalog.entries()) {
        if (entry.category != assets::Category::Building &&
            entry.category != assets::Category::Obstacle) {
            continue;
        }
        for (usize variant = 0; variant < entry.variants.size(); ++variant) {
            if (!shapes->table.add(entry.id, static_cast<u32>(variant),
                                   entry.variants[variant].collision)) {
                log::error("collisions: no room for {} in the shape table", entry.name);
                return std::nullopt;
            }
        }
    }

    const assets::Entry* airliner = catalog.find(plane);
    if (airliner == nullptr) {
        log::error("collisions: the catalog has no plane");
        return std::nullopt;
    }
    const assets::Model& model = airliner->variants.front();
    Box                  box   = kEmptyBox;
    for (const Box& part : model.collision) {
        box = enclose(box, part);
    }
    shapes->plane_box = translated(box, {0.0f, -model.bounds.center().y, 0.0f});
    return shapes;
}

} // namespace g2t::view

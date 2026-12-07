#pragma once

#include <g2t/assets/catalog.hpp>
#include <g2t/core/asset_id.hpp>
#include <g2t/core/math/box.hpp>
#include <g2t/sim/collision.hpp>

#include <optional>

namespace g2t::view {

// The bridge from the catalog (assets) to the collisions (sim), which never
// sees assets (C06): read once at startup, when the catalog is in.
struct CollisionShapes {
    sim::ShapeTable table;     // every building and obstacle, each variant
    Box             plane_box; // the plane's boxes around its centre (CollisionSettings)
};

// The collision boxes of `catalog`'s buildings and obstacles, and the box of
// the plane `plane` centred where the simulation places the plane (as the
// view draws it: the model's bounds centred on Flight::x, y). Nullopt, with
// a logged error, when the plane is missing or the table is too small.
[[nodiscard]] std::optional<CollisionShapes> collision_shapes(const assets::Catalog& catalog,
                                                              AssetId                plane);

} // namespace g2t::view

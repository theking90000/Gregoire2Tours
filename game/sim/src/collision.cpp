#include <g2t/core/assert.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/sim/collision.hpp>

#include <algorithm>
#include <cmath>

namespace g2t::sim {

std::optional<ShapeId> ShapeTable::add(AssetId model, u32 variant,
                                       std::span<const Box> boxes) noexcept {
    G2T_ASSERT(!boxes.empty() && boxes.size() <= kMaxBoxesPerShape, "1 to 8 boxes per shape");
    if (shape_count_ == shapes_.size() || box_count_ + boxes.size() > boxes_.size()) {
        return std::nullopt;
    }
    Shape& shape = shapes_.at(shape_count_);
    shape        = {
        .model   = model,
        .variant = variant,
        .first   = static_cast<u16>(box_count_),
        .count   = static_cast<u16>(boxes.size()),
        .bounds  = kEmptyBox,
    };
    for (const Box& box : boxes) {
        boxes_.at(box_count_++) = box;
        shape.bounds            = enclose(shape.bounds, box);
    }
    return static_cast<ShapeId>(shape_count_++);
}

std::optional<ShapeId> ShapeTable::find(AssetId model, u32 variant) const noexcept {
    usize first = shape_count_;
    u32   count = 0;
    for (usize i = 0; i < shape_count_; ++i) {
        if (shapes_.at(i).model == model) {
            first = std::min(first, i);
            count += 1;
        }
    }
    if (count == 0) {
        return std::nullopt;
    }
    const u32 wanted = variant % count;
    for (usize i = first; i < shape_count_; ++i) {
        if (shapes_.at(i).model == model && shapes_.at(i).variant == wanted) {
            return static_cast<ShapeId>(i);
        }
    }
    return static_cast<ShapeId>(first);
}

std::span<const Box> ShapeTable::boxes(ShapeId shape) const noexcept {
    G2T_ASSERT(shape < shape_count_, "unknown shape");
    const Shape& s = shapes_.at(shape);
    return std::span<const Box>{boxes_}.subspan(s.first, s.count);
}

const Box& ShapeTable::bounds(ShapeId shape) const noexcept {
    G2T_ASSERT(shape < shape_count_, "unknown shape");
    return shapes_.at(shape).bounds;
}

QuarterTurn quarter_turn(f32 yaw) noexcept {
    const f32 quarters = yaw / (kPi / 2.0f);
    const f32 nearest  = std::round(quarters);
    G2T_ASSERT(std::fabs(quarters - nearest) < 1e-3f, "obstacles only turn by quarter turns");
    const i64 turns = static_cast<i64>(nearest) % 4;
    return static_cast<QuarterTurn>(turns < 0 ? turns + 4 : turns);
}

u8 lane_mask(f32 min_x, f32 max_x, const Lanes& lanes) noexcept {
    u8 mask = 0;
    for (i32 lane = 0; lane < kLaneCount; ++lane) {
        const f32 centre = lane_x(lane, lanes);
        const f32 half   = 0.5f * lanes.lane_spacing;
        if (max_x > centre - half && min_x < centre + half) {
            mask = static_cast<u8>(mask | (1u << static_cast<u32>(lane)));
        }
    }
    return mask;
}

std::string_view name(ContactSource source) noexcept {
    switch (source) {
    case ContactSource::Obstacle: return "obstacle";
    case ContactSource::Roof: return "roof";
    case ContactSource::Wall: return "wall";
    }
    return "?";
}

std::string_view name(Face face) noexcept {
    switch (face) {
    case Face::Front: return "front";
    case Face::Side: return "side";
    case Face::Top: return "top";
    case Face::Bottom: return "bottom";
    case Face::Back: return "back";
    }
    return "?";
}

} // namespace g2t::sim

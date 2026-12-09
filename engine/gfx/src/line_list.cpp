#include <g2t/core/log.hpp>
#include <g2t/gfx/line_list.hpp>

namespace g2t::gfx {

namespace {

[[nodiscard]] constexpr std::array<u8, 4> bytes(u32 rgb) noexcept {
    return {
        static_cast<u8>((rgb >> 16u) & 0xFFu),
        static_cast<u8>((rgb >> 8u) & 0xFFu),
        static_cast<u8>(rgb & 0xFFu),
        255,
    };
}

} // namespace

LineList::LineList(u32 max_lines) : vertices_(static_cast<usize>(max_lines) * 2) {
}

void LineList::begin() noexcept {
    if (dropped_ > worst_dropped_) {
        worst_dropped_ = dropped_;
        log::warning("gfx: line list full ({} lines), {} lines not drawn", max_lines(), dropped_);
    }
    count_   = 0;
    dropped_ = 0;
}

bool LineList::line(Vec3 from, Vec3 to, u32 rgb) noexcept {
    if (count_ + 2 > vertices_.size()) {
        ++dropped_;
        return false;
    }
    const std::array<u8, 4> color = bytes(rgb);
    vertices_[count_++]           = {.position = from, .color = color};
    vertices_[count_++]           = {.position = to, .color = color};
    return true;
}

void LineList::box(const Box& box, u32 rgb) noexcept {
    if (box.is_empty()) {
        return;
    }
    const Vec3 a = box.min;
    const Vec3 b = box.max;
    // The bottom face, the top face, then the four vertical edges.
    const std::array bottom{
        Vec3{a.x, a.y, a.z},
        Vec3{b.x, a.y, a.z},
        Vec3{b.x, a.y, b.z},
        Vec3{a.x, a.y, b.z},
    };
    for (usize i = 0; i < bottom.size(); ++i) {
        const Vec3 p = bottom.at(i);
        const Vec3 q = bottom.at((i + 1) % bottom.size());
        line(p, q, rgb);
        line({p.x, b.y, p.z}, {q.x, b.y, q.z}, rgb);
        line(p, {p.x, b.y, p.z}, rgb);
    }
}

} // namespace g2t::gfx

#include <g2t/core/math/sweep.hpp>
#include <g2t/world/coins.hpp>

namespace g2t::world {

bool captures(const Box& capture, Vec3d from, Vec3 motion, Vec3d coin) noexcept {
    const Vec3 at = to_vec3(coin - from);
    return sweep(capture, motion, Box{.min = at, .max = at}).has_value();
}

} // namespace g2t::world

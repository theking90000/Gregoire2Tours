#include <g2t/sim/grid_demo.hpp>

namespace g2t::sim {

namespace {

bool step_towards(i32& coordinate, i32 delta) noexcept {
    const i32 next = coordinate + delta;
    if (next < -GridDemo::kHalfExtent || next > GridDemo::kHalfExtent) {
        return false;
    }
    coordinate = next;
    return true;
}

} // namespace

bool GridDemo::apply(Command command) noexcept {
    switch (command) {
    case Command::Left: return step_towards(column, -1);
    case Command::Right: return step_towards(column, 1);
    case Command::Up: return step_towards(row, 1);
    case Command::Down: return step_towards(row, -1);
    case Command::Pause: return false;
    }
    return false;
}

} // namespace g2t::sim

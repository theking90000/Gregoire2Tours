#pragma once

#include <g2t/core/types.hpp>
#include <g2t/sim/command.hpp>

namespace g2t::sim {

// Provisional (C03, T7): a square on a 3 × 3 grid, moved one cell per
// command, as a foretaste of the plane's lanes (C05). Cells go from -1 to 1
// on each axis, y up; the square stops at the edges, it does not wrap round.
struct GridDemo {
    static constexpr i32 kHalfExtent = 1; // 3 cells per axis: -1, 0, 1

    i32 column = 0;
    i32 row    = 0;

    // Moves one cell in the command's direction. Returns false when the edge
    // blocks the move, or for Pause (not a move).
    bool apply(Command command) noexcept;
};

} // namespace g2t::sim

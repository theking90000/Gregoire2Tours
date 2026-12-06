#pragma once

#include <g2t/core/types.hpp>

#include <string_view>

namespace g2t::sim {

// What the player asks the game to do, whatever the device: a swipe, an
// arrow key or WASD all become the same command. The simulation only ever
// sees commands, never raw input.
enum class Command : u8 { Left, Right, Up, Down, Pause };

// English name, for logs.
[[nodiscard]] std::string_view name(Command command) noexcept;

} // namespace g2t::sim

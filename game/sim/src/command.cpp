#include <g2t/sim/command.hpp>

namespace g2t::sim {

std::string_view name(Command command) noexcept {
    switch (command) {
    case Command::Left: return "Left";
    case Command::Right: return "Right";
    case Command::Up: return "Up";
    case Command::Down: return "Down";
    case Command::Pause: return "Pause";
    case Command::Action: return "Action";
    case Command::Resume: return "Resume";
    case Command::Abandon: return "Abandon";
    case Command::Carpet: return "Carpet";
    }
    return "?";
}

} // namespace g2t::sim

#pragma once

#include <g2t/core/types.hpp>

#include <algorithm>
#include <string_view>

namespace g2t::sim {

// What the player asks the game to do, whatever the device: a swipe, an
// arrow key or WASD all become the same command. The simulation only ever
// sees commands, never raw input.
//
// Action is the main gesture (a tap, Space, Enter: C06), whose meaning the
// rules give: start a game, play again. In flight it does nothing (C07,
// decision 12: the world's ramps and roofs change floors). The plane itself
// ignores it.
//
// Resume ends a pause and does nothing else: the pause menu's « Reprendre »
// (C13; C12's simple pause gave it for any key or touch), so that what
// brings the game back never also moves the plane or starts a game.
//
// Abandon gives the game under way up, whatever its phase, paused or not: a
// new one waits on its runway (C13, the pause menu's « Rejouer » and
// « Menu »). The rules' own, like Action; the plane ignores it.
//
// Carpet deploys the flight's emergency carpet (C46). Only the rules
// act on it, never the plane or the menus.
enum class Command : u8 { Left, Right, Up, Down, Pause, Action, Resume, Abandon, Carpet };

// A command and the simulation time at which the player gave it. The
// simulation applies it in the first fixed step that ends at or after `time`,
// so a game only depends on its seed and its timed commands.
struct TimedCommand {
    Command command = Command::Pause;
    Seconds time    = 0.0;
};

// Commands waiting for their step. A frame brings a handful at most.
inline constexpr usize kMaxPendingCommands = 64;

// Places input events, stamped with the platform clock, on the simulation's
// timeline. Each frame, the platform clock moves to `now` while the
// simulation's virtual time (simulated time plus what the fixed-step clock
// has accumulated) moves from `sim_begin` to `sim_end`; an event received
// during the frame lands at the same fraction of the way.
//
//     clock.begin_frame(now, sim_begin, sim_end);
//     simulation.push({command, clock.to_sim_time(event.time)});
class CommandClock {
public:
    constexpr void begin_frame(Seconds now, Seconds sim_begin, Seconds sim_end) noexcept {
        wall_begin_ = started_ ? wall_end_ : now;
        wall_end_   = now;
        sim_begin_  = sim_begin;
        sim_end_    = sim_end;
        started_    = true;
    }

    // Events from before the frame (or from the future) are clamped to it.
    [[nodiscard]] constexpr Seconds to_sim_time(Seconds event_time) const noexcept {
        const Seconds span = wall_end_ - wall_begin_;
        if (!(span > 0.0)) {
            return sim_end_;
        }
        const Seconds t = std::clamp((event_time - wall_begin_) / span, 0.0, 1.0);
        return sim_begin_ + (sim_end_ - sim_begin_) * t;
    }

private:
    Seconds wall_begin_ = 0.0;
    Seconds wall_end_   = 0.0;
    Seconds sim_begin_  = 0.0;
    Seconds sim_end_    = 0.0;
    bool    started_    = false;
};

// English name, for logs.
[[nodiscard]] std::string_view name(Command command) noexcept;

} // namespace g2t::sim

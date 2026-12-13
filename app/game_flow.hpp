#pragma once

#include <g2t/core/types.hpp>
#include <g2t/input/event.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/sim/command.hpp>
#include <g2t/sim/controls.hpp>
#include <g2t/view/flow.hpp>
#include <g2t/view/hud.hpp>
#include <g2t/view/title_camera.hpp>
#include <g2t/view/title_screen.hpp>

namespace g2t::app {

// The game's flow (C13, decision 12), between the player and the rules:
// each input event goes through the HUD's buttons, the screens' keys and
// the controls; the screens (view::Flow) say what happens, and their
// orders become the rules' commands. app/main.cpp only feeds it events and
// frames.
class GameFlow {
public:
    explicit GameFlow(const view::FlowSettings& settings) noexcept : flow_{settings} {}

    // An event, `time` its moment on the game's clock: the title's and the
    // HUD's buttons first, so that a touch on one never becomes a gesture
    // (C12); then the
    // screens' keys (decision 10); then the controls, whose moves go to the
    // game while it is under way, the rest to the screens. While paused,
    // the controls resume (C12's simple pause, until the pause menu of C13
    // T5). True when the event gave a command.
    bool route(const input::Event& event, Seconds time, view::TitleScreen* title, view::Hud* hud,
               rules::Game& game) noexcept;

    // Once a frame, before the game steps: the screens follow the game
    // (its take-off, its end) and time (the countdown); an order lands at
    // `time`, in this frame.
    void update(f32 dt, Seconds time, rules::Game& game) noexcept;

    [[nodiscard]] const view::Flow& flow() const noexcept { return flow_; }
    // The camera the scene is seen through (C13 T4): the presentation under
    // the title (and the credits), its glide along the take-off of a game
    // started from the title, the race camera otherwise (« Rejouer » goes
    // straight to it, decision 17).
    [[nodiscard]] view::CameraShot shot(const rules::Game& game) const noexcept;
    // For the debug tools, which cancel a gesture (C19).
    [[nodiscard]] sim::Controls& controls() noexcept { return controls_; }

private:
    void steer(sim::Command command, Seconds time, rules::Game& game) noexcept;
    void obey(view::FlowOrder order, Seconds time, rules::Game& game) noexcept;

    view::Flow       flow_;
    sim::Controls    controls_;
    view::GameScreen logged_     = view::GameScreen::Title;
    bool             from_title_ = false; // this game was started from the title
};

// What the screens see of the game.
[[nodiscard]] view::GameStatus game_status(const rules::Game& game) noexcept;

} // namespace g2t::app

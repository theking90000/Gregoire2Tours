#pragma once

#include <g2t/core/fixed_queue.hpp>
#include <g2t/core/types.hpp>
#include <g2t/input/event.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/sim/command.hpp>
#include <g2t/sim/controls.hpp>
#include <g2t/view/flow.hpp>
#include <g2t/view/title_camera.hpp>

#include "interface.hpp"

#include <optional>
#include <utility>

namespace g2t::app {

class GameShop;

// What the player did in the shop (C15) since the last frame: the app's
// to write (app::GameShop): a craft chosen (C33), a livery to wear, one
// bought.
struct ShopOrders {
    std::optional<usize>              craft;
    std::optional<usize>              wear;
    std::optional<usize>              buy;
    std::optional<view::UpgradeOrder> upgrade;
    bool                              buy_carpet = false;
};

// A new game the screens ordered (C31), for the app to set it up before
// the game steps: a regular departure, the daily challenge from the missions, or « Rejouer » (a
// challenge played again is the day's world again).
enum class Launch : u8 { Start, Challenge, Replay };

// The game's flow (C13, decision 12), between the player and the rules:
// each input event goes through the HUD's buttons, the screens' keys and
// the controls; the screens (view::Flow) say what happens, and their
// orders become the rules' commands. app/main.cpp only feeds it events and
// frames.
class GameFlow {
public:
    explicit GameFlow(const view::FlowSettings& settings) noexcept : flow_{settings} {}

    // An event, `time` its moment on the game's clock: the interface's
    // buttons first (the screens', then the HUD's), so that a touch on one
    // never becomes a gesture (C12), except for the flight offers that
    // share the controls' tap recognizer (C47). The screens' keys come next,
    // then the controls, whose moves go to the game while it is under way,
    // the rest to the screens (a tap elsewhere than on a menu's buttons
    // does nothing there, decision 7). True when the event gave a command.
    bool route(const input::Event& event, Seconds time, Interface* interface,
               rules::Game& game) noexcept;

    // Once a frame, before the game steps: the screens follow the game
    // (its take-off, its end) and time (the countdown); an order lands at
    // `time`, in this frame.
    void update(f32 dt, Seconds time, rules::Game& game) noexcept;

    [[nodiscard]] const view::Flow& flow() const noexcept { return flow_; }
    // The camera the scene is seen through (C13 T4): the presentation under
    // the title (and the news), its glide along the take-off of a game
    // started from the title, the race camera otherwise (« Rejouer » goes
    // straight to it, decision 17).
    [[nodiscard]] view::CameraShot shot(const rules::Game& game) const noexcept;
    // The menu actions the player made since the last call (a screen's
    // button, the HUD's pause button, a screen's key, a tap that starts
    // the game), then 0: each is heard as a click (C17). A focus loss's
    // pause is none.
    [[nodiscard]] u32 take_presses() noexcept {
        const u32 presses = presses_;
        presses_          = 0;
        return presses;
    }
    // The shop's orders since the last call, then none.
    [[nodiscard]] ShopOrders take_shop() noexcept { return std::exchange(shop_, {}); }
    // The new game the screens ordered since the last call (C31), then none.
    [[nodiscard]] std::optional<Launch> take_launch() noexcept {
        return std::exchange(launch_, std::nullopt);
    }
    // The first flight alone. Slow or hold the simulation clock before
    // routing this frame's events. Menus and gestures always use real time.
    void                  start_tutorial(world::World& world, bool touch_primary = false) noexcept;
    [[nodiscard]] Seconds flight_frame(world::World& world, const rules::Game& game, Seconds frame,
                                       Seconds now) noexcept;
    [[nodiscard]] view::FlightHint hint() const noexcept { return hint_; }

    // The lesson supplies a single practice board. A challenge never spends.
    [[nodiscard]] rules::CarpetSupply* carpet_supply(GameShop& shop) noexcept;
    [[nodiscard]] bool                 can_deploy_carpet(const rules::Game& game) const noexcept;

    // Flight offers share the controls' tap recognizer. Apply taps at the
    // end of their fixed step, before reading the game's events.
    [[nodiscard]] view::FlightOffers offers(const rules::Game& game,
                                            const GameShop&    shop) const noexcept;
    void                             buy_offers(rules::Game& game, GameShop& shop);

    // For the debug tools, which cancel a gesture (C19).
    [[nodiscard]] sim::Controls& controls() noexcept { return controls_; }

private:
    // `pressed`: the player's own action, heard as a click when the
    // screens take it.
    void steer(sim::Command command, Seconds time, rules::Game& game, bool pressed) noexcept;
    void obey(view::FlowOrder order, Seconds time, rules::Game& game) noexcept;
    // An intent of the player's: obeyed, and counted as a press when the
    // screens took it (an order, or another screen).
    void press(view::FlowIntent intent, Seconds time, rules::Game& game) noexcept;
    // The shop's orders of a touch, kept for the app (take_shop()).
    void keep_shop(const InterfaceInput& touch) noexcept;

    enum class FlightMode : u8 { Ordinary, Tutorial, Challenge };
    struct OfferTap {
        world::PowerUp power_up;
        Seconds        time;
    };
    FlightMode              mode_   = FlightMode::Ordinary;
    world::PowerUps         bought_ = 0;
    FixedQueue<OfferTap, 2> taps_;

    [[nodiscard]] Seconds offer_time(const rules::Game& game, Seconds delay = 0) const noexcept;
    [[nodiscard]] std::optional<sim::Command>
    control(const input::Event& event, const rules::Game& game, bool on_hud) noexcept;
    std::optional<input::Gesture> first_tap_;
    struct Tutorial final : rules::CarpetSupply {
        // Clang 19 checks optional's constructor traits before GameFlow is complete.
        Tutorial() noexcept;

        usize                  stage = 0;
        std::optional<Seconds> deadline;
        bool                   trial = false;
        [[nodiscard]] bool     take_carpet() override { return std::exchange(trial, false); }
    };
    std::optional<Tutorial> tutorial_;
    view::FlightHint        hint_;
    view::Flow              flow_;
    sim::Controls           controls_;
    view::GameScreen        logged_     = view::GameScreen::Title;
    bool                    from_title_ = false; // this game was started from the title
    u32                     presses_    = 0;
    ShopOrders              shop_;
    std::optional<Launch>   launch_;
};

// What the screens see of the game.
[[nodiscard]] view::GameStatus game_status(const rules::Game& game) noexcept;

} // namespace g2t::app

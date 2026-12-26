#pragma once

#include <g2t/core/types.hpp>
#include <g2t/input/event.hpp>
#include <g2t/sim/command.hpp>
#include <g2t/view/menu_style.hpp>
#include <g2t/view/title_camera.hpp>

#include <optional>
#include <string_view>

namespace g2t::view {

// The game's screens (C13, decision 12), one at a time. The menus are
// drawn over the living scene (decision 1): each screen is a state of the
// interface, never a separate scene.
//
//   Title --tap, Space, Enter--> Departure --the game flies--> Flying
//     ^  \--Nouveautés--> News --Retour, Escape--^               |
//     ^  \--the round button--> Settings --Retour, Escape--^     |
//     ^  \--Hangar, Améliorations--> Shop --Retour, Escape--^ (a glide both ways, C15) |
//     ^  \--Missions--> Missions --Retour, Escape--^ (C31)          |
//     |        \--Jouer le défi, Space, Enter--> Departure (the day's world)
//     |                          | ^--Retour, Escape--+             |
//     |                          +--Crédits--> Credits              |
//     |                                          P, Escape, the HUD's button,
//     |                                                    a focus loss
//     |                                                           v
//     |  <--------------------------- Menu ------------------  Pause <--+
//     |                                 Reprendre, Space, Enter  |      | P, Escape
//     |                                                          v      |
//     |                          Flying <--1.5 s, Resume--- Countdown --+
//     |
//     +--Menu, Escape-- Over <--the game is over-- Flying
//                        |
//                        +--Rejouer, Space, Enter--> Departure (a new game)
//
// « Rejouer » in the pause leads to Departure too (decision 17).
enum class GameScreen : u8 {
    Title,     // the next game waits under the title screen (decisions 1, 20)
    Account,   // account management from settings
    Ranking,   // public or personal leaderboard from the title
    News,      // the changelog, over the waiting game (C13 T5, the user's request)
    Settings,  // music, effects, graphics, over the waiting game (C17 T7, C32)
    Credits,   // the credits, opened from the settings (C32 choice 15 b)
    Shop,      // the shop in its hangar (C15), the camera glides there; the game waits
    Missions,  // the missions and the daily challenge (C31), over the waiting game
    Departure, // the menus leave, the camera glides, the plane takes off (decisions 2, 5)
    Flying,    // playing: the HUD alone
    Pause,     // the pause menu (decision 7)
    Countdown, // 3, 2, 1, « Go ! » before the game moves again (decisions 7, 18)
    Over,      // the end of the game (decision 8)
};

// What the player asks of the screens: a key (decision 10), a touch, a
// button of a screen (C13 T4, T5).
enum class FlowIntent : u8 {
    Primary,   // Space, Enter, a tap where the screen takes one: its main button
    Back,      // Escape: back, or the pause in flight
    Pause,     // P, the HUD's pause button, a focus loss
    Resume,    // « Reprendre » on the pause menu, P while paused
    Account,   // account management from settings
    Ranking,   // public or personal leaderboard from the title
    News,      // the title's « Nouveautés »
    Settings,  // the title's round button (C17 T7)
    Credits,   // the settings' « Crédits » (C32)
    Shop,      // the title's « Hangar » (C15)
    Upgrades,  // « Améliorations » opens the same shop on its bonuses tab
    Missions,  // the title's « Missions » (C31)
    Challenge, // the missions' « Jouer le défi » (C31): the day's world takes off
    Replay,    // « Rejouer » (pause, end of the game)
    Menu,      // « Menu » (pause, end of the game): back to the title
};

enum class ShopTab : u8 { Craft, Bonuses };

// What the game must do after a transition; the app gives it to the rules.
enum class FlowOrder : u8 {
    None,
    Start, // the waiting game starts (its take-off, C13 T3)
    // The daily challenge (C31): the waiting game made the day's world
    // (the app's: rules::Game::play_seed), then it starts like Start.
    Challenge,
    Replay,  // a new game, straight to its take-off, without the title (decision 8)
    ToTitle, // a new game waits under the title (decision 1)
    Pause,
    Resume,
};

// Where the game is, as the app reads it from the rules each frame (the
// view does not know them).
enum class GameStage : u8 {
    Waiting,   // rules::Phase::Ready: the plane waits on its runway
    TakingOff, // C13 T3's take-off
    Flying,
    Ending, // the crash plays out
    Over,
};
struct GameStatus {
    GameStage stage = GameStage::Waiting;
    // The rules would take a new game now (after rules' restart_guard):
    // the end's buttons do nothing before, so that the flow never runs
    // ahead of the game.
    bool restartable = false;
};

struct FlowSettings {
    // The countdown before the game moves again, 0 resumes at once: the
    // pause menu leaves (kMenuStyle.transition.leave, the veil stays), then
    // 3, 2, 1, « Go ! » (decisions 7 and 18: ≈ 1.5 s, four steps of the
    // charter's countdown), as in the gallery's mock-up.
    f32 countdown = kMenuStyle.transition.leave.duration + (4.0f * kMenuStyle.countdown.step);
    // Back from the shop, the camera glides from the hangar to the title
    // (HangarCameraSettings::glide, C15): no game starts before it is there
    // (the take-off's glide starts from the title's camera).
    f32 shop_glide = static_cast<f32>(HangarCameraSettings{}.glide);
};

// The screens' state machine (C13, decision 12): which screen is up, what
// takes it to another, and what the game must do then. It draws nothing
// and knows neither the rules nor the input devices: the app feeds it the
// player's intents and the game's stage, and carries out its orders.
// Never allocates.
//
//     if (const auto intent = flow.key(event.key)) { obey(flow.feed(*intent)); }
//     if (const auto intent = flow.intent(command)) { obey(flow.feed(*intent)); }
//     else if (flow.moves()) { game.push(command); }
//     ...
//     obey(flow.update(dt, {.stage = stage_of(game), .restartable = ...}));
class Flow {
public:
    explicit Flow(const FlowSettings& settings = {}) noexcept : settings_{settings} {}

    // The player's intent, on the current screen; the game's order, if any.
    [[nodiscard]] FlowOrder feed(FlowIntent intent) noexcept;

    // `dt` seconds pass (real time: the menus move while the game is
    // paused) and the game is at `game`: the countdown's end, and the
    // game's own moves (taking off, crashing) change the screen.
    [[nodiscard]] FlowOrder update(f32 dt, const GameStatus& game) noexcept;

    // The intent of a key on the current screen (decision 10): Space and
    // Enter the main button (nothing in flight), Escape back (the pause in
    // flight), P the pause in flight (and out of it, as in C12). Other keys
    // are the game's (sim::Controls).
    [[nodiscard]] std::optional<FlowIntent> key(input::Key key) const noexcept;

    // The intent a command of sim::Controls carries on the current screen:
    // Pause and Resume themselves; on the title, a tap, a swipe or an arrow
    // is the main button (any touch starts the game, decision 20).
    // Elsewhere a tap or a move has none: the menus take touches on their
    // buttons only (decision 7 replaces C12's « touch anywhere resumes »),
    // and a move goes to the game while moves().
    [[nodiscard]] std::optional<FlowIntent> intent(sim::Command command) const noexcept;

    [[nodiscard]] GameScreen screen() const noexcept { return screen_; }
    // The screen before this one (where a transition comes from).
    [[nodiscard]] GameScreen previous() const noexcept { return previous_; }
    // Which tab to open on arrival. The shop owns subsequent changes.
    [[nodiscard]] ShopTab shop_entry() const noexcept { return shop_entry_; }
    // Seconds on this screen.
    [[nodiscard]] f32 time() const noexcept { return time_; }
    // The player's moves go to the game: it is under way and not paused.
    [[nodiscard]] bool moves() const noexcept {
        return screen_ == GameScreen::Departure || screen_ == GameScreen::Flying;
    }

private:
    void go(GameScreen screen) noexcept;
    // A screen the title opens (its buttons).
    void open(FlowIntent intent) noexcept;
    // An intent on the news, the settings or the credits.
    void      browse(FlowIntent intent) noexcept;
    FlowOrder resume() noexcept;
    // « Rejouer » or « Menu » (the pause, the end): a new game.
    FlowOrder leave(FlowIntent intent) noexcept;
    FlowOrder restart(GameScreen screen, FlowOrder order) noexcept;

    FlowSettings settings_;
    GameScreen   screen_     = GameScreen::Title;
    GameScreen   previous_   = GameScreen::Title;
    ShopTab      shop_entry_ = ShopTab::Craft;
    GameScreen   paused_     = GameScreen::Flying; // where a pause goes back to
    f32          time_       = 0.0f;
    GameStatus   game_{};
    // An order that changes the game (a new one, its start) waits for the
    // game to leave this stage: until then, the game's stage does not move
    // the screens (a frame may have no simulation step).
    std::optional<GameStage> ordered_from_;
};

// English names, for logs.
[[nodiscard]] std::string_view name(GameScreen screen) noexcept;
[[nodiscard]] std::string_view name(FlowOrder order) noexcept;

} // namespace g2t::view

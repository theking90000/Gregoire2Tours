#pragma once

#include <g2t/core/types.hpp>
#include <g2t/input/event.hpp>
#include <g2t/platform/file.hpp>
#include <g2t/progress/progress.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/sim/command.hpp>
#include <g2t/ui/batch.hpp>
#include <g2t/ui/font.hpp>
#include <g2t/ui/layout.hpp>
#include <g2t/view/account_screen.hpp>
#include <g2t/view/celebration.hpp>
#include <g2t/view/credits_screen.hpp>
#include <g2t/view/flow.hpp>
#include <g2t/view/hud.hpp>
#include <g2t/view/mission_banner.hpp>
#include <g2t/view/missions_screen.hpp>
#include <g2t/view/news_screen.hpp>
#include <g2t/view/over_screen.hpp>
#include <g2t/view/pause_screen.hpp>
#include <g2t/view/settings_screen.hpp>
#include <g2t/view/shop_screen.hpp>
#include <g2t/view/title_screen.hpp>

#include <optional>
#include <span>
#include <utility>

namespace g2t::app {

// What an input event did to the interface.
struct InterfaceInput {
    // The event belongs to a screen or the HUD: not for sim::Controls.
    bool claimed = false;
    // A screen's button was pressed: what it asks of the screens.
    std::optional<view::FlowIntent> intent;
    // The HUD's pause button was pressed.
    std::optional<sim::Command> command;
    // A value of the settings changed (C32): Interface::settings().
    std::optional<view::SettingRow> changed;
    // The shop (C15): a livery owned looked at, to wear; a purchase
    // confirmed (app::GameShop's, by the card's index); a craft of the row
    // chosen (C33).
    std::optional<usize>              wear;
    std::optional<usize>              buy;
    std::optional<usize>              craft;
    std::optional<view::UpgradeOrder> upgrade;
    bool                              buy_carpet = false;
    std::optional<world::PowerUp>     offer      = std::nullopt;
    bool                              on_hud     = false;
};

// What the interface shows of the progression (C14), read from
// app::GameProgress each frame (standing(), last()).
struct Records {
    progress::Standing               standing; // the title's top bar: the record, the balance
    std::optional<progress::Outcome> last;     // the end's: the last game against the record
    view::ShopFrame                  shop;     // the shop's (C15, app::GameShop::frame())
    view::MissionsFrame missions; // the missions' screen's (C31, GameMissions::frame())
    // The missions in the pause (GameMissions::pause()), at the end
    // (over()), done since the last frame (fresh(): the banner).
    // NOLINTNEXTLINE(readability-redundant-member-init): lets designated initializers leave it out
    std::optional<view::PauseMissions> pause_missions{};
    view::OverMissions                 over_missions{};
    // NOLINTNEXTLINE(readability-redundant-member-init): lets designated initializers leave it out
    std::span<const view::BannerItem> banners{};
    view::FlightHint                  hint{};
    view::FlightOffers                offers{};
    const view::AccountFrame*         account = nullptr;
};

// The game's interface (C12, C13): the HUD and the screens of the menus —
// title, pause and its countdown, end of the game, news, settings, credits,
// the shop (C15), the missions (C31) — each filling its
// own batch, drawn in one (ui::Batch::append: one draw a frame). Created
// once the font has arrived; until then the game plays without it. Reads
// the changelog for the news screen (CHANGELOG.md as it is, C13 T5).
//
//     interface.load(files);                 // each frame, until it is in
//     if (!interface.ready()) { interface.create(font); }
//     const app::InterfaceInput touch = interface.feed(event);
//     renderer.draw(interface.build(flow, game, frame, dt, screen, records, flash),
//                   screen.size);
class Interface {
public:
    // The take-off as the HUD's drop follows it (view::hud_presence).
    struct Takeoff {
        std::optional<Seconds> time; // into the take-off, none in flight
        Seconds                lift_off = 0.0;
    };

    // The screens, once the font is in.
    void               create(const ui::Font& font);
    [[nodiscard]] bool ready() const noexcept { return screens_.has_value(); }

    // Reads the changelog (once; call each frame). It goes to the news
    // screen as soon as both are there.
    void load(platform::FileLoader& files);

    // An event: the screens' buttons first (only the screen up takes
    // touches), then the HUD's.
    [[nodiscard]] InterfaceInput feed(const input::Event& event) noexcept;

    // Once a frame: every part follows the screens and the game, and the
    // frame's batch is filled. `records`: the progression's values (C14);
    // `flash`: the opacity of a crash's white flash under it all (C18,
    // view::SceneView::flash).
    [[nodiscard]] const ui::Batch& build(const view::Flow& flow, const rules::Game& game,
                                         const Takeoff& takeoff, f32 dt, const ui::Screen& screen,
                                         const Records& records, f32 flash = 0.0f) noexcept;

    [[nodiscard]] std::optional<view::AccountInput> take_account() noexcept {
        return screens_ ? screens_->account.take() : std::nullopt;
    }

    // The settings' values (C32): as the save kept them (C14: set_settings
    // at start, app::GameProgress); the app hands them to the sound, and to
    // the save when one changes.
    void                               set_settings(const view::SettingsValues& values) noexcept;
    [[nodiscard]] view::SettingsValues settings() const noexcept { return settings_; }
    // The effects' level was let go or stepped since the last call: the
    // app plays the trial sound (C32 decision 9), once.
    [[nodiscard]] bool take_trial() noexcept { return std::exchange(trial_, false); }

    // The shop's card looked at (none before the font): the livery the
    // plane shows in the shop (app::GameShop::update).
    [[nodiscard]] std::optional<usize> looked_livery() const noexcept {
        return screens_ ? std::optional<usize>{screens_->shop.looked()} : std::nullopt;
    }
    // Where the shop shows the parked craft (the camera's
    // view::FrameContext::plane_room), as last built.
    [[nodiscard]] std::optional<Rect> shop_plane_room() const noexcept {
        return screens_ ? screens_->shop.plane_room() : std::nullopt;
    }

    // The celebrations' sounds the screens asked for in the last build
    // (C37), once: app::GameSound plays them (SoundScene::cues).
    [[nodiscard]] std::span<const view::Cue> take_cues() noexcept {
        const std::span<const view::Cue> cues = cues_.view();
        cues_.clear(); // the view stays valid until the next build
        return cues;
    }

    // The HUD, for the debug text's place (none before the font).
    [[nodiscard]] const view::Hud* hud() const noexcept {
        return screens_ ? &screens_->hud : nullptr;
    }

private:
    struct Screens {
        explicit Screens(const ui::Font& font);

        view::Hud            hud;
        view::TitleScreen    title;
        view::AccountScreen  account;
        view::PauseScreen    pause;
        view::OverScreen     over;
        view::NewsScreen     news;
        view::SettingsScreen settings;
        view::CreditsScreen  credits;
        view::ShopScreen     shop;
        view::MissionsScreen missions;
        view::MissionBanner  banner; // « Mission accomplie ! » in flight (C31)
    };

    std::optional<Screens> screens_;       // once the font is in
    view::SettingsValues   settings_;      // the settings' (theirs once the screens are in)
    bool                   trial_ = false; // take_trial()
    view::Cues             cues_;          // take_cues()
    ui::Batch              batch_;         // the frame's: the HUD, then the screens over it

    std::optional<platform::FileRequest> changelog_request_;
    std::optional<view::Changelog>       changelog_; // read, waiting for the screen
    bool                                 changelog_done_ = false;
};

} // namespace g2t::app

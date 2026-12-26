#pragma once

#include <g2t/assets/library.hpp>
#include <g2t/core/asset_id.hpp>
#include <g2t/core/types.hpp>
#include <g2t/platform/file.hpp>
#include <g2t/progress/crafts.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/save/saves.hpp>
#include <g2t/view/craft_look.hpp>
#include <g2t/view/flow.hpp>
#include <g2t/view/shop_screen.hpp>

#include <optional>
#include <string>
#include <vector>

namespace g2t::app {

// The crafts to draw (C15, C33), each once its model has arrived: on the
// runway, the craft flown in the livery it wears; parked in the hangar, the
// craft and livery looked at in the shop, kept after it (as the camera
// glides back from the hangar, the parked craft still in sight) until the
// next visit.
struct PlaneLooks {
    view::CraftLook plane  = view::kAirlinerLook;
    view::CraftLook parked = view::kAirlinerLook;
};

// The craft `craft` in `livery` as the view draws it (C33): its model, its
// points and its spinning parts' models.
[[nodiscard]] view::CraftLook look_of(const progress::Craft&  craft,
                                      const progress::Livery& livery) noexcept;

// The shop's link to the app (C15 T5, C33 T4): the craft catalog (assets/
// crafts.json, read once), the row of crafts and the cards the shop screen
// shows (from the profile: progress::owns, flown, worn), the purchases and
// the choices written to the save (progress::buy, progress::fly), and the
// crafts to draw (PlaneLooks): the one flown in the livery it wears, and the
// one looked at in the shop for the hangar's deck, each once it has arrived
// (loaded on demand, C02: asked for here at a high priority, its spinning
// parts with it); until then each keeps the one it had.
//
//     shop.load(files);                                   // each frame, until it is in
//     const app::PlaneLooks looks = shop.update(flow.screen(), interface.looked_livery(),
//     library); context.plane_craft = looks.plane;  context.parked_craft = looks.parked;
//     records.shop = shop.frame();                        // the shop screen's
//     shop.choose(craft); shop.buy(card); shop.wear(card); // the screen's orders
class GameShop final : public rules::CarpetSupply {
public:
    // `saves` (loaded) must outlive it.
    explicit GameShop(save::Saves& saves) noexcept : saves_(&saves) {}

    // Reads the catalog (once; call each frame).
    void               load(platform::FileLoader& files);
    [[nodiscard]] bool ready() const noexcept { return catalog_.has_value(); }

    // To try a craft without buying it (C33 T3: --craft=, --livery=): the
    // plane flies it, nothing written to the save (the shop shows what the
    // player owns). An empty livery: the craft's first; unknown ids are
    // logged and ignored once the catalog is in.
    void try_on(std::string craft, std::string livery);

    // Once a frame: the crafts the planes show on `screen` (in the shop,
    // the card `looked` at of the craft shown, for the parked one), their
    // models asked for; the crafts to draw.
    [[nodiscard]] PlaneLooks update(view::GameScreen screen, std::optional<usize> looked,
                                    assets::Library& library);

    // What the shop screen shows: the balance, the crafts and the one
    // shown, its cards, the one worn, and whether the livery looked at is
    // still on its way, or could not be read.
    [[nodiscard]] view::ShopFrame frame() const noexcept;

    // The player chose a craft of the row (C33): shown on the deck, flown
    // at once if owned (as a livery, decision 9).
    void choose(usize craft);
    // The player wears the card's livery (one owned: decision 9), on the
    // craft shown, which is then flown.
    void wear(usize card);
    // The player confirmed buying: the craft shown, if not owned yet (C33,
    // with its first livery), else the card's livery; bought if the balance
    // covers it, then flown at once (decision 8).
    void buy(usize card);

    // A one-flight effect only starts after its debit reaches local storage.
    [[nodiscard]] u64  flight_balance() const noexcept;
    [[nodiscard]] bool buy_for_flight(world::PowerUp power_up);
    bool               buy_carpet();
    [[nodiscard]] bool take_carpet() override;

    // Independent of the craft. Read again before each launch.
    [[nodiscard]] rules::PowerUpLevels levels() const noexcept;
    void                               upgrade(world::PowerUp power_up, u32 target);

    // Rebuild the craft list and the cards after a remote merge.
    void refresh();

private:
    [[nodiscard]] bool commit_purchase(save::Profile& profile);
    // The craft and livery the runway's plane shows (a trial's, or the
    // profile's).
    [[nodiscard]] const progress::Craft&
    flown_craft(const progress::CraftCatalog& catalog) const noexcept;
    [[nodiscard]] const progress::Livery&
    flown_livery(const progress::CraftCatalog& catalog) const noexcept;

    save::Saves*                          saves_;
    std::optional<platform::FileRequest>  request_;
    bool                                  done_ = false;
    std::optional<progress::CraftCatalog> catalog_;
    std::vector<view::ShopCraft>          crafts_;          // the catalog's order
    std::vector<view::ShopCard>           cards_;           // the craft shown's liveries
    usize                                 flown_       = 0; // the craft flown
    usize                                 livery_      = 0; // the livery it wears
    usize                                 shown_craft_ = 0; // in the shop
    usize                                 worn_        = 0; // its card worn (past them: none)
    // A craft just chosen (or a visit begun): the screen's card looked at
    // is still the last craft's for a frame.
    bool                                   stale_look_ = false;
    std::optional<std::string>             trial_craft_;
    std::string                            trial_livery_;
    std::optional<std::pair<usize, usize>> trial_; // craft, livery: resolved
    PlaneLooks                             shown_; // the crafts drawn
    view::GameScreen                       screen_      = view::GameScreen::Title;
    bool                                   loading_     = false; // the one looked at is coming
    bool                                   unavailable_ = false; // or could not be read
};

} // namespace g2t::app

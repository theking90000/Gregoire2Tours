#pragma once

#include <g2t/assets/library.hpp>
#include <g2t/core/asset_id.hpp>
#include <g2t/core/types.hpp>
#include <g2t/platform/file.hpp>
#include <g2t/progress/liveries.hpp>
#include <g2t/save/saves.hpp>
#include <g2t/view/flow.hpp>
#include <g2t/view/shop_screen.hpp>

#include <optional>
#include <vector>

namespace g2t::app {

// The shop's link to the app (C15 T5): the livery catalog (assets/
// liveries.json, read once), the cards the shop screen shows (from the
// profile: progress::owns, progress::worn), the purchases and the livery
// worn written to the save (progress::buy, progress::wear), and the
// plane's model to draw: the livery looked at in the shop, else the one
// worn, each once it has arrived (loaded on demand, C02: asked for here at
// a high priority); until then the plane keeps the one it had.
//
//     shop.load(files);                                   // each frame, until it is in
//     context.plane_model = shop.update(flow.screen(), interface.looked_livery(), library);
//     records.shop = shop.frame();                        // the shop screen's
//     if (touch.buy) { shop.buy(*touch.buy); }  if (touch.wear) { shop.wear(*touch.wear); }
class GameShop {
public:
    // `saves` (loaded) must outlive it.
    explicit GameShop(save::Saves& saves) noexcept : saves_(&saves) {}

    // Reads the catalog (once; call each frame).
    void               load(platform::FileLoader& files);
    [[nodiscard]] bool ready() const noexcept { return catalog_.has_value(); }

    // Once a frame: the livery the plane shows on `screen` (in the shop, the
    // card `looked` at), its model asked for; the model to draw.
    [[nodiscard]] AssetId update(view::GameScreen screen, std::optional<usize> looked,
                                 assets::Library& library);

    // What the shop screen shows: the balance, the cards, the one worn, and
    // whether the livery looked at is still on its way.
    [[nodiscard]] view::ShopFrame frame() const noexcept;

    // The player wears the card's livery (one owned: decision 9).
    void wear(usize card);
    // The player confirmed buying the card's livery: bought if the balance
    // covers it, then worn at once (decision 8).
    void buy(usize card);

private:
    // The cards and the livery worn again, from the profile (at load and
    // after a change).
    void refresh();

    save::Saves*                           saves_;
    std::optional<platform::FileRequest>   request_;
    bool                                   done_ = false;
    std::optional<progress::LiveryCatalog> catalog_;
    std::vector<view::ShopCard>            cards_; // the catalog's order
    usize                                  worn_    = 0;
    AssetId                                shown_   = {};    // the plane's model drawn
    bool                                   loading_ = false; // the one looked at is coming
};

} // namespace g2t::app

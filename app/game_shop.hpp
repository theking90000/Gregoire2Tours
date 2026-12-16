#pragma once

#include <g2t/assets/library.hpp>
#include <g2t/core/asset_id.hpp>
#include <g2t/core/types.hpp>
#include <g2t/platform/file.hpp>
#include <g2t/progress/liveries.hpp>
#include <g2t/save/saves.hpp>
#include <g2t/view/flow.hpp>
#include <g2t/view/scene_view.hpp>
#include <g2t/view/shop_screen.hpp>

#include <optional>
#include <vector>

namespace g2t::app {

// The plane's models to draw (C15), each once it has arrived: on the
// runway, the livery worn; parked in the hangar, the one looked at in the
// shop, kept after it (as the camera glides back from the hangar, the
// parked plane still in sight) until the next visit.
struct PlaneModels {
    AssetId plane  = view::kPlaneModel;
    AssetId parked = view::kPlaneModel;
};

// The shop's link to the app (C15 T5): the livery catalog (assets/
// liveries.json, read once), the cards the shop screen shows (from the
// profile: progress::owns, progress::worn), the purchases and the livery
// worn written to the save (progress::buy, progress::wear), and the
// plane's models to draw (PlaneModels): the livery worn, and the one looked
// at in the shop for the plane parked there, each once it has arrived
// (loaded on demand, C02: asked for here at a high priority); until then
// each plane keeps the one it had.
//
//     shop.load(files);                                   // each frame, until it is in
//     const app::PlaneModels models = shop.update(flow.screen(), interface.looked_livery(),
//     library); context.plane_model = models.plane;  context.parked_model = models.parked;
//     records.shop = shop.frame();                        // the shop screen's
//     if (touch.buy) { shop.buy(*touch.buy); }  if (touch.wear) { shop.wear(*touch.wear); }
class GameShop {
public:
    // `saves` (loaded) must outlive it.
    explicit GameShop(save::Saves& saves) noexcept : saves_(&saves) {}

    // Reads the catalog (once; call each frame).
    void               load(platform::FileLoader& files);
    [[nodiscard]] bool ready() const noexcept { return catalog_.has_value(); }

    // Once a frame: the liveries the planes show on `screen` (in the shop,
    // the card `looked` at for the parked one), their models asked for; the
    // models to draw.
    [[nodiscard]] PlaneModels update(view::GameScreen screen, std::optional<usize> looked,
                                     assets::Library& library);

    // What the shop screen shows: the balance, the cards, the one worn, and
    // whether the livery looked at is still on its way, or could not be read.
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
    usize                                  worn_ = 0;
    PlaneModels                            shown_;               // the planes' models drawn
    bool                                   loading_     = false; // the one looked at is coming
    bool                                   unavailable_ = false; // or could not be read
};

} // namespace g2t::app

#include "game_shop.hpp"

#include <g2t/core/log.hpp>
#include <g2t/progress/progress.hpp>
#include <g2t/progress/shop.hpp>
#include <g2t/view/scene_view.hpp>
#include <g2t/world/runway.hpp>

#include <cstring>
#include <string>
#include <string_view>

namespace g2t::app {
namespace {

// Written by `just assets` next to the catalog (tools/assets/liveries.mjs).
constexpr std::string_view kLiveriesPath = "liveries.json";

// The livery worn and the hangar come before the background's models; the
// livery looked at in the shop before everything.
constexpr assets::Priority kWornPriority   = 100;
constexpr assets::Priority kLookedPriority = 200;

[[nodiscard]] view::ShopTier tier_of(std::string_view tier) noexcept {
    if (tier == "common") {
        return view::ShopTier::Common;
    }
    if (tier == "fine") {
        return view::ShopTier::Fine;
    }
    if (tier == "rare") {
        return view::ShopTier::Rare;
    }
    return view::ShopTier::Free;
}

// Whether `model` can be drawn: the standard plane always (essential).
[[nodiscard]] bool arrived(const assets::Library& library, AssetId model) noexcept {
    return model == view::kPlaneModel || library.state(model) == assets::LoadState::Ready;
}

} // namespace

void GameShop::load(platform::FileLoader& files) {
    if (done_) {
        return;
    }
    if (!request_) {
        request_ = files.request(kLiveriesPath);
        if (!request_) {
            return; // the loader is full: next frame
        }
    }
    if (files.status(*request_) == platform::FileStatus::Pending) {
        return;
    }
    done_     = true;
    auto data = files.take(*request_);
    if (!data) {
        log::warning("shop: no liveries: {}", data.error().message());
        return;
    }
    std::string json(data->size(), '\0');
    std::memcpy(json.data(), data->data(), data->size());
    auto catalog = progress::LiveryCatalog::parse(json, kLiveriesPath);
    if (!catalog) {
        log::warning("shop: no liveries: {}", catalog.error());
        return;
    }
    const progress::LiveryCatalog& liveries = catalog_.emplace(std::move(*catalog));
    cards_.reserve(liveries.size());
    refresh();
    log::info("shop: {} liveries, wearing {}", liveries.size(), liveries.liveries()[worn_].id);
}

void GameShop::refresh() {
    if (!catalog_) {
        return;
    }
    const save::Profile& profile = saves_->profile();
    cards_.clear();
    for (const progress::Livery& livery : catalog_->liveries()) {
        cards_.push_back({
            .name      = livery.name,
            .tier_name = livery.tier_name,
            .tier      = tier_of(livery.tier),
            .price     = livery.price,
            .colors    = livery.colors,
            .owned     = progress::owns(profile, livery),
        });
    }
    worn_ = catalog_->index_of(progress::worn(profile, *catalog_).id).value_or(0);
}

PlaneModels GameShop::update(view::GameScreen screen, std::optional<usize> looked,
                             assets::Library& library) {
    loading_     = false;
    unavailable_ = false;
    // The hangar the shop glides to, before the background's models: its
    // variant alone (on demand, C15 T6).
    const world::HangarSettings hangar{};
    static_cast<void>(library.request(hangar.model, kWornPriority, hangar.variant));
    if (!catalog_) {
        return shown_;
    }
    const std::span<const progress::Livery> liveries = catalog_->liveries();
    const AssetId                           worn     = liveries[worn_].model_id;
    if (worn != view::kPlaneModel) {
        static_cast<void>(library.request(worn, kWornPriority));
    }
    if (arrived(library, worn)) {
        shown_.plane = worn;
    }
    // The plane parked in the hangar: the card looked at, in the shop only;
    // out of it, the last one, still in sight as the camera glides back.
    if (screen != view::GameScreen::Shop) {
        return shown_;
    }
    AssetId wanted = worn;
    if (looked && *looked < liveries.size()) {
        wanted = liveries[*looked].model_id;
        if (wanted != view::kPlaneModel) {
            static_cast<void>(library.request(wanted, kLookedPriority));
        }
    }
    if (arrived(library, wanted)) {
        shown_.parked = wanted;
    } else if (library.state(wanted) == assets::LoadState::Failed) {
        // Logged by the library, never retried: the plane keeps the livery
        // it has; it can still be bought.
        unavailable_ = true;
    } else {
        loading_ = true;
    }
    return shown_;
}

view::ShopFrame GameShop::frame() const noexcept {
    return {
        .balance     = progress::standing(saves_->profile()).coins,
        .cards       = cards_,
        .worn        = worn_,
        .loading     = loading_,
        .unavailable = unavailable_,
    };
}

void GameShop::wear(usize card) {
    if (!catalog_ || card >= catalog_->size()) {
        return;
    }
    const progress::Livery& livery = catalog_->liveries()[card];
    if (card == worn_) {
        return; // nothing to write
    }
    if (progress::wear(saves_->change_profile(), saves_->device(), livery, saves_->wall_time())) {
        log::info("shop: wearing {}", livery.id);
    }
    refresh();
}

void GameShop::buy(usize card) {
    if (!catalog_ || card >= catalog_->size()) {
        return;
    }
    const progress::Livery&  livery = catalog_->liveries()[card];
    const progress::Purchase bought =
        progress::buy(saves_->change_profile(), saves_->device(), livery);
    if (bought == progress::Purchase::TooPoor) {
        log::warning("shop: {} not bought: {} coins short", livery.id,
                     livery.price - progress::standing(saves_->profile()).coins);
        return;
    }
    if (bought == progress::Purchase::Bought) {
        log::info("shop: bought {} for {} coins (balance {})", livery.id, livery.price,
                  progress::standing(saves_->profile()).coins);
    }
    static_cast<void>(
        progress::wear(saves_->change_profile(), saves_->device(), livery, saves_->wall_time()));
    refresh();
}

} // namespace g2t::app

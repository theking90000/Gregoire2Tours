#include "game_shop.hpp"

#include <g2t/core/log.hpp>
#include <g2t/progress/progress.hpp>
#include <g2t/progress/shop.hpp>
#include <g2t/view/scene_view.hpp>
#include <g2t/world/runway.hpp>

#include <algorithm>
#include <cstring>
#include <string>
#include <string_view>
#include <utility>

namespace g2t::app {
namespace {

// Written by `just assets` next to the catalog (tools/assets/crafts.mjs).
constexpr std::string_view kCraftsPath = "crafts.json";

// The craft flown and the hangar come before the background's models; the
// one looked at in the shop before everything.
constexpr assets::Priority kWornPriority   = 100;
constexpr assets::Priority kLookedPriority = 200;

static_assert(view::CraftLook::kMaxParts == progress::kMaxCraftParts);
static_assert(std::tuple_size_v<decltype(view::CraftLook::trails)> == progress::kMaxCraftPoints);
static_assert(std::tuple_size_v<decltype(view::CraftLook::nozzles)> == progress::kMaxCraftPoints);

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

// The renderer keeps the previous character on screen until the full
// silhouette arrives. Keep the shop's loading hint for the same interval.
[[nodiscard]] assets::LoadState preview_state(const assets::Library& library,
                                              const view::CraftLook& look) noexcept {
    if (look.model == view::kPlaneModel) {
        return assets::LoadState::Ready;
    }
    const auto body = library.state(look.model);
    if (body == assets::LoadState::Ready && look.articulated()) {
        for (const auto& part : look.spinning()) {
            const auto state = library.state(part.model);
            if (state != assets::LoadState::Ready) {
                return state;
            }
        }
    }
    return body;
}

// Asks for a craft's model and its spinning parts'.
void request(assets::Library& library, const view::CraftLook& look, assets::Priority priority) {
    if (look.model != view::kPlaneModel) {
        static_cast<void>(library.request(look.model, priority));
    }
    for (const view::CraftPart& part : look.spinning()) {
        static_cast<void>(library.request(part.model, priority));
    }
}

} // namespace

view::CraftLook look_of(const progress::Craft& craft, const progress::Livery& livery) noexcept {
    view::CraftLook look{
        .model       = livery.model_id,
        .centre      = craft.centre,
        .preview_yaw = craft.preview_yaw,
        .body_at     = craft.body_at,
        .duck_pitch  = craft.duck_pitch,
        .duck_shift  = craft.duck_shift,
        .jump_turn   = craft.jump_turn,
        .explosion   = craft.explosion,
    };
    for (usize i = 0; i < std::min(craft.trails.size(), look.trails.size()); ++i) {
        look.trails.at(i) = craft.trails[i];
        ++look.trail_count;
    }
    for (usize i = 0; i < std::min(craft.nozzles.size(), look.nozzles.size()); ++i) {
        look.nozzles.at(i) = craft.nozzles[i];
        ++look.nozzle_count;
    }
    const usize parts = std::min({craft.parts.size(), livery.parts.size(), look.parts.size()});
    for (usize i = 0; i < parts; ++i) {
        const progress::CraftPart& part = craft.parts[i];
        look.parts.at(i)                = {
            .model      = livery.parts[i],
            .at         = part.at,
            .pivot      = part.pivot,
            .axis       = part.axis,
            .speed      = part.speed,
            .swing      = part.swing,
            .fold       = part.fold,
            .slide      = part.slide,
            .parent     = part.parent,
            .jump_fold  = part.jump_fold,
            .jump_slide = part.jump_slide,
        };
        ++look.part_count;
    }
    return look;
}

void GameShop::load(platform::FileLoader& files) {
    if (done_) {
        return;
    }
    if (!request_) {
        request_ = files.request(kCraftsPath);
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
        log::warning("shop: no crafts: {}", data.error().message());
        return;
    }
    std::string json(data->size(), '\0');
    std::memcpy(json.data(), data->data(), data->size());
    auto catalog = progress::CraftCatalog::parse(json, kCraftsPath);
    if (!catalog) {
        log::warning("shop: no crafts: {}", catalog.error());
        return;
    }
    const progress::CraftCatalog& crafts = catalog_.emplace(std::move(*catalog));
    crafts_.reserve(crafts.size());
    usize most = 0;
    for (const progress::Craft& craft : crafts.crafts()) {
        most = std::max(most, craft.liveries.size());
    }
    cards_.reserve(most);
    if (trial_craft_) {
        const progress::Craft* craft =
            trial_craft_->empty() ? crafts.craft_of(trial_livery_) : crafts.find(*trial_craft_);
        if (craft == nullptr) {
            log::warning("shop: no craft \"{}{}\" to try", *trial_craft_, trial_livery_);
        } else if (!trial_livery_.empty() && craft->find(trial_livery_) == nullptr) {
            log::warning("shop: {} has no livery \"{}\" to try", craft->id, trial_livery_);
        } else {
            trial_ = {crafts.index_of(craft->id).value_or(0),
                      trial_livery_.empty() ? 0 : craft->index_of(trial_livery_).value_or(0)};
            log::info("shop: trying {} in {} (not bought, not saved)", craft->id,
                      craft->liveries[trial_->second].id);
        }
    }
    refresh();
    shown_craft_ = flown_;
    refresh();
    log::info("shop: {} crafts, flying {} in {}", crafts.size(), flown_craft(crafts).id,
              flown_livery(crafts).id);
}

void GameShop::try_on(std::string craft, std::string livery) {
    if (craft.empty() && livery.empty()) {
        return; // the player's own
    }
    if (craft.empty()) {
        // A livery alone: its own craft (livery ids are unique).
        trial_livery_ = std::move(livery);
        trial_craft_  = std::string{};
        return;
    }
    trial_craft_  = std::move(craft);
    trial_livery_ = std::move(livery);
}

const progress::Craft& GameShop::flown_craft(const progress::CraftCatalog& catalog) const noexcept {
    return catalog.crafts()[trial_ ? trial_->first : flown_];
}

const progress::Livery&
GameShop::flown_livery(const progress::CraftCatalog& catalog) const noexcept {
    return flown_craft(catalog).liveries[trial_ ? trial_->second : livery_];
}

void GameShop::refresh() {
    if (!catalog_) {
        return;
    }
    const save::Profile&          profile = saves_->profile();
    const progress::CraftCatalog& catalog = *catalog_;
    const progress::Craft&        flown   = progress::flown(profile, catalog);
    flown_                                = catalog.index_of(flown.id).value_or(0);
    livery_ = flown.index_of(progress::worn(profile, flown).id).value_or(0);
    crafts_.clear();
    for (const progress::Craft& craft : catalog.crafts()) {
        crafts_.push_back({
            .name  = craft.name,
            .price = craft.price,
            .owned = progress::owns(profile, craft),
        });
    }
    shown_craft_                 = std::min(shown_craft_, catalog.size() - 1);
    const progress::Craft& shown = catalog.crafts()[shown_craft_];
    const bool             owned = progress::owns(profile, shown);
    cards_.clear();
    for (const progress::Livery& livery : shown.liveries) {
        cards_.push_back({
            .name      = livery.name,
            .tier_name = livery.tier_name,
            .tier      = tier_of(livery.tier),
            .price     = livery.price,
            .colors    = livery.colors,
            .owned     = owned && progress::owns(profile, livery),
        });
    }
    // The card worn: the craft's own choice, if it is the one flown.
    worn_ = shown_craft_ == flown_ ? livery_ : cards_.size();
}

PlaneLooks GameShop::update(view::GameScreen screen, std::optional<usize> looked,
                            assets::Library& library) {
    loading_     = false;
    unavailable_ = false;
    // The hangar the shop glides to, before the background's models: its
    // variant alone (on demand, C15 T6).
    const world::HangarSettings hangar{};
    static_cast<void>(library.request(hangar.model, kWornPriority, hangar.variant));
    const view::GameScreen before = std::exchange(screen_, screen);
    if (!catalog_) {
        return shown_;
    }
    const progress::CraftCatalog& catalog = *catalog_;
    if (screen == view::GameScreen::Shop && before != view::GameScreen::Shop) {
        // Each visit starts on the craft flown.
        shown_craft_ = flown_;
        stale_look_  = true;
        refresh();
    }
    const view::CraftLook flown = look_of(flown_craft(catalog), flown_livery(catalog));
    request(library, flown, kWornPriority);
    if (flown.model == view::kPlaneModel ||
        library.state(flown.model) == assets::LoadState::Ready) {
        shown_.plane = flown;
    }
    // The craft parked in the hangar: the card looked at, in the shop only;
    // out of it, the last one, still in sight as the camera glides back.
    if (screen != view::GameScreen::Shop) {
        return shown_;
    }
    const progress::Craft& craft = catalog.crafts()[shown_craft_];
    usize                  card  = worn_ < craft.liveries.size() ? worn_ : 0;
    if (looked && !stale_look_) {
        card = std::min(*looked, craft.liveries.size() - 1);
    }
    stale_look_                  = false;
    const view::CraftLook wanted = look_of(craft, craft.liveries[card]);
    request(library, wanted, kLookedPriority);
    const auto state = preview_state(library, wanted);
    if (state == assets::LoadState::Ready) {
        shown_.parked = wanted;
    } else if (state == assets::LoadState::Failed) {
        // Logged by the library, never retried: the craft keeps the livery
        // it has; it can still be bought.
        unavailable_ = true;
    } else {
        loading_ = true;
    }
    return shown_;
}

view::ShopFrame GameShop::frame() const noexcept {
    view::ShopFrame frame{
        .balance         = progress::standing(saves_->profile()).coins,
        .cards           = cards_,
        .worn            = worn_,
        .crafts          = crafts_,
        .craft           = shown_craft_,
        .loading         = loading_,
        .unavailable     = unavailable_,
        .carpets         = progress::carpets(saves_->profile()),
        .carpet_price    = progress::kCarpetPrice,
        .carpet_writable = !saves_->profile_read_only(),
    };
    constexpr rules::PowerUpRules kRules{};
    const auto                    owned = levels();
    for (usize i = 0; i < owned.size(); ++i) {
        const auto power    = static_cast<world::PowerUp>(i);
        const u32  level    = owned.at(i);
        frame.bonuses.at(i) = {
            .level        = level,
            .price        = progress::upgrade_price(level),
            .seconds      = static_cast<u32>(kRules.duration(power, level)),
            .next_seconds = static_cast<u32>(kRules.duration(power, level + 1)),
        };
    }
    return frame;
}

u64 GameShop::flight_balance() const noexcept {
    return saves_->profile_read_only() ? 0 : progress::standing(saves_->profile()).coins;
}

bool GameShop::buy_for_flight(world::PowerUp power_up) {
    if (saves_->profile_read_only()) {
        return false;
    }
    auto profile = saves_->profile();
    if (!progress::buy_for_flight(profile, saves_->device(), power_up) ||
        !commit_purchase(profile)) {
        return false;
    }
    log::info("shop: bought {} for this flight (balance {})", world::name(power_up),
              flight_balance());
    return true;
}

bool GameShop::buy_carpet() {
    if (saves_->profile_read_only()) {
        return false;
    }
    auto profile = saves_->profile();
    return progress::buy_carpet(profile, saves_->device()) && commit_purchase(profile);
}

bool GameShop::take_carpet() {
    if (saves_->profile_read_only()) {
        return false;
    }
    auto profile = saves_->profile();
    return progress::use_carpet(profile, saves_->device()) && commit_purchase(profile);
}

bool GameShop::commit_purchase(save::Profile& profile) {
    // A failed write is retried by Saves. Put back the previous profile,
    // including any unrelated pending changes, before that can happen.
    std::swap(profile, saves_->change_profile());
    saves_->flush();
    if (saves_->profile_pending()) {
        saves_->change_profile() = std::move(profile);
        return false;
    }
    return true;
}

rules::PowerUpLevels GameShop::levels() const noexcept {
    return progress::power_up_levels(saves_->profile());
}

void GameShop::upgrade(world::PowerUp power_up, u32 target) {
    if (progress::buy(saves_->change_profile(), saves_->device(), power_up, target) ==
        progress::Purchase::Bought) {
        saves_->flush();
        log::info("shop: upgraded {} to level {}", world::name(power_up), target);
    }
}

void GameShop::choose(usize craft) {
    if (!catalog_ || craft >= catalog_->size() || craft == shown_craft_) {
        return;
    }
    shown_craft_                   = craft;
    stale_look_                    = true;
    const progress::Craft& chosen  = catalog_->crafts()[craft];
    const save::Profile&   profile = saves_->profile();
    if (progress::owns(profile, chosen) && craft != flown_) {
        // Flown at once, in the livery it wears (decision 9).
        const progress::Livery& livery = progress::worn(profile, chosen);
        if (progress::fly(saves_->change_profile(), saves_->device(), chosen, livery,
                          saves_->wall_time())) {
            log::info("shop: flying {} in {}", chosen.id, livery.id);
        }
    }
    refresh();
}

void GameShop::wear(usize card) {
    if (!catalog_) {
        return;
    }
    const progress::Craft& craft = catalog_->crafts()[shown_craft_];
    if (card >= craft.liveries.size() || (shown_craft_ == flown_ && card == livery_)) {
        return; // nothing to write
    }
    const progress::Livery& livery = craft.liveries[card];
    if (progress::fly(saves_->change_profile(), saves_->device(), craft, livery,
                      saves_->wall_time())) {
        log::info("shop: flying {} in {}", craft.id, livery.id);
    }
    refresh();
}

void GameShop::buy(usize card) {
    if (!catalog_) {
        return;
    }
    const progress::Craft& craft = catalog_->crafts()[shown_craft_];
    if (card >= craft.liveries.size()) {
        return;
    }
    // A craft not owned yet first (C33 decision 7): with its first livery.
    const bool               whole  = !progress::owns(saves_->profile(), craft);
    const progress::Livery&  livery = whole ? craft.liveries.front() : craft.liveries[card];
    const std::string_view   what   = whole ? craft.id : livery.id;
    const u64                price  = whole ? craft.price : livery.price;
    const progress::Purchase bought =
        whole ? progress::buy(saves_->change_profile(), saves_->device(), craft)
              : progress::buy(saves_->change_profile(), saves_->device(), livery);
    if (bought == progress::Purchase::TooPoor) {
        log::warning("shop: {} not bought: {} coins short", what,
                     price - progress::standing(saves_->profile()).coins);
        return;
    }
    if (bought == progress::Purchase::Bought) {
        log::info("shop: bought {} for {} coins (balance {})", what, price,
                  progress::standing(saves_->profile()).coins);
    }
    static_cast<void>(progress::fly(saves_->change_profile(), saves_->device(), craft, livery,
                                    saves_->wall_time()));
    refresh();
}

} // namespace g2t::app

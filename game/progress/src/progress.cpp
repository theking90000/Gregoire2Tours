#include <g2t/progress/progress.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <string>

namespace g2t::progress {
namespace {

[[nodiscard]] u64 rounded(f64 value) noexcept {
    return static_cast<u64>(std::max(0.0, std::round(value)));
}

// A game's values as `state` holds them.
[[nodiscard]] FinishedGame game_of(const rules::GameState& state, bool abandoned) noexcept {
    return {
        .score     = rounded(state.score.points()),
        .distance  = rounded(state.score.distance),
        .coins     = state.coins,
        .abandoned = abandoned,
        .met       = state.met,
    };
}

// The field `key` of a family of the profile, added when absent.
template <typename Map>
[[nodiscard]] Map::mapped_type& field(Map& map, std::string_view key) {
    const auto found = map.find(key);
    if (found != map.end()) {
        return found->second;
    }
    return map.try_emplace(std::string(key)).first->second;
}

[[nodiscard]] i64 as_best(u64 value) noexcept {
    return static_cast<i64>(
        std::min<u64>(value, static_cast<u64>(std::numeric_limits<i64>::max())));
}

void count(save::Profile& profile, std::string_view key, std::string_view device, u64 amount) {
    if (amount > 0) {
        field(profile.counters, key).add(device, amount);
    }
}

} // namespace

std::optional<FinishedGame> finished(const rules::GameState& before,
                                     const rules::GameState& after) noexcept {
    if (after.game == before.game) {
        if (before.ending == rules::Ending::None && after.ending != rules::Ending::None) {
            return game_of(after, false);
        }
        return std::nullopt;
    }
    // A new game: the one before was abandoned, unless it had ended (and
    // was counted then) or had not flown yet.
    const bool flew =
        before.phase == rules::Phase::Flying || before.phase == rules::Phase::Crashing;
    if (flew && before.ending == rules::Ending::None) {
        return game_of(before, true);
    }
    return std::nullopt;
}

std::optional<FinishedGame> left(const rules::GameState& state) noexcept {
    const bool flies = state.phase == rules::Phase::Flying || state.phase == rules::Phase::Crashing;
    if (flies && state.ending == rules::Ending::None) {
        return game_of(state, true);
    }
    return std::nullopt;
}

Outcome record(save::Profile& profile, std::string_view device, const FinishedGame& game) {
    const Outcome outcome{
        .score         = game.score,
        .previous_best = static_cast<u64>(std::max<i64>(0, profile.best_of(keys::kBestScore))),
        .new_best      = game.score > 0 && as_best(game.score) > profile.best_of(keys::kBestScore),
        .first_game    = profile.total(keys::kGames) == 0,
    };
    field(profile.best, keys::kBestScore).offer(as_best(game.score));
    field(profile.best, keys::kBestDistance).offer(as_best(game.distance));
    count(profile, keys::kCoinsEarned, device, game.coins);
    count(profile, keys::kGames, device, 1);
    count(profile, keys::kDistance, device, game.distance);
    count(profile, keys::kCoinsTaken, device, game.coins);
    count(profile, keys::kCrashes, device, game.abandoned ? 0 : 1);
    if (game.met != 0) {
        save::IdSet& met = field(profile.sets, keys::kMetObstacles);
        for (usize i = 0; i < world::kObstacleTypeCount; ++i) {
            const auto type = static_cast<world::ObstacleType>(i);
            if ((game.met & world::type_bit(type)) != 0) {
                met.add(world::name(type));
            }
        }
    }
    return outcome;
}

Standing standing(const save::Profile& profile) noexcept {
    const u64 earned = profile.total(keys::kCoinsEarned);
    const u64 spent  = profile.total(keys::kCoinsSpent);
    return {
        .best_score    = static_cast<u64>(std::max<i64>(0, profile.best_of(keys::kBestScore))),
        .best_distance = static_cast<u64>(std::max<i64>(0, profile.best_of(keys::kBestDistance))),
        .coins         = earned > spent ? earned - spent : 0,
        .games         = profile.total(keys::kGames),
    };
}

void set_balance(save::Profile& profile, std::string_view device, u64 coins) {
    const u64 balance = standing(profile).coins;
    if (balance == coins) {
        return;
    }
    // Earned minus spent, never below 0: spent may exceed earned (merged
    // saves), so the counters are evened before.
    const u64         earned = profile.total(keys::kCoinsEarned);
    const u64         spent  = profile.total(keys::kCoinsSpent);
    const u64         floor  = spent > earned ? spent - earned : 0;
    const std::string key(coins > balance ? keys::kCoinsEarned : keys::kCoinsSpent);
    const u64         amount =
        coins > balance ? (coins - balance) + (balance == 0 ? floor : 0) : balance - coins;
    profile.counters[key].add(device, amount);
}

world::ObstacleTypes met_types(const save::Profile& profile) noexcept {
    world::ObstacleTypes types = 0;
    for (usize i = 0; i < world::kObstacleTypeCount; ++i) {
        const auto type = static_cast<world::ObstacleType>(i);
        if (profile.has(keys::kMetObstacles, world::name(type))) {
            types |= world::type_bit(type);
        }
    }
    return types;
}

std::string_view name(QualityChoice quality) noexcept {
    switch (quality) {
    case QualityChoice::Auto: return "auto";
    case QualityChoice::High: return "high";
    case QualityChoice::Medium: return "medium";
    case QualityChoice::Low: return "low";
    }
    return "auto";
}

std::optional<QualityChoice> parse_quality_choice(std::string_view text) noexcept {
    for (const QualityChoice quality : kQualityChoices) {
        if (text == name(quality)) {
            return quality;
        }
    }
    return std::nullopt;
}

namespace {

// The level `key` holds, if it is one.
[[nodiscard]] std::optional<u8> level_of(const save::Settings& settings,
                                         std::string_view      key) noexcept {
    const std::optional<i64> level = settings.number(key);
    if (!level || *level < 0 || *level > i64{kTopVolume}) {
        return std::nullopt;
    }
    return static_cast<u8>(*level);
}

// A volume: its level, else the old switch's, else the top.
[[nodiscard]] u8 volume_of(const save::Settings& settings, std::string_view key,
                           std::string_view switch_key) noexcept {
    if (const std::optional<u8> level = level_of(settings, key)) {
        return *level;
    }
    return settings.flag(switch_key, true) ? kTopVolume : u8{0};
}

// What the document holds of the new keys alone (an absent one: the default).
[[nodiscard]] PlayerSettings written(const save::Settings& settings) noexcept {
    const PlayerSettings fallback;
    return {
        .music   = level_of(settings, keys::kMusicLevel).value_or(fallback.music),
        .effects = level_of(settings, keys::kEffectsLevel).value_or(fallback.effects),
        .quality = parse_quality_choice(settings.word(keys::kQuality)).value_or(fallback.quality),
    };
}

[[nodiscard]] bool has_switches(const save::Settings& settings) noexcept {
    return settings.has(keys::kMusic) || settings.has(keys::kEffects);
}

} // namespace

PlayerSettings player_settings(const save::Settings& settings) noexcept {
    return {
        .music   = volume_of(settings, keys::kMusicLevel, keys::kMusic),
        .effects = volume_of(settings, keys::kEffectsLevel, keys::kEffects),
        .quality =
            parse_quality_choice(settings.word(keys::kQuality)).value_or(PlayerSettings{}.quality),
    };
}

bool settings_differ(const save::Settings& settings, const PlayerSettings& wanted) noexcept {
    return has_switches(settings) || written(settings) != wanted;
}

bool set_player_settings(save::Settings& settings, const PlayerSettings& wanted) {
    const PlayerSettings now = written(settings);
    // An old switch goes: the levels are written in its place, even at the
    // default (the switch's « off » must not come back).
    const bool migrating = has_switches(settings);
    bool       changed   = false;
    if (migrating || wanted.music != now.music) {
        settings.set(keys::kMusicLevel, i64{wanted.music});
        changed = true;
    }
    if (migrating || wanted.effects != now.effects) {
        settings.set(keys::kEffectsLevel, i64{wanted.effects});
        changed = true;
    }
    if (wanted.quality != now.quality) {
        settings.set(keys::kQuality, std::string(name(wanted.quality)));
        changed = true;
    }
    changed = settings.erase(keys::kMusic) || changed;
    changed = settings.erase(keys::kEffects) || changed;
    return changed;
}

} // namespace g2t::progress

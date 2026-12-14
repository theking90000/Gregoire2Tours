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

SoundSettings sound(const save::Settings& settings) noexcept {
    return {
        .music   = settings.flag(keys::kMusic, true),
        .effects = settings.flag(keys::kEffects, true),
    };
}

bool set_sound(save::Settings& settings, const SoundSettings& sound) {
    const SoundSettings now     = progress::sound(settings);
    bool                changed = false;
    if (sound.music != now.music) {
        settings.set(keys::kMusic, sound.music);
        changed = true;
    }
    if (sound.effects != now.effects) {
        settings.set(keys::kEffects, sound.effects);
        changed = true;
    }
    return changed;
}

} // namespace g2t::progress

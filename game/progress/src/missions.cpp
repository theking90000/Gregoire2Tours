#include <g2t/core/random.hpp>
#include <g2t/progress/missions.hpp>

#include "catalog_reader.hpp"
#include <yyjson.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <format>
#include <utility>

namespace g2t::progress {

using detail::is_id;
using detail::ReadDoc;
using detail::text_of;
using detail::unknown_key;

namespace {

// Purposes mixed with a seed (core/random.hpp): which series is drawn, the
// day's world, the day's goal.
constexpr u64 kDrawnSalt     = 0x6D69'7373'696F'6E73ull; // "missions"
constexpr u64 kChallengeSalt = 0x6368'616C'6C65'6E67ull; // "challeng"
constexpr u64 kGoalSalt      = 1;

constexpr std::array<std::string_view, kMeasureCount> kMeasureNames = {
    "coins", "distance", "power-ups", "jumps", "ducks", "escapes", "games",
};

[[nodiscard]] u64 rounded(f64 value) noexcept {
    return static_cast<u64>(std::max(0.0, std::round(value)));
}

// `value` kept to two significant digits (165 → 170, 22 500 → 23 000), at
// least 1: a raised goal reads as a round number.
[[nodiscard]] u64 two_digits(f64 value) noexcept {
    if (value < 1.0) {
        return 1;
    }
    f64 unit = 1.0;
    while (value >= 100.0 * unit) {
        unit *= 10.0;
    }
    return std::max<u64>(1, rounded(std::round(value / unit) * unit));
}

// "1 000 000": groups of three digits, a space between.
[[nodiscard]] std::string grouped(u64 value) {
    const std::string digits = std::format("{}", value);
    const usize       count  = digits.size();
    std::string       text;
    for (usize i = 0; i < count; ++i) {
        if (i > 0 && (count - i) % 3 == 0) {
            text += ' ';
        }
        text += digits.at(i);
    }
    return text;
}

// "800 m", "1,5 km", "20 km", "1,25 km".
[[nodiscard]] std::string distance_text(u64 metres) {
    if (metres < 1000) {
        return std::format("{} m", metres);
    }
    std::string text = grouped(metres / 1000);
    if (const u64 rest = metres % 1000; rest != 0) {
        std::string decimals = std::format("{:03}", rest);
        while (decimals.ends_with('0')) {
            decimals.pop_back();
        }
        text += ',' + decimals;
    }
    return text + " km";
}

// The decimal text of `number`, without allocating ("12").
struct NumberText {
    std::array<char, 12> chars{};
    usize                size = 0;

    explicit NumberText(u32 number) noexcept {
        const auto written =
            std::format_to_n(chars.data(), static_cast<std::ptrdiff_t>(chars.size()), "{}", number);
        size = std::min(chars.size(), static_cast<usize>(written.size));
    }
    [[nodiscard]] std::string_view view() const noexcept { return {chars.data(), size}; }
};

// A mission's power-up and « sans heurt », and what goes with what.
[[nodiscard]] std::optional<std::string> read_conditions(const yyjson_val* value,
                                                         Mission&          mission) {
    if (const yyjson_val* power_up = yyjson_obj_get(value, "power_up")) {
        mission.power_up =
            yyjson_is_str(power_up) ? world::parse_power_up(text_of(power_up)) : std::nullopt;
        if (!mission.power_up) {
            return "power_up: expected a power-up's name (magnet, shield…)";
        }
        if (mission.measure != Measure::PowerUps) {
            return "power_up: only for a count of power-ups";
        }
    }
    if (const yyjson_val* clean = yyjson_obj_get(value, "clean")) {
        if (!yyjson_is_bool(clean)) {
            return "clean: expected true or false";
        }
        mission.clean = yyjson_get_bool(clean);
        if (mission.clean && mission.scope != Scope::Game) {
            return "clean: only in one game";
        }
    }
    if (mission.measure == Measure::Games && mission.scope != Scope::Total) {
        return "count: games only in total";
    }
    return std::nullopt;
}

// One mission of the file, or why not.
[[nodiscard]] std::expected<Mission, std::string> read_mission(const yyjson_val* value) {
    using Fail = std::unexpected<std::string>;
    if (!yyjson_is_obj(value)) {
        return Fail("expected an object");
    }
    constexpr std::array<std::string_view, 7> kFields = {
        "id", "text", "count", "in", "goal", "power_up", "clean",
    };
    if (const auto key = unknown_key(value, kFields)) {
        return Fail(std::format("unknown field \"{}\"", *key));
    }
    Mission           mission;
    const yyjson_val* id = yyjson_obj_get(value, "id");
    if (!yyjson_is_str(id) || !is_id(text_of(id))) {
        return Fail("id: expected an id (lowercase letters, digits, . - _)");
    }
    mission.id              = std::string(text_of(id));
    const yyjson_val* words = yyjson_obj_get(value, "text");
    if (!yyjson_is_str(words) || !text_of(words).contains("{n}")) {
        return Fail("text: expected a text with {n} for the goal");
    }
    mission.text                = std::string(text_of(words));
    const yyjson_val*      what = yyjson_obj_get(value, "count");
    std::optional<Measure> measure =
        yyjson_is_str(what) ? parse_measure(text_of(what)) : std::nullopt;
    if (!measure) {
        return Fail("count: expected coins, distance, power-ups, jumps, ducks, escapes or games");
    }
    mission.measure              = *measure;
    const yyjson_val*      in    = yyjson_obj_get(value, "in");
    const std::string_view scope = yyjson_is_str(in) ? text_of(in) : std::string_view{};
    if (scope != "game" && scope != "total") {
        return Fail("in: expected game or total");
    }
    mission.scope          = scope == "game" ? Scope::Game : Scope::Total;
    const yyjson_val* goal = yyjson_obj_get(value, "goal");
    if (!yyjson_is_uint(goal) || yyjson_get_uint(goal) == 0) {
        return Fail("goal: expected a whole number above 0");
    }
    mission.goal = yyjson_get_uint(goal);
    if (auto problem = read_conditions(value, mission)) {
        return Fail(std::move(*problem));
    }
    return mission;
}

// A whole number field of `object`, at least `least`.
[[nodiscard]] std::optional<std::string> read_whole(const yyjson_val* object, const char* key,
                                                    u64 least, u64& out) {
    const yyjson_val* value = yyjson_obj_get(object, key);
    if (!yyjson_is_uint(value) || yyjson_get_uint(value) < least) {
        return std::format("{}: expected a whole number of at least {}", key, least);
    }
    out = yyjson_get_uint(value);
    return std::nullopt;
}

[[nodiscard]] std::optional<std::string> read_number(const yyjson_val* object, const char* key,
                                                     f64 least, f64& out) {
    const yyjson_val* value = yyjson_obj_get(object, key);
    if (!yyjson_is_num(value) || yyjson_get_num(value) < least) {
        return std::format("{}: expected a number of at least {}", key, least);
    }
    out = yyjson_get_num(value);
    return std::nullopt;
}

// A list of missions, each through `take`; `where` names one in an error.
template <typename Take, typename Where>
[[nodiscard]] std::optional<std::string> read_missions(const yyjson_val* list, Where where,
                                                       Take take) {
    usize             index = 0;
    const yyjson_val* item  = nullptr;
    yyjson_arr_iter   iterator;
    yyjson_arr_iter_init(list, &iterator);
    while ((item = yyjson_arr_iter_next(&iterator)) != nullptr) {
        const yyjson_val* id = yyjson_is_obj(item) ? yyjson_obj_get(item, "id") : nullptr;
        const std::string place =
            yyjson_is_str(id) ? std::format("{} \"{}\"", where(index), text_of(id)) : where(index);
        auto mission = read_mission(item);
        if (!mission) {
            return std::format("{}: {}", place, mission.error());
        }
        if (auto problem = take(std::move(*mission))) {
            return std::format("{}: {}", place, *problem);
        }
        ++index;
    }
    return std::nullopt;
}

// The written series, in order; ids listed once.
[[nodiscard]] std::optional<std::string>
read_series(const yyjson_val* series, std::string_view source, std::vector<Series>& out) {
    if (!yyjson_is_arr(series) || yyjson_arr_size(series) == 0) {
        return std::format("{}: series: expected a list of series", source);
    }
    std::vector<std::string> ids;
    for (usize s = 0; s < yyjson_arr_size(series); ++s) {
        const yyjson_val* list = yyjson_arr_get(series, s);
        if (!yyjson_is_arr(list) || yyjson_arr_size(list) != kSeriesSize) {
            return std::format("{}: series[{}]: expected {} missions", source, s, kSeriesSize);
        }
        Series written;
        usize  slot    = 0;
        auto   problem = read_missions(
            list, [&](usize index) { return std::format("{}: series[{}][{}]", source, s, index); },
            [&](Mission mission) -> std::optional<std::string> {
                if (std::ranges::contains(ids, mission.id)) {
                    return "id: listed twice";
                }
                ids.push_back(mission.id);
                written.at(slot++) = std::move(mission);
                return std::nullopt;
            });
        if (problem) {
            return problem;
        }
        out.push_back(std::move(written));
    }
    return std::nullopt;
}

// The series drawn past the written ones: from which, how much harder.
[[nodiscard]] std::optional<std::string> read_drawn(const yyjson_val*       drawn,
                                                    std::string_view        source,
                                                    std::span<const Series> written,
                                                    MissionSettings&        settings) {
    if (!yyjson_is_obj(drawn)) {
        return std::format("{}: drawn: expected {{ from_series, step, most }}", source);
    }
    constexpr std::array<std::string_view, 3> kFields = {"from_series", "step", "most"};
    if (const auto key = unknown_key(drawn, kFields)) {
        return std::format("{}: drawn: unknown field \"{}\"", source, *key);
    }
    u64 from = 0;
    if (auto problem = read_whole(drawn, "from_series", 1, from)) {
        return std::format("{}: drawn: {}", source, *problem);
    }
    if (from > written.size()) {
        return std::format("{}: drawn: from_series: expected a written series (1 to {})", source,
                           written.size());
    }
    settings.drawn_from = static_cast<u32>(from);
    if (auto problem = read_number(drawn, "step", 0.0, settings.drawn_step)) {
        return std::format("{}: drawn: {}", source, *problem);
    }
    if (auto problem = read_number(drawn, "most", 1.0, settings.drawn_most)) {
        return std::format("{}: drawn: {}", source, *problem);
    }
    std::array<bool, kMeasureCount> measures{};
    for (const Series& series : written.subspan(settings.drawn_from - 1)) {
        for (const Mission& mission : series) {
            measures.at(static_cast<usize>(mission.measure)) = true;
        }
    }
    if (std::cmp_less(std::ranges::count(measures, true), kSeriesSize)) {
        return std::format("{}: drawn: from_series: expected missions of at least {} measures "
                           "to draw from",
                           source, kSeriesSize);
    }
    return std::nullopt;
}

// The daily challenge: its coins, its goals (in one game).
[[nodiscard]] std::optional<std::string> read_challenge(const yyjson_val*     challenge,
                                                        std::string_view      source,
                                                        std::vector<Mission>& goals,
                                                        MissionSettings&      settings) {
    if (!yyjson_is_obj(challenge)) {
        return std::format("{}: challenge: expected {{ reward, goals }}", source);
    }
    constexpr std::array<std::string_view, 2> kFields = {"reward", "goals"};
    if (const auto key = unknown_key(challenge, kFields)) {
        return std::format("{}: challenge: unknown field \"{}\"", source, *key);
    }
    if (auto problem = read_whole(challenge, "reward", 0, settings.challenge_reward)) {
        return std::format("{}: challenge: {}", source, *problem);
    }
    const yyjson_val* list = yyjson_obj_get(challenge, "goals");
    if (!yyjson_is_arr(list) || yyjson_arr_size(list) == 0) {
        return std::format("{}: challenge: goals: expected a list of missions", source);
    }
    return read_missions(
        list, [&](usize index) { return std::format("{}: challenge: goals[{}]", source, index); },
        [&](Mission mission) -> std::optional<std::string> {
            if (mission.scope != Scope::Game) {
                return "in: a challenge is played in one game";
            }
            goals.push_back(std::move(mission));
            return std::nullopt;
        });
}

} // namespace

std::string_view name(Measure measure) noexcept {
    return kMeasureNames.at(static_cast<usize>(measure));
}

std::optional<Measure> parse_measure(std::string_view text) noexcept {
    for (usize i = 0; i < kMeasureCount; ++i) {
        if (kMeasureNames.at(i) == text) {
            return static_cast<Measure>(i);
        }
    }
    return std::nullopt;
}

std::expected<MissionBook, std::string> MissionBook::parse(std::string_view json,
                                                           std::string_view source) {
    using Fail = std::unexpected<std::string>;
    yyjson_read_err error{};
    // Not read in place: yyjson only takes a mutable pointer.
    const ReadDoc doc{yyjson_read_opts(const_cast<char*>(json.data()), // NOLINT
                                       json.size(), YYJSON_READ_NOFLAG, nullptr, &error)};
    if (!doc) {
        return Fail(std::format("{}: invalid JSON ({})", source, error.msg));
    }
    const yyjson_val* root = yyjson_doc_get_root(doc.get());
    if (!yyjson_is_obj(root)) {
        return Fail(std::format("{}: expected an object", source));
    }
    constexpr std::array<std::string_view, 6> kFields = {
        "version", "multiplier_cap", "coins_past_cap", "drawn", "series", "challenge",
    };
    if (const auto key = unknown_key(root, kFields)) {
        return Fail(std::format("{}: unknown field \"{}\"", source, *key));
    }
    const yyjson_val* version = yyjson_obj_get(root, "version");
    if (!yyjson_is_uint(version) || yyjson_get_uint(version) != kMissionsVersion) {
        return Fail(std::format("{}: version: expected {}", source, kMissionsVersion));
    }
    MissionBook book;
    u64         cap = 0;
    if (auto problem = read_whole(root, "multiplier_cap", 1, cap)) {
        return Fail(std::format("{}: {}", source, *problem));
    }
    book.settings_.multiplier_cap = static_cast<u32>(std::min<u64>(cap, 1'000));
    if (auto problem = read_whole(root, "coins_past_cap", 0, book.settings_.coins_past_cap)) {
        return Fail(std::format("{}: {}", source, *problem));
    }
    if (auto problem = read_series(yyjson_obj_get(root, "series"), source, book.written_)) {
        return Fail(std::move(*problem));
    }
    if (auto problem =
            read_drawn(yyjson_obj_get(root, "drawn"), source, book.written_, book.settings_)) {
        return Fail(std::move(*problem));
    }
    if (auto problem = read_challenge(yyjson_obj_get(root, "challenge"), source, book.challenges_,
                                      book.settings_)) {
        return Fail(std::move(*problem));
    }
    return book;
}

Series MissionBook::series(u32 number) const {
    const u32 index = std::max<u32>(number, 1) - 1;
    if (index < written_.size()) {
        return written_.at(index);
    }
    // Drawn: three missions of different measures from the hard series,
    // their goals raised a little more for each series.
    const auto past  = static_cast<f64>(index + 1 - written_.size());
    const f64  scale = std::min(settings_.drawn_most, 1.0 + settings_.drawn_step * past);
    std::vector<const Mission*> pool;
    for (usize s = settings_.drawn_from - 1; s < written_.size(); ++s) {
        for (const Mission& mission : written_.at(s)) {
            pool.push_back(&mission);
        }
    }
    Random                          random(mix64(kDrawnSalt, number));
    std::array<bool, kMeasureCount> taken{};
    Series                          drawn;
    usize                           slot = 0;
    // The file is checked to hold three measures: this ends.
    while (slot < kSeriesSize) {
        const Mission* mission       = pool.at(random.below(static_cast<u32>(pool.size())));
        bool&          measure_taken = taken.at(static_cast<usize>(mission->measure));
        if (measure_taken) {
            continue;
        }
        measure_taken    = true;
        Mission raised   = *mission;
        raised.goal      = two_digits(static_cast<f64>(mission->goal) * scale);
        drawn.at(slot++) = std::move(raised);
    }
    return drawn;
}

std::string describe(const Mission& mission) {
    // A goal of 1 is written « un » (« Prenez un aimant »); {e} makes it « une ».
    const bool  one  = mission.goal == 1 && mission.measure != Measure::Distance;
    std::string goal = one ? std::string("un") : grouped(mission.goal);
    if (mission.measure == Measure::Distance) {
        goal = distance_text(mission.goal);
    }
    std::string text;
    for (usize i = 0; i < mission.text.size(); ++i) {
        const std::string_view rest = std::string_view(mission.text).substr(i);
        if (rest.starts_with("{n}")) {
            text += goal;
            i += 2;
        } else if (rest.starts_with("{s}")) {
            text += mission.goal > 1 ? "s" : "";
            i += 2;
        } else if (rest.starts_with("{e}")) {
            text += one ? "e" : "";
            i += 2;
        } else {
            text += mission.text[i];
        }
    }
    return text;
}

u32 series_done(const save::Profile& profile) noexcept {
    u32 done = 0;
    while (profile.has(keys::kSeriesDone, NumberText(done + 1).view())) {
        ++done;
    }
    return done;
}

u32 multiplier(const save::Profile& profile, const MissionSettings& settings) noexcept {
    const u32 cap = std::max<u32>(settings.multiplier_cap, 1);
    return 1 + std::min(series_done(profile), cap - 1);
}

Missions current_missions(const save::Profile& profile, const MissionBook& book) {
    Missions missions;
    missions.series     = series_done(profile) + 1;
    missions.multiplier = multiplier(profile, book.settings());
    Series series       = book.series(missions.series);
    for (usize slot = 0; slot < kSeriesSize; ++slot) {
        Task& task   = missions.tasks.at(slot);
        task.mission = std::move(series.at(slot));
        task.done_id = std::format("{}.{}", missions.series, task.mission.id);
        if (task.mission.scope == Scope::Total) {
            task.counter = std::format("{}{}", keys::kMissionCounter, task.done_id);
            task.counted = profile.total(task.counter);
        }
        task.text = describe(task.mission);
        task.done = profile.has(keys::kMissionsDone, task.done_id);
    }
    return missions;
}

u64 Tally::of(Measure measure, std::optional<world::PowerUp> power_up) const noexcept {
    switch (measure) {
    case Measure::Coins: return coins;
    case Measure::Distance: return distance;
    case Measure::PowerUps: return power_up ? each.at(static_cast<usize>(*power_up)) : power_ups;
    case Measure::Jumps: return jumps;
    case Measure::Ducks: return ducks;
    case Measure::Escapes: return escapes;
    case Measure::Games: return games;
    }
    return 0;
}

void MissionRun::begin(Missions missions) {
    missions_ = std::move(missions);
    done_now_ = 0;
}

MissionSlots MissionRun::step(const rules::GameState& state, const rules::Events& events) noexcept {
    if (!started_ || state.game != tally_.game) {
        tally_      = GameTally{};
        tally_.game = state.game;
        done_now_   = 0;
        started_    = true;
    }
    const bool under_way = state.ending == rules::Ending::None;
    Tally&     all       = tally_.all;
    for (const rules::Event& event : events.view()) {
        switch (event.kind) {
        case rules::EventKind::Jump: ++all.jumps; break;
        case rules::EventKind::Duck: ++all.ducks; break;
        case rules::EventKind::PowerUp:
            ++all.power_ups;
            ++all.each.at(static_cast<usize>(event.power_up));
            break;
        case rules::EventKind::JetsLeave:
            // Shaken off: not when they leave because the game ends.
            all.escapes += under_way ? 1 : 0;
            break;
        default: break;
        }
    }
    all.coins    = state.coins;
    all.distance = rounded(state.score.distance);
    if (state.bumps == 0 && under_way) {
        tally_.clean = all;
    }
    if (!under_way) {
        return 0;
    }
    MissionSlots newly = 0;
    for (usize slot = 0; slot < kSeriesSize; ++slot) {
        const auto bit = static_cast<MissionSlots>(1u << slot);
        if ((done_now_ & bit) == 0 && !missions_.tasks.at(slot).done &&
            progress(slot) >= missions_.tasks.at(slot).mission.goal) {
            newly |= bit;
        }
    }
    done_now_ |= newly;
    return newly;
}

u64 MissionRun::progress(usize slot) const noexcept {
    const Task& task  = missions_.tasks.at(slot);
    const u64   count = tally_.of(task.mission);
    const u64   sum   = task.mission.scope == Scope::Total ? task.counted + count : count;
    return task.done ? task.mission.goal : std::min(sum, task.mission.goal);
}

bool MissionRun::done(usize slot) const noexcept {
    return missions_.tasks.at(slot).done || (done_now_ & (1u << slot)) != 0;
}

GameTally finished_tally(const GameTally& counted, const FinishedGame& game) noexcept {
    GameTally tally    = counted;
    tally.all.coins    = game.coins;
    tally.all.distance = game.distance;
    tally.all.games    = 1;
    tally.clean.games  = 1;
    return tally;
}

MissionOutcome record_missions(save::Profile& profile, std::string_view device,
                               const Missions& missions, const GameTally& tally,
                               const MissionSettings& settings) {
    MissionOutcome outcome{.series = missions.series};
    bool           all_done = true;
    for (usize slot = 0; slot < kSeriesSize; ++slot) {
        const Task& task = missions.tasks.at(slot);
        if (task.done) {
            continue;
        }
        const u64 count = tally.of(task.mission);
        u64       sum   = count;
        if (task.mission.scope == Scope::Total) {
            if (count > 0) {
                profile.counters[task.counter].add(device, count);
            }
            sum = profile.total(task.counter);
        }
        if (sum >= task.mission.goal) {
            profile.sets[std::string(keys::kMissionsDone)].add(task.done_id);
            outcome.done |= static_cast<MissionSlots>(1u << slot);
        } else {
            all_done = false;
        }
    }
    if (all_done && !profile.has(keys::kSeriesDone, NumberText(missions.series).view())) {
        outcome.series_done = true;
        profile.sets[std::string(keys::kSeriesDone)].add(NumberText(missions.series).view());
        // Past the cap, coins instead of a notch.
        if (missions.series >= std::max<u32>(settings.multiplier_cap, 1) &&
            settings.coins_past_cap > 0) {
            outcome.coins = settings.coins_past_cap;
            profile.counters[std::string(keys::kCoinsEarned)].add(device, outcome.coins);
        }
    }
    outcome.multiplier = multiplier(profile, settings);
    return outcome;
}

u64 day_seed(const Day& day) noexcept {
    return mix64(kChallengeSalt, day_number(day));
}

Challenge challenge_of(const MissionBook& book, const Day& day) {
    Challenge challenge;
    challenge.day    = day;
    challenge.seed   = day_seed(day);
    const auto goals = book.challenges();
    challenge.goal   = goals[mix64(challenge.seed, kGoalSalt) % goals.size()];
    challenge.text   = describe(challenge.goal);
    challenge.reward = book.settings().challenge_reward;
    return challenge;
}

bool challenge_won(const save::Profile& profile, const Day& day) noexcept {
    return profile.has(keys::kChallengeDays, format_day(day).view());
}

bool meets(const Challenge& challenge, const GameTally& tally) noexcept {
    return tally.of(challenge.goal) >= challenge.goal.goal;
}

bool record_challenge(save::Profile& profile, std::string_view device, const Challenge& challenge,
                      const GameTally& tally) {
    if (!meets(challenge, tally) || challenge_won(profile, challenge.day)) {
        return false;
    }
    profile.sets[std::string(keys::kChallengeDays)].add(format_day(challenge.day).view());
    if (challenge.reward > 0) {
        profile.counters[std::string(keys::kCoinsEarned)].add(device, challenge.reward);
    }
    return true;
}

} // namespace g2t::progress

#include <g2t/anim/ease.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/world/difficulty.hpp>
#include <g2t/world/world.hpp>

#include "json_reader.hpp"

#include <algorithm>
#include <format>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace g2t::world {

namespace {

constexpr u64 kVersion = 1;

// Generous bounds: a value out of them is a typo, not a tuning.
constexpr f64 kLongest = 3600.0; // seconds

using json::Document;
using json::Fail;
using json::failure;
using json::Reader;

// The obstacle types of a list of names (`where`'s `key`), if they are all known.
[[nodiscard]] std::optional<ObstacleTypes>
read_types(Reader& reader, const yyjson_val* object, std::string_view where, std::string_view key) {
    const auto names = reader.strings(object, where, key);
    if (!names) {
        return std::nullopt;
    }
    ObstacleTypes types = 0;
    for (const std::string& name : *names) {
        bool found = false;
        for (usize i = 0; i < kObstacleTypeCount; ++i) {
            const auto type = static_cast<ObstacleType>(i);
            if (world::name(type) == name) {
                found = true;
                if ((types & type_bit(type)) != 0) {
                    reader.fail(where, "{}: \"{}\" twice", key, name);
                    return std::nullopt;
                }
                types |= type_bit(type);
            }
        }
        if (!found) {
            reader.fail(where,
                        "{}: unknown type \"{}\" (tower, mast, water-tank, helicopter, "
                        "loaded-helicopter, crane, skybridge, low-scaffold, "
                        "high-scaffold, roof, stairs)",
                        key, name);
            return std::nullopt;
        }
    }
    return types;
}

// `key`'s number if `object` has it, else `otherwise`.
[[nodiscard]] std::optional<f32> number_or(Reader& reader, const yyjson_val* object,
                                           std::string_view where, std::string_view key, f64 min,
                                           f64 max, f32 otherwise) {
    if (yyjson_obj_getn(object, key.data(), key.size()) == nullptr) {
        return otherwise;
    }
    return reader.number(object, where, key, min, max);
}

// Reads one tier; `before`: the one before it, if any.
[[nodiscard]] std::optional<Tier> read_tier(Reader& reader, const yyjson_val* item,
                                            std::string_view where, const Tier* before) {
    if (!reader.only(item, where,
                     {
                         "at",
                         "difficulty",
                         "intense",
                         "calmEvery",
                         "tempo",
                         "breathScale",
                         "spacing",
                         "unlock",
                     })) {
        return std::nullopt;
    }
    std::optional<ObstacleTypes> unlocks = ObstacleTypes{0};
    if (yyjson_obj_get(item, "unlock") != nullptr) {
        unlocks = read_types(reader, item, where, "unlock");
    }
    const auto        at         = reader.number(item, where, "at", 0, kLongest);
    const yyjson_val* range      = reader.field(item, where, "difficulty");
    const auto        intense    = reader.number(item, where, "intense", 0, 1);
    const auto        calm_every = reader.number(item, where, "calmEvery", 5, 120);
    const auto        tempo      = number_or(reader, item, where, "tempo", 0.7, 1.5, 1.0f);
    const auto        breath     = number_or(reader, item, where, "breathScale", 0.0, 2.0, 1.0f);
    const auto        spacing    = number_or(reader, item, where, "spacing", 0.0, 1.5, 1.0f);
    if (!at || range == nullptr || !intense || !calm_every || !tempo || !breath || !spacing ||
        !unlocks) {
        return std::nullopt;
    }
    if (!yyjson_is_arr(range) || yyjson_arr_size(range) != 2 ||
        !yyjson_is_num(yyjson_arr_get(range, 0)) || !yyjson_is_num(yyjson_arr_get(range, 1))) {
        reader.fail(where, "difficulty: expected [easiest, hardest], two numbers from 1 to 5");
        return std::nullopt;
    }
    const f64 easiest = yyjson_get_num(yyjson_arr_get(range, 0));
    const f64 hardest = yyjson_get_num(yyjson_arr_get(range, 1));
    if (easiest < 1.0 || hardest > 5.0 || easiest > hardest) {
        reader.fail(where, "difficulty: [{}, {}]: expected 1 <= easiest <= hardest <= 5", easiest,
                    hardest);
        return std::nullopt;
    }
    // Seconds stay in double precision: a tier's moment is compared with
    // the world's planned times, which are.
    const f64 moment = yyjson_get_num(yyjson_obj_get(item, "at"));
    if (before == nullptr && moment != 0.0) {
        reader.fail(where, "at: the first tier is at 0 s (the start of a game)");
        return std::nullopt;
    }
    if (before != nullptr && moment < before->at) {
        reader.fail(where, "at: {} s comes before the tier above ({} s): tiers go in order", moment,
                    before->at);
        return std::nullopt;
    }
    return Tier{
        .at           = moment,
        .easiest      = static_cast<f32>(easiest),
        .hardest      = static_cast<f32>(hardest),
        .intense      = *intense,
        .calm_every   = *calm_every,
        .tempo        = *tempo,
        .breath_scale = *breath,
        .spacing      = *spacing,
        .unlocks      = *unlocks,
    };
}

[[nodiscard]] bool read_tiers(Reader& reader, const yyjson_val* root, std::vector<Tier>& tiers) {
    const yyjson_val* list = reader.field(root, "tiers", "tiers");
    if (list == nullptr) {
        return false;
    }
    if (!yyjson_is_arr(list) || yyjson_arr_size(list) == 0) {
        return reader.fail("tiers", "expected a non-empty array");
    }
    ObstacleTypes     unlocked = 0;
    usize             index    = 0;
    usize             count    = 0;
    const yyjson_val* item     = nullptr;
    yyjson_arr_foreach(list, index, count, item) {
        const std::string where = std::format("tiers[{}]", index);
        const auto tier = read_tier(reader, item, where, tiers.empty() ? nullptr : &tiers.back());
        if (!tier) {
            return false;
        }
        if (tiers.size() >= 2 && tier->at == tiers.back().at &&
            tiers[tiers.size() - 2].at == tier->at) {
            return reader.fail(where, "at: three tiers at {} s (two make a step)", tier->at);
        }
        if ((unlocked & tier->unlocks) != 0) {
            return reader.fail(where, "unlock: a type already unlocked by a tier above");
        }
        unlocked |= tier->unlocks;
        tiers.push_back(*tier);
    }
    return true;
}

[[nodiscard]] bool read_presentations(Reader& reader, const yyjson_val* root,
                                      Presentations& presentations) {
    const yyjson_val* object = reader.field(root, "presentations", "presentations");
    if (object == nullptr ||
        !reader.only(object, "presentations", {"enabled", "known", "mostDifficult"})) {
        return false;
    }
    const yyjson_val* enabled = reader.field(object, "presentations", "enabled");
    const auto        known   = read_types(reader, object, "presentations", "known");
    const auto        most    = reader.number(object, "presentations", "mostDifficult", 1, 5);
    if (enabled == nullptr || !known || !most) {
        return false;
    }
    if (!yyjson_is_bool(enabled)) {
        return reader.fail("presentations", "enabled: expected true or false");
    }
    presentations = {
        .enabled        = yyjson_get_bool(enabled),
        .known          = *known,
        .most_difficult = static_cast<u8>(*most),
    };
    return true;
}

[[nodiscard]] bool read_speed(Reader& reader, const yyjson_val* root, sim::FlightSettings& flight) {
    const yyjson_val* speed = reader.field(root, "speed", "speed");
    if (speed == nullptr || !reader.only(speed, "speed", {"start", "top", "rampTime", "ease"})) {
        return false;
    }
    const auto start = reader.number(speed, "speed", "start", 50, 1000);
    const auto top   = reader.number(speed, "speed", "top", 50, 1000);
    const auto ramp  = reader.number(speed, "speed", "rampTime", 0, kLongest);
    const auto ease  = reader.string(speed, "speed", "ease");
    if (!start || !top || !ramp || !ease) {
        return false;
    }
    const std::optional<anim::Ease> curve = anim::parse_ease(*ease);
    if (!curve) {
        return reader.fail("speed",
                           "ease: unknown curve \"{}\" (\"linear\", \"sine-out\", "
                           "\"quad-out\"...: g2t/anim/ease.hpp)",
                           *ease);
    }
    if (*top < *start) {
        return reader.fail("speed", "top: {} m/s is under the start speed ({} m/s)", *top, *start);
    }
    flight.start_speed     = *start;
    flight.top_speed       = *top;
    flight.speed_ramp_time = *ramp;
    flight.speed_ease      = *curve;
    return true;
}

[[nodiscard]] bool read_breathing(Reader& reader, const yyjson_val* root, WorldSettings& world) {
    const yyjson_val* breath = reader.field(root, "breath", "breath");
    if (breath == nullptr ||
        !reader.only(breath, "breath", {"calm", "steady", "intense", "afterIntense", "jitter"})) {
        return false;
    }
    const auto calm    = reader.number(breath, "breath", "calm", 0, 30);
    const auto steady  = reader.number(breath, "breath", "steady", 0, 30);
    const auto intense = reader.number(breath, "breath", "intense", 0, 30);
    const auto after   = reader.number(breath, "breath", "afterIntense", 0, 30);
    const auto jitter  = reader.number(breath, "breath", "jitter", 0, 10);
    const auto lead_in = reader.number(root, "leadIn", "leadIn", 0, 30);
    const auto between = reader.number(root, "junction", "junction", 0.1, 5);
    const auto recent  = reader.number(root, "recent", "recent", 0, 8);
    if (!calm || !steady || !intense || !after || !jitter || !lead_in || !between || !recent) {
        return false;
    }
    world.breath               = {*calm, *steady, *intense};
    world.breath_after_intense = *after;
    world.breath_jitter        = *jitter;
    world.lead_in              = *lead_in;
    world.junction_start       = *between;
    world.recent               = static_cast<u32>(*recent);
    return true;
}

// The power-ups' frequency (C25, decision 3), if the file has it:
// `"powerUps": {"first": 20, "gap": [22, 34], "kinds": ["magnet", ...]}`.
[[nodiscard]] bool read_power_ups(Reader& reader, const yyjson_val* root,
                                  PowerUpSettings& power_ups) {
    const yyjson_val* object = yyjson_obj_get(root, "powerUps");
    if (object == nullptr) {
        return true;
    }
    if (!reader.only(object, "powerUps", {"first", "gap", "kinds"})) {
        return false;
    }
    const auto        first = reader.number(object, "powerUps", "first", 0, kLongest);
    const yyjson_val* gap   = reader.field(object, "powerUps", "gap");
    const auto        names = reader.strings(object, "powerUps", "kinds");
    if (!first || gap == nullptr || !names) {
        return false;
    }
    if (!yyjson_is_arr(gap) || yyjson_arr_size(gap) != 2 ||
        !yyjson_is_num(yyjson_arr_get(gap, 0)) || !yyjson_is_num(yyjson_arr_get(gap, 1))) {
        return reader.fail("powerUps", "gap: expected [least, most], two numbers of seconds");
    }
    const f64 least = yyjson_get_num(yyjson_arr_get(gap, 0));
    const f64 most  = yyjson_get_num(yyjson_arr_get(gap, 1));
    if (least < 1.0 || least > most || most > kLongest) {
        return reader.fail("powerUps", "gap: [{}, {}]: expected 1 <= least <= most <= {}", least,
                           most, kLongest);
    }
    PowerUps kinds = 0;
    for (const std::string& name : *names) {
        const std::optional<PowerUp> kind = parse_power_up(name);
        if (!kind) {
            return reader.fail("powerUps",
                               "kinds: unknown power-up \"{}\" (afterburner, magnet, double, "
                               "super-jump, shield)",
                               name);
        }
        kinds |= power_up_bit(*kind);
    }
    power_ups = {.first = *first, .gap_min = least, .gap_max = most, .kinds = kinds};
    return true;
}

} // namespace

Progress progress_at(std::span<const Tier> tiers, Seconds time) noexcept {
    if (tiers.empty()) {
        return {};
    }
    usize reached = 0;
    while (reached + 1 < tiers.size() && tiers[reached + 1].at <= time) {
        ++reached;
    }
    const Tier& from = tiers[reached];
    const Tier& to   = reached + 1 < tiers.size() ? tiers[reached + 1] : from;
    // `to` is later than `time` (or the last tier): never a division by 0.
    const f32 along =
        to.at > from.at ? saturate(static_cast<f32>((time - from.at) / (to.at - from.at))) : 0.0f;
    ObstacleTypes unlocked = kAllObstacleTypes;
    for (usize i = reached + 1; i < tiers.size(); ++i) {
        unlocked &= static_cast<ObstacleTypes>(~tiers[i].unlocks);
    }
    return {
        .tier         = reached,
        .easiest      = lerp(from.easiest, to.easiest, along),
        .hardest      = lerp(from.hardest, to.hardest, along),
        .intense      = lerp(from.intense, to.intense, along),
        .calm_every   = lerp(from.calm_every, to.calm_every, along),
        .tempo        = lerp(from.tempo, to.tempo, along),
        .breath_scale = lerp(from.breath_scale, to.breath_scale, along),
        .spacing      = lerp(from.spacing, to.spacing, along),
        .unlocked     = unlocked,
    };
}

std::expected<void, Error> read_difficulty(std::string_view json, std::string_view source,
                                           sim::FlightSettings& flight, WorldSettings& world) {
    Reader         reader(source);
    const Document document(yyjson_read(json.data(), json.size(), YYJSON_READ_NOFLAG));
    if (!document) {
        return failure(std::format("{}: not valid JSON", source));
    }
    const yyjson_val* root = yyjson_doc_get_root(document.get());
    if (!reader.only(root, "the file",
                     {
                         "version",
                         "speed",
                         "leadIn",
                         "junction",
                         "breath",
                         "recent",
                         "presentations",
                         "tiers",
                         "powerUps",
                     })) {
        return Fail(reader.error());
    }
    const std::optional<f32> version = reader.number(root, "version", "version", 0, 1e9);
    if (!version) {
        return Fail(reader.error());
    }
    if (static_cast<u64>(*version) != kVersion) {
        return failure(
            std::format("{}: version {} (this game reads version {})", source, *version, kVersion));
    }
    // Read into copies: nothing changes on an error.
    sim::FlightSettings read_flight = flight;
    WorldSettings       read_world  = world;
    read_world.tiers.clear();
    if (!read_speed(reader, root, read_flight) || !read_breathing(reader, root, read_world) ||
        !read_presentations(reader, root, read_world.presentations) ||
        !read_tiers(reader, root, read_world.tiers) ||
        !read_power_ups(reader, root, read_world.power_ups)) {
        return Fail(reader.error());
    }
    flight = read_flight;
    world  = std::move(read_world);
    return {};
}

} // namespace g2t::world

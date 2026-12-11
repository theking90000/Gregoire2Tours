#include <g2t/world/segment.hpp>

#include <yyjson.h>

#include <algorithm>
#include <cmath>
#include <format>
#include <initializer_list>
#include <limits>
#include <memory>
#include <optional>
#include <utility>

namespace g2t::world {

namespace {

constexpr u64 kVersion = 1;

// Gaps tighter than the reflex class are never fair (A5, rule 2).
constexpr f32 kMinGap = 0.35f;

struct DocumentFree {
    void operator()(yyjson_doc* document) const noexcept { yyjson_doc_free(document); }
};
using Document = std::unique_ptr<yyjson_doc, DocumentFree>;

using Fail = std::unexpected<Error>;

[[nodiscard]] Fail failure(std::string message) {
    return Fail(Error{std::move(message)});
}

[[nodiscard]] std::string_view text_of(const yyjson_val* value) noexcept {
    return {yyjson_get_str(value), yyjson_get_len(value)};
}

// Reads the file's values; the first problem met is kept, with where it
// was: `segments.json: segments[3] "slalom": difficulty: ...`.
class Reader {
public:
    explicit Reader(std::string_view source) : source_(source) {}

    template <typename... Args>
    bool fail(std::string_view where, std::format_string<Args...> format, Args&&... args) {
        if (!error_) {
            error_ = std::format("{}: {}: {}", source_, where,
                                 std::format(format, std::forward<Args>(args)...));
        }
        return false;
    }

    [[nodiscard]] const yyjson_val* field(const yyjson_val* object, std::string_view where,
                                          std::string_view key) {
        const yyjson_val* value = yyjson_obj_getn(object, key.data(), key.size());
        if (value == nullptr) {
            fail(where, "{} is missing", key);
        }
        return value;
    }

    [[nodiscard]] std::optional<f32> number(const yyjson_val* object, std::string_view where,
                                            std::string_view key, f64 min, f64 max) {
        const yyjson_val* value = field(object, where, key);
        if (value == nullptr) {
            return std::nullopt;
        }
        if (!yyjson_is_num(value)) {
            fail(where, "{}: expected a number", key);
            return std::nullopt;
        }
        const f64 number = yyjson_get_num(value);
        if (std::isnan(number) || number < min || number > max) {
            fail(where, "{}: {} is out of range [{}, {}]", key, number, min, max);
            return std::nullopt;
        }
        return static_cast<f32>(number);
    }

    [[nodiscard]] std::optional<std::string> string(const yyjson_val* object,
                                                    std::string_view where, std::string_view key) {
        const yyjson_val* value = field(object, where, key);
        if (value == nullptr) {
            return std::nullopt;
        }
        if (!yyjson_is_str(value) || yyjson_get_len(value) == 0) {
            fail(where, "{}: expected a non-empty string", key);
            return std::nullopt;
        }
        return std::string(text_of(value));
    }

    [[nodiscard]] std::optional<std::vector<std::string>>
    strings(const yyjson_val* object, std::string_view where, std::string_view key) {
        const yyjson_val* value = field(object, where, key);
        if (value == nullptr) {
            return std::nullopt;
        }
        if (!yyjson_is_arr(value)) {
            fail(where, "{}: expected an array of strings", key);
            return std::nullopt;
        }
        std::vector<std::string> result;
        usize                    index = 0;
        usize                    count = 0;
        const yyjson_val*        item  = nullptr;
        yyjson_arr_foreach(value, index, count, item) {
            if (!yyjson_is_str(item)) {
                fail(where, "{}: expected an array of strings", key);
                return std::nullopt;
            }
            result.emplace_back(text_of(item));
        }
        return result;
    }

    // One of `names`, as its index.
    template <usize N>
    [[nodiscard]] std::optional<usize> choice(const yyjson_val* object, std::string_view where,
                                              std::string_view                       key,
                                              const std::array<std::string_view, N>& names) {
        const std::optional<std::string> text = string(object, where, key);
        if (!text) {
            return std::nullopt;
        }
        for (usize i = 0; i < N; ++i) {
            if (names.at(i) == *text) {
                return i;
            }
        }
        fail(where, "{}: unknown value \"{}\"", key, *text);
        return std::nullopt;
    }

    [[nodiscard]] Error error() const { return {error_.value_or(std::string(source_))}; }

private:
    std::string_view           source_;
    std::optional<std::string> error_;
};

constexpr std::array<std::string_view, 3> kIntensityNames = {"calm", "steady", "intense"};
constexpr std::array<std::string_view, 4> kReactionNames  = {"wide", "normal", "tight", "reflex"};

[[nodiscard]] bool stands_on_floor_level(Surface surface) noexcept {
    return surface == Surface::Floor || surface == Surface::Tower;
}

// What comes from beside the grid over a row's lanes: a crane's jib, a
// skybridge, a scaffold (C08). Its lanes must make one piece: side by side from an
// outer lane, at most `most` of them, at one height.
struct FromSide {
    Thing            thing;
    i32              most; // lanes
    std::string_view what; // in messages
    char             letter;
};

constexpr FromSide kCraneJib{
    .thing  = Thing::CraneJib,
    .most   = 2,
    .what   = "a crane's jib",
    .letter = 'G',
};
constexpr FromSide kSkybridge{
    .thing  = Thing::Skybridge,
    .most   = 3,
    .what   = "a skybridge",
    .letter = 'P',
};
constexpr FromSide kLowScaffold{
    .thing  = Thing::LowScaffold,
    .most   = 3,
    .what   = "a low scaffold",
    .letter = 's',
};
constexpr FromSide kHighScaffold{
    .thing  = Thing::HighScaffold,
    .most   = 3,
    .what   = "a high scaffold",
    .letter = 'S',
};

[[nodiscard]] std::optional<std::string> check_from_side(const Cells&    cells,
                                                         const FromSide& piece) {
    u32 mask = 0;
    for (i32 lane = 0; lane < sim::kLaneCount; ++lane) {
        if (cells.at(static_cast<usize>(lane)).thing == piece.thing) {
            mask |= 1u << static_cast<u32>(lane);
        }
    }
    if (mask == 0) {
        return std::nullopt;
    }
    const bool from_side = mask == 0b001 || mask == 0b011 || mask == 0b100 || mask == 0b110 ||
                           (mask == 0b111 && piece.most == 3);
    if (!from_side) {
        return std::format("{} comes from beside the grid: {} in {} lanes side by side from "
                           "an outer one",
                           piece.what, piece.letter,
                           piece.most == 3 ? "one to three" : "one or two");
    }
    std::optional<Surface> surface;
    for (const Cell& cell : cells) {
        if (cell.thing != piece.thing) {
            continue;
        }
        if (surface && *surface != cell.surface) {
            return std::format("{} is at one height: its lanes must have the same surface",
                               piece.what);
        }
        surface = cell.surface;
    }
    return std::nullopt;
}

[[nodiscard]] bool is_step(Surface surface) noexcept {
    return surface == Surface::LowStep || surface == Surface::HighStep ||
           surface == Surface::TopStep;
}

// What follows a step on a stair (a roof after the last one).
[[nodiscard]] Surface step_after(Surface surface) noexcept {
    switch (surface) {
    case Surface::LowStep: return Surface::HighStep;
    case Surface::HighStep: return Surface::TopStep;
    case Surface::TopStep: return Surface::Roof;
    case Surface::Floor:
    case Surface::Roof:
    case Surface::Ramp:
    case Surface::Tower: break;
    }
    return Surface::Floor;
}

// The second character of a cell with nothing on it: `==` and `//` repeat
// their surface.
[[nodiscard]] char empty_mark(Surface surface) noexcept {
    switch (surface) {
    case Surface::Roof: return '=';
    case Surface::Ramp: return '/';
    case Surface::Floor:
    case Surface::LowStep:
    case Surface::HighStep:
    case Surface::TopStep:
    case Surface::Tower: return '.';
    }
    return '.';
}

} // namespace

f32 Segment::duration() const noexcept {
    f32 total = 0.0f;
    for (const Row& row : rows) {
        total += row.gap;
    }
    return total;
}

f32 Heights::height(Surface surface) const noexcept {
    switch (surface) {
    case Surface::Roof: return roof;
    case Surface::LowStep: return low_step;
    case Surface::HighStep: return high_step;
    case Surface::TopStep: return top_step;
    case Surface::Floor:
    case Surface::Ramp:
    case Surface::Tower: return 0.0f;
    }
    return 0.0f;
}

std::expected<Cell, std::string> parse_cell(std::string_view text) {
    if (text.size() != 2 && text.size() != 3) {
        return std::unexpected(
            std::format("\"{}\": a cell is two characters (a third for C11)", text));
    }
    Cell cell;
    switch (text[0]) {
    case '.': cell.surface = Surface::Floor; break;
    case '=': cell.surface = Surface::Roof; break;
    case '/': cell.surface = Surface::Ramp; break;
    case '1': cell.surface = Surface::LowStep; break;
    case '2': cell.surface = Surface::HighStep; break;
    case '3': cell.surface = Surface::TopStep; break;
    case '#': cell.surface = Surface::Tower; break;
    default:
        return std::unexpected(
            std::format("\"{}\": unknown surface '{}' (expected . = / 1 2 3 #)", text, text[0]));
    }
    switch (text[1]) {
    case '.': cell.thing = Thing::None; break;
    case 'A': cell.thing = Thing::Mast; break;
    case 'W': cell.thing = Thing::WaterTank; break;
    case 'H': cell.thing = Thing::Helicopter; break;
    case 'h': cell.thing = Thing::LoadedHelicopter; break;
    case 'G': cell.thing = Thing::CraneJib; break;
    case 'P': cell.thing = Thing::Skybridge; break;
    case 's': cell.thing = Thing::LowScaffold; break;
    case 'S': cell.thing = Thing::HighScaffold; break;
    case '#': cell.thing = Thing::Tower; break;
    // A ramp is written `//`, a roof `==`: the second character repeats the
    // surface, nothing stands there.
    case '/':
    case '=': cell.thing = text[1] == text[0] ? Thing::None : Thing::Tower; break;
    default:
        return std::unexpected(
            std::format("\"{}\": unknown object '{}' (expected . A W H h G P s S)", text, text[1]));
    }
    if ((text[1] == '/' || text[1] == '=') && text[1] != text[0]) {
        return std::unexpected(std::format("\"{}\": '{}' only repeats its surface", text, text[1]));
    }
    if ((cell.surface == Surface::Tower) != (cell.thing == Thing::Tower)) {
        return std::unexpected(std::format("\"{}\": a tower is written ##", text));
    }
    if (text.size() == 3) {
        switch (text[2]) {
        case 'o': cell.extra = Extra::Coins; break;
        case '*': cell.extra = Extra::PowerUp; break;
        default:
            return std::unexpected(
                std::format("\"{}\": unknown extra '{}' (expected o or *)", text, text[2]));
        }
    }
    return cell;
}

std::string notation(const Cell& cell) {
    std::string text;
    switch (cell.surface) {
    case Surface::Floor: text += '.'; break;
    case Surface::Roof: text += '='; break;
    case Surface::Ramp: text += '/'; break;
    case Surface::LowStep: text += '1'; break;
    case Surface::HighStep: text += '2'; break;
    case Surface::TopStep: text += '3'; break;
    case Surface::Tower: text += '#'; break;
    }
    switch (cell.thing) {
    case Thing::None: text += empty_mark(cell.surface); break;
    case Thing::Mast: text += 'A'; break;
    case Thing::WaterTank: text += 'W'; break;
    case Thing::Helicopter: text += 'H'; break;
    case Thing::LoadedHelicopter: text += 'h'; break;
    case Thing::CraneJib: text += 'G'; break;
    case Thing::Skybridge: text += 'P'; break;
    case Thing::LowScaffold: text += 's'; break;
    case Thing::HighScaffold: text += 'S'; break;
    case Thing::Tower: text += '#'; break;
    }
    switch (cell.extra) {
    case Extra::None: break;
    case Extra::Coins: text += 'o'; break;
    case Extra::PowerUp: text += '*'; break;
    }
    return text;
}

namespace {

// A cell, the one ahead of it in its lane (none on the last row), the one
// behind (none on the first).
struct LaneView {
    Cell        cell;
    const Cell* ahead = nullptr;
    const Cell* below = nullptr;
};

// What is wrong with a cell in its lane, if anything.
[[nodiscard]] std::optional<std::string_view> lane_problem(const LaneView& view) {
    const Surface surface = view.cell.surface;
    const bool    sloped  = surface == Surface::Ramp || is_step(surface);
    if (sloped && view.cell.thing != Thing::None) {
        return "nothing stands on a ramp or a step";
    }
    if (view.cell.thing == Thing::WaterTank && surface != Surface::Roof) {
        return "a water tank stands on a roof only (=W)";
    }
    if (!sloped) {
        return std::nullopt;
    }
    if (view.ahead == nullptr) {
        return "a ramp or a stair leads to a roof: not on the last row";
    }
    if (surface == Surface::Ramp && view.ahead->surface != Surface::Roof) {
        return "a ramp without a roof behind it (the next row must be ==)";
    }
    if (surface != Surface::Ramp &&
        (view.ahead->surface != step_after(surface) ||
         (surface != Surface::LowStep &&
          (view.below == nullptr || step_after(view.below->surface) != surface)))) {
        return "a stair is 1, then 2, then 3, then a roof";
    }
    if ((surface == Surface::Ramp || surface == Surface::LowStep) && view.below != nullptr &&
        !stands_on_floor_level(view.below->surface)) {
        return "a ramp or a stair starts from the floor";
    }
    return std::nullopt;
}

// A segment's end, from its first or last row.
[[nodiscard]] Portal portal(const Row& row) noexcept {
    Portal portal;
    portal.open = 0;
    for (i32 lane = 0; lane < sim::kLaneCount; ++lane) {
        const Cell& cell                         = row.cells.at(static_cast<usize>(lane));
        portal.roof.at(static_cast<usize>(lane)) = cell.surface == Surface::Roof;
        if (cell.surface != Surface::Tower) {
            portal.open |= static_cast<u8>(1u << static_cast<u32>(lane));
        }
    }
    return portal;
}

// What is wrong with a row as a whole, if anything.
[[nodiscard]] std::optional<std::string> row_problem(const Row& row, bool first) {
    if (!first && row.gap < kMinGap) {
        return std::format("a gap of {:.2f} s, under the reflex class ({} s)", row.gap, kMinGap);
    }
    if (std::ranges::all_of(row.cells, [](const Cell& c) { return c.surface == Surface::Tower; })) {
        return "no way through: a tower in every lane";
    }
    for (const FromSide& piece : {kCraneJib, kSkybridge, kLowScaffold, kHighScaffold}) {
        if (auto problem = check_from_side(row.cells, piece)) {
            return problem;
        }
    }
    return std::nullopt;
}

} // namespace

std::expected<void, Error> check_rows(Segment& segment, std::string_view where, f32 ramp_time) {
    const auto fail = [&](usize row, i32 lane, std::string_view what) {
        // Rows are counted from the plane, from 1, as a player meets them.
        const std::string at = lane >= 0
                                   ? std::format("row {}, lane {}", row + 1, lane_letter(lane))
                                   : std::format("row {}", row + 1);
        return failure(std::format("{}: {}: {}", where, at, what));
    };

    const std::vector<Row>& rows = segment.rows;
    if (rows.empty() || rows.size() > kMaxSegmentRows) {
        return failure(std::format("{}: 1 to {} rows", where, kMaxSegmentRows));
    }
    if (segment.duration() > kMaxSegmentDuration) {
        return failure(std::format("{}: {:.1f} s, more than {:.0f} s", where, segment.duration(),
                                   kMaxSegmentDuration));
    }
    for (usize r = 0; r < rows.size(); ++r) {
        if (const auto problem = row_problem(rows[r], r == 0)) {
            return fail(r, -1, *problem);
        }
        const Row* next = r + 1 < rows.size() ? &rows[r + 1] : nullptr;
        for (i32 lane = 0; lane < sim::kLaneCount; ++lane) {
            const auto     l    = static_cast<usize>(lane);
            const Cell&    cell = rows[r].cells.at(l);
            const LaneView view{
                .cell  = cell,
                .ahead = next != nullptr ? &next->cells.at(l) : nullptr,
                .below = r > 0 ? &rows[r - 1].cells.at(l) : nullptr,
            };
            if (const auto problem = lane_problem(view)) {
                return fail(r, lane, *problem);
            }
            if (cell.surface == Surface::Ramp && next->gap < ramp_time - 0.001f) {
                return fail(r + 1, -1,
                            std::format("{:.2f} s after a ramp: its slope takes {:.2f} s at the "
                                        "start speed",
                                        next->gap, ramp_time));
            }
        }
    }

    segment.entry = portal(rows.front());
    segment.exit  = portal(rows.back());
    segment.types = types_of(rows);
    return {};
}

ObstacleTypes types_of(const Cell& cell) noexcept {
    ObstacleTypes types = 0;
    switch (cell.surface) {
    case Surface::Roof:
    case Surface::Ramp: types |= type_bit(ObstacleType::Roof); break;
    case Surface::LowStep:
    case Surface::HighStep:
    case Surface::TopStep: types |= type_bit(ObstacleType::Stairs); break;
    case Surface::Tower: types |= type_bit(ObstacleType::Tower); break;
    case Surface::Floor: break;
    }
    switch (cell.thing) {
    case Thing::None: break;
    case Thing::Tower: types |= type_bit(ObstacleType::Tower); break;
    case Thing::Mast: types |= type_bit(ObstacleType::Mast); break;
    case Thing::WaterTank: types |= type_bit(ObstacleType::WaterTank); break;
    case Thing::Helicopter: types |= type_bit(ObstacleType::Helicopter); break;
    case Thing::LoadedHelicopter: types |= type_bit(ObstacleType::LoadedHelicopter); break;
    case Thing::CraneJib: types |= type_bit(ObstacleType::Crane); break;
    case Thing::Skybridge: types |= type_bit(ObstacleType::Skybridge); break;
    case Thing::LowScaffold: types |= type_bit(ObstacleType::LowScaffold); break;
    case Thing::HighScaffold: types |= type_bit(ObstacleType::HighScaffold); break;
    }
    return types;
}

ObstacleTypes types_of(std::span<const Row> rows) noexcept {
    ObstacleTypes types = 0;
    for (const Row& row : rows) {
        for (const Cell& cell : row.cells) {
            types |= types_of(cell);
        }
    }
    return types;
}

std::expected<SegmentLibrary, Error> SegmentLibrary::parse(std::string_view           json,
                                                           std::string_view           source,
                                                           const sim::FlightSettings& flight) {
    const sim::Lanes& lanes = flight.lanes;
    Reader            reader(source);
    const Document    document(yyjson_read(json.data(), json.size(), YYJSON_READ_NOFLAG));
    if (!document) {
        return failure(std::format("{}: not valid JSON", source));
    }
    const yyjson_val* root = yyjson_doc_get_root(document.get());
    if (!yyjson_is_obj(root)) {
        return failure(std::format("{}: expected an object", source));
    }
    const std::optional<f32> version = reader.number(root, "version", "version", 0, 1e9);
    if (!version) {
        return Fail(reader.error());
    }
    if (static_cast<u64>(*version) != kVersion) {
        return failure(std::format("{}: version {} (this game reads version {}: run "
                                   "`just segments`)",
                                   source, *version, kVersion));
    }

    SegmentLibrary library;

    // The heights, from tools/assets/cimes.mjs; the roof and the steps must
    // agree with the flight grid.
    const yyjson_val* heights = reader.field(root, "world", "world");
    if (heights == nullptr) {
        return Fail(reader.error());
    }
    Heights&                 h           = library.heights_;
    const std::optional<f32> cut         = reader.number(heights, "world", "cut", 0, 2000);
    const std::optional<f32> roof        = reader.number(heights, "world", "roof", 1, 500);
    const std::optional<f32> ramp_length = reader.number(heights, "world", "rampLength", 1, 1000);
    const std::optional<f32> duck_bottom = reader.number(heights, "world", "duckBottom", 0, 100);
    const std::optional<f32> load_bottom = reader.number(heights, "world", "loadBottom", 0, 100);
    const yyjson_val*        steps       = reader.field(heights, "world", "steps");
    if (!cut || !roof || !ramp_length || !duck_bottom || !load_bottom || steps == nullptr) {
        return Fail(reader.error());
    }
    h.cut           = *cut;
    h.roof          = lanes.upper_height - lanes.ground_height;
    h.low_step      = h.roof / 4.0f;
    h.high_step     = h.roof / 2.0f;
    h.top_step      = 3.0f * h.roof / 4.0f;
    h.ramp_length   = *ramp_length;
    h.duck_bottom   = *duck_bottom;
    h.load_bottom   = *load_bottom;
    const auto same = [](f64 a, f64 b) { return std::fabs(a - b) < 0.01; };
    if (!same(*roof, h.roof) || !yyjson_is_arr(steps) || yyjson_arr_size(steps) != 3 ||
        !same(yyjson_get_num(yyjson_arr_get(steps, 0)), h.low_step) ||
        !same(yyjson_get_num(yyjson_arr_get(steps, 1)), h.high_step) ||
        !same(yyjson_get_num(yyjson_arr_get(steps, 2)), h.top_step)) {
        return failure(std::format(
            "{}: world: the roof and the steps must be the flight grid's ({} m, {}, {} and {} m: "
            "tools/assets/lanes.mjs and sim/lanes.hpp)",
            source, h.roof, h.low_step, h.high_step, h.top_step));
    }

    const yyjson_val* segments = reader.field(root, "segments", "segments");
    if (segments == nullptr) {
        return Fail(reader.error());
    }
    if (!yyjson_is_arr(segments) || yyjson_arr_size(segments) == 0) {
        return failure(std::format("{}: segments: expected a non-empty array", source));
    }
    usize             index = 0;
    usize             count = 0;
    const yyjson_val* item  = nullptr;
    yyjson_arr_foreach(segments, index, count, item) {
        std::string where = std::format("segments[{}]", index);
        if (!yyjson_is_obj(item)) {
            return failure(std::format("{}: {}: expected an object", source, where));
        }
        Segment                    segment;
        std::optional<std::string> id = reader.string(item, where, "id");
        if (!id) {
            return Fail(reader.error());
        }
        segment.id = std::move(*id);
        where      = std::format("segments[{}] \"{}\"", index, segment.id);
        if (std::ranges::any_of(library.segments_,
                                [&](const Segment& s) { return s.id == segment.id; })) {
            return failure(std::format("{}: {}: the id is used twice", source, where));
        }

        auto              family     = reader.string(item, where, "family");
        auto              variant    = reader.string(item, where, "variant");
        auto              idea       = reader.string(item, where, "idea");
        auto              motifs     = reader.strings(item, where, "motifs");
        auto              biomes     = reader.strings(item, where, "biomes");
        auto              difficulty = reader.number(item, where, "difficulty", 1, 5);
        auto              intensity  = reader.choice(item, where, "intensity", kIntensityNames);
        auto              reaction   = reader.choice(item, where, "reaction", kReactionNames);
        const yyjson_val* rows       = reader.field(item, where, "rows");
        if (!family || !variant || !idea || !motifs || !biomes || !difficulty || !intensity ||
            !reaction || rows == nullptr) {
            return Fail(reader.error());
        }
        segment.family     = std::move(*family);
        segment.variant    = std::move(*variant);
        segment.idea       = std::move(*idea);
        segment.motifs     = std::move(*motifs);
        segment.biomes     = std::move(*biomes);
        segment.difficulty = static_cast<u8>(std::lround(*difficulty));
        segment.intensity  = static_cast<Intensity>(*intensity);
        segment.reaction   = static_cast<Reaction>(*reaction);

        if (!yyjson_is_arr(rows)) {
            return failure(std::format("{}: {}: rows: expected an array", source, where));
        }
        usize             r        = 0;
        usize             rcount   = 0;
        const yyjson_val* row_item = nullptr;
        yyjson_arr_foreach(rows, r, rcount, row_item) {
            const std::string at = std::format("{}: row {}", where, r + 1);
            Row               row;
            const auto        gap   = reader.number(row_item, at, "gap", 0, kMaxSegmentDuration);
            const yyjson_val* cells = reader.field(row_item, at, "cells");
            if (!gap || cells == nullptr) {
                return Fail(reader.error());
            }
            row.gap = *gap;
            if (!yyjson_is_arr(cells) || yyjson_arr_size(cells) != sim::kLaneCount) {
                return failure(std::format("{}: {}: three cells (G, C, D)", source, at));
            }
            for (usize lane = 0; lane < sim::kLaneCount; ++lane) {
                const yyjson_val* text = yyjson_arr_get(cells, lane);
                if (!yyjson_is_str(text)) {
                    return failure(std::format("{}: {}: a cell is a string", source, at));
                }
                auto cell = parse_cell(text_of(text));
                if (!cell) {
                    return failure(std::format("{}: {}, lane {}: {}", source, at,
                                               lane_letter(static_cast<i32>(lane)), cell.error()));
                }
                row.cells.at(lane) = *cell;
            }
            segment.rows.push_back(row);
        }
        const f32 ramp_time = h.ramp_length / flight.start_speed;
        if (auto checked = check_rows(segment, std::format("{}: {}", source, where), ramp_time);
            !checked) {
            return Fail(std::move(checked.error()));
        }
        library.segments_.push_back(std::move(segment));
    }
    if (library.segments_.size() > std::numeric_limits<SegmentIndex>::max()) {
        return failure(std::format("{}: too many segments", source));
    }
    return library;
}

const Segment& SegmentLibrary::operator[](SegmentIndex index) const noexcept {
    return segments_.at(index);
}

std::expected<SegmentIndex, Error> SegmentLibrary::find(std::string_view id) const {
    for (usize i = 0; i < segments_.size(); ++i) {
        if (segments_[i].id == id) {
            return static_cast<SegmentIndex>(i);
        }
    }
    return failure(std::format("no segment \"{}\"", id));
}

std::string_view name(Intensity intensity) noexcept {
    return kIntensityNames.at(static_cast<usize>(intensity));
}

std::string_view name(Reaction reaction) noexcept {
    return kReactionNames.at(static_cast<usize>(reaction));
}

std::string_view name(ObstacleType type) noexcept {
    constexpr std::array<std::string_view, kObstacleTypeCount> kNames{
        "tower",  "mast",      "water-tank",   "helicopter",    "loaded-helicopter",
        "crane",  "skybridge", "low-scaffold", "high-scaffold", "roof",
        "stairs",
    };
    return kNames.at(static_cast<usize>(type));
}

char lane_letter(i32 lane) noexcept {
    switch (lane) {
    case 0: return 'G';
    case 1: return 'C';
    case 2: return 'D';
    default: return '?';
    }
}

} // namespace g2t::world

#pragma once

#include <g2t/core/asset_id.hpp>
#include <g2t/core/math/vec3d.hpp>
#include <g2t/core/random.hpp>
#include <g2t/core/types.hpp>
#include <g2t/sim/collision.hpp>
#include <g2t/sim/flight.hpp>
#include <g2t/sim/ground.hpp>
#include <g2t/sim/simulation.hpp>
#include <g2t/world/biome.hpp>
#include <g2t/world/coins.hpp>
#include <g2t/world/difficulty.hpp>
#include <g2t/world/power_ups.hpp>
#include <g2t/world/runway.hpp>
#include <g2t/world/segment.hpp>

#include <array>
#include <optional>
#include <span>
#include <vector>

namespace g2t::world {

// The world (C07, B3 and B5): the segments assembled one after the other,
// seeded, with a junction between two (B2), in a ring of placed blocks
// that slides with the plane. It is what the simulation flies over: the
// ground (sim::Ground: the floor, roofs, ramps, steps) and the obstacles
// (sim::Obstacles), and what the view draws (for_each_piece).
//
//     world::World world(library, shapes, flight_settings);
//     world.reset(seed, start_distance);           // a new game
//     world.advance(plane_distance);               // before each step
//     sim::Simulation simulation(seed, flight_settings, start_distance, world.environment());
//
// Nothing is allocated after construction; positions are f64 along z, f32
// within a block (relative to its start).

// The reaction time classes' times (A3), in seconds: wide, normal, tight,
// reflex. The one place to tune them (C09).
inline constexpr std::array<f32, kReactionCount> kReactionTimes = {1.0f, 0.7f, 0.5f, 0.35f};

// Everything that shapes the assembly, in data: the game's values come from
// assets/world/difficulty.json (C09, read_difficulty), the defaults are
// C07's.
struct WorldSettings {
    std::array<f32, kReactionCount> reaction_times = kReactionTimes;

    // The ring covers this much behind the plane and ahead of it (the end of
    // the distance fog, with a margin).
    f64 behind = 200.0;
    f64 ahead  = 1700.0;

    // A calm start (A5, rule 8): nothing to dodge for this long.
    f32 lead_in = 2.5f; // seconds

    // Junctions (B2). The first row of a junction comes this long after the
    // last row of a segment; a roof that does not go on ends this long
    // after it (then the plane falls, Flight's own time).
    f32 junction_start = 0.25f;
    f32 roof_end       = 0.3f;
    // Breathing between two segments, by the more intense of the two (calm,
    // steady, intense); longer between two intense ones; plus up to
    // `breath_jitter`, seeded.
    std::array<f32, 3> breath               = {0.6f, 1.0f, 1.5f};
    f32                breath_after_intense = 2.5f;
    f32                breath_jitter        = 0.4f;
    // When there is no segment to place (a script that ended): this long of
    // nothing.
    f32 rest = 3.0f;

    // Variety and rhythm (A5, rules 5 and 6): never one of the last `recent`
    // families again (8 at most); a calm segment after two intense ones, and
    // at least every `Tier::calm_every` seconds.
    u32 recent = 6;

    // The game's progression (C09): the difficulties, the intense segments
    // and the calm ones allowed, by seconds of flight.
    std::vector<Tier> tiers{kC07Tiers.begin(), kC07Tiers.end()};
    // Each new type shown alone first (C09, decision 5); off by default.
    Presentations presentations{};

    // How the cells' coins are laid out (C11).
    CoinSettings coins{};
    // How often the power-up places are lit (C25).
    PowerUpSettings power_ups{};

    // Segment tag of each available biome (same order as the game's list).
    std::vector<std::string> biome_tags{"cimes"};
    std::optional<usize>     first_biome;
    Seconds                  biome_every = 90.0;
    // The runway before the start, where each game takes off (C13 T3).
    RunwaySettings       runway{};
    std::vector<AssetId> runway_models; // in biome order, shared dimensions

    std::vector<std::optional<SegmentIndex>> openings; // introductory segment per biome
    // A debug tool (C19, `--segment=`): every seeded world plays this
    // segment again and again, after the calm start, with its junctions;
    // the seed still picks the models' variants. Scripts (reset_script)
    // are not affected.
    std::optional<SegmentIndex> forced_segment;
    [[nodiscard]] usize         starting_biome(u64 seed) const noexcept {
        Random draw(mix64(seed, 0xC24));
        return first_biome.value_or(draw.below(static_cast<u32>(biome_tags.size())));
    }
    [[nodiscard]] f32 reaction_time(Reaction reaction) const noexcept {
        return reaction_times.at(static_cast<usize>(reaction));
    }
};

// What the view draws, and the gallery shows: one model placed in the world.
enum class PieceKind : u8 {
    Tower,            // ## : a tower-obstacle
    Ramp,             // /  : a long building's ramp
    Roof,             // == : a section of a long building
    Step,             // 1 2: a step of a stair
    Mast,             // A on the floor (from a low tower in the fog)
    RoofMast,         // A on a roof
    WaterTank,        // W
    Helicopter,       // H
    LoadedHelicopter, // h
    Crane,            // G : the crane, its mast beside the grid
    Skybridge,        // P : a skybridge (or its sign, its gondola), its core beside the grid
    LowScaffold,      // s : a scaffold walkway, its tower beside the grid
    HighScaffold,     // S : a scaffold bridge, its tower beside the grid
};

// Approach relative motion (C24): same position at the same distance,
// including a slow-down after a bump. The helicopter settles before the
// plane's nose reaches the row. No motion through a stopped or paused plane.
struct Approach {
    f64 front    = 0.0;
    f32 duration = 2.0f;
    f32 speed    = 0.0f;
    f32 offset   = 0.0f;

    [[nodiscard]] f32 elapsed(f64 plane_z) const noexcept;
    [[nodiscard]] f32 shift(f64 plane_z) const noexcept;
};

struct Piece {
    Approach         approach{};
    PieceKind        kind = PieceKind::Tower;
    AssetId          model;
    u32              variant = 0;
    Vec3d            position; // the model's base (its origin)
    sim::QuarterTurn turn    = sim::QuarterTurn::None;
    f32              stretch = 1.0f; // along z (the sections of a long building)
    sim::ObstacleId  obstacle;       // what the simulation collides with; none for surfaces
};

// The models the world places, from the catalog (tools/assets/models.mjs).
namespace models {
inline constexpr AssetId kTower            = asset_id("tower.obstacle");
inline constexpr AssetId kRamp             = asset_id("tower.ramp");
inline constexpr AssetId kRoof             = asset_id("tower.roof");
inline constexpr AssetId kStep             = asset_id("tower.step");
inline constexpr AssetId kMast             = asset_id("obstacle.mast");
inline constexpr AssetId kRoofMast         = asset_id("obstacle.roof-mast");
inline constexpr AssetId kWaterTank        = asset_id("obstacle.water-tank");
inline constexpr AssetId kCrane            = asset_id("obstacle.tower-crane");
inline constexpr AssetId kHelicopter       = asset_id("obstacle.helicopter");
inline constexpr AssetId kLoadedHelicopter = asset_id("obstacle.helicopter-load");
// C08. Over 1, 2 or 3 lanes: variants 0, 1, 2. Over one lane, the sign or the
// gondola may stand in for it (same role, same box).
inline constexpr AssetId kSkybridge        = asset_id("obstacle.skybridge");
inline constexpr AssetId kSkybridgeSign    = asset_id("obstacle.skybridge-sign");
inline constexpr AssetId kSkybridgeGondola = asset_id("obstacle.skybridge-gondola");
// C08. Over 1, 2 or 3 lanes: variants 0, 1, 2.
inline constexpr AssetId kLowScaffold  = asset_id("obstacle.scaffold");
inline constexpr AssetId kHighScaffold = asset_id("obstacle.scaffold-high");
} // namespace models

inline constexpr usize kMaxBlockRows      = kMaxSegmentRows + 3; // and the junction's
inline constexpr usize kMaxBlockObstacles = 64;
inline constexpr usize kMaxBlockPieces    = 256;
// A segment's 14 s at the top speed are 3.9 km: coins all along one lane
// would be 96 (one every 40 m), along two 192. The game's segments hold
// far fewer (one run per route, C11 T5); the validator reports a block
// that drops some.
inline constexpr usize kMaxBlockCoins = 192;
// A cell's coins make one route, or two (an arc or a low line, then a line
// after it).
inline constexpr usize kMaxBlockCoinRoutes = 2 * kMaxBlockRows * sim::kLaneCount;
// A segment's power-up places (C25): one or two are written; more are
// dropped (a problem for world-check).
inline constexpr usize kMaxBlockPowerUps = 6;
// Placed blocks at once: enough to cover `behind` and `ahead` with the
// shortest segments at the top speed.
inline constexpr usize kRingSize = 12;

inline constexpr i32 kNoSegment = -1;

// A placed block: a junction (B2) then a segment, or a junction then a
// rest. Rows are along z from `start`; a row's surfaces hold until the next
// row (the next block's first row after the last one).
struct Block {
    usize biome      = 0;
    usize next_biome = 0;

    // A generated transition is a clear junction. Its endpoints are part
    // of the block, so generating ahead never changes the current scenery.
    [[nodiscard]] bool transition() const noexcept { return biome != next_biome; }

    u64 rank    = 0;          // since the reset: 0 is the lead-in
    i32 segment = kNoSegment; // in the library
    f64 start   = 0.0;        // z of the first row
    f64 end     = 0.0;        // z of the next block's first row
    // Planned times since the reset (World::start_time() before it): at
    // `start`, at the segment's first row and at its last one (C09's
    // measures: the breath between two segments).
    Seconds time           = 0.0;
    Seconds first_row_time = 0.0;
    Seconds last_row_time  = 0.0;
    // The difficulty tier the segment was chosen in, and the most difficult
    // segment it allowed, drawn from the tier's (C09: the debug line, the
    // progression report).
    u8 tier    = 0;
    u8 hardest = 5;
    // The new type the segment presents, if it is a presentation (C09,
    // decision 5).
    std::optional<ObstacleType> presents;
    // The tempo of its rows and breath (C09, decision 3).
    f32                              tempo         = 1.0f;
    Reaction                         reaction      = Reaction::Normal;
    Intensity                        intensity     = Intensity::Calm;
    u8                               junction_rows = 0; // the first rows are the junction's
    u8                               row_count     = 0;
    std::array<f32, kMaxBlockRows>   row_z{};    // relative to start
    std::array<f32, kMaxBlockRows>   row_time{}; // planned, relative to `time`
    std::array<Cells, kMaxBlockRows> rows{};

    u16                                           obstacle_count = 0;
    std::array<sim::Obstacle, kMaxBlockObstacles> obstacles{};
    std::array<u16, kMaxBlockObstacles>           obstacle_pieces{}; // owner of the approach
    std::array<f64, kMaxBlockObstacles>           fronts{};          // z extent of each
    std::array<f64, kMaxBlockObstacles>           backs{};

    u16                                piece_count = 0;
    std::array<Piece, kMaxBlockPieces> pieces{};

    // The coins of its cells (C11), and the routes they draw; the last
    // row's come once the next block is placed. The coins that did not fit
    // (none in the game's segments).
    u16                                        coin_count = 0;
    std::array<Coin, kMaxBlockCoins>           coins{};
    u16                                        route_count = 0;
    std::array<CoinRoute, kMaxBlockCoinRoutes> routes{};
    u16                                        dropped_coins = 0;

    // Its power-up places (C25), lit or not; the last row's come with the
    // coins', once the next block is placed. Those that did not fit (or
    // found no room in their cell: none in the game's segments).
    u16                                        power_up_count = 0;
    std::array<PowerUpSpot, kMaxBlockPowerUps> power_ups{};
    u16                                        dropped_power_ups = 0;

    [[nodiscard]] f64 z(usize row) const noexcept {
        return start + static_cast<f64>(row_z.at(row));
    }
    [[nodiscard]] std::span<const Piece> placed() const noexcept {
        return {pieces.data(), piece_count};
    }
    [[nodiscard]] std::span<const Coin> placed_coins() const noexcept {
        return {coins.data(), coin_count};
    }
    [[nodiscard]] std::span<const CoinRoute> coin_routes() const noexcept {
        return {routes.data(), route_count};
    }
    [[nodiscard]] std::span<const PowerUpSpot> power_up_spots() const noexcept {
        return {power_ups.data(), power_up_count};
    }
    // The row whose surfaces hold at `z` (the last one at or before it).
    [[nodiscard]] usize row_at(f64 z) const noexcept;
};

class World final : public sim::Ground, public sim::Obstacles {
public:
    // All four must outlive the world.
    World(const SegmentLibrary& library, const sim::ShapeTable& shapes,
          const sim::FlightSettings& flight, const WorldSettings& settings = {});
    World(const World&)            = delete;
    World(World&&)                 = delete;
    World& operator=(const World&) = delete;
    World& operator=(World&&)      = delete;
    ~World()                       = default;

    // A new game: the world of `seed`, the plane starting at
    // `start_distance`, `start_time` seconds into the game's progression
    // (C09's `--start-time=`: the speed curve and the tiers start there).
    // Assembles what is ahead.
    void reset(u64 seed, f64 start_distance, Seconds start_time = 0.0) noexcept;
    // A fixed sequence of segments (tests, the validator, the gallery), then
    // rests only; `seed` picks the models' variants.
    void reset_script(std::span<const SegmentIndex> script, f64 start_distance,
                      u64 seed = 0) noexcept;
    // The last reset again (seeded or scripted): the same world from its start.
    void restart() noexcept;
    // Recycles the blocks left behind, assembles ahead (call before each step).
    void advance(f64 plane_distance) noexcept;

    // The types the player has met before (C14, decision 5: from the save,
    // then each game's): never presented again. Read by the next reset (or
    // restart); none by default. The same seed and the same types give the
    // same world.
    void                        set_known_types(ObstacleTypes types) noexcept { known_ = types; }
    [[nodiscard]] ObstacleTypes known_types() const noexcept { return known_; }
    // The types of the segments the plane has reached since the reset (the
    // first row of each, as advance() saw it): what the player has met.
    [[nodiscard]] ObstacleTypes met_types() const noexcept { return met_; }

    // sim::Ground: the floor (0), a roof, a ramp, a step.
    [[nodiscard]] f32 surface(i32 lane, f64 z) const noexcept override;
    // A ramp's and a stair's sides are walls up to the roof (C07 T7b): they
    // are climbed from their front only.
    [[nodiscard]] f32 flank(i32 lane, f64 z) const noexcept override;
    // sim::Obstacles: towers, masts, tanks, helicopters, crane jibs.
    [[nodiscard]] usize            gather(f64 from, f64 to, Seconds time,
                                          std::span<sim::Obstacle> out) const noexcept override;
    [[nodiscard]] sim::Environment environment() const noexcept {
        return {.ground = this, .obstacles = this, .shapes = shapes_};
    }

    // The placed blocks, in order along z.
    template <typename Visit>
    void for_each_block(const Visit& visit) const {
        for (u64 rank = first_rank_; rank < first_rank_ + count_; ++rank) {
            visit(blocks_.at(rank % kRingSize));
        }
    }
    // Every piece of the blocks between `from` and `to` (z): the view's and
    // the gallery's. A piece may reach a little beyond its block.
    template <typename Visit>
    void for_each_piece(f64 from, f64 to, const Visit& visit) const {
        for_each_block([&](const Block& block) {
            if (block.end >= from && block.start <= to) {
                for (const Piece& piece : block.placed()) {
                    visit(piece);
                }
            }
        });
    }
    // Every coin of the blocks between `from` and `to` (z), with its
    // reference: `visit(CoinRef, const Coin&)`. Never allocates.
    template <typename Visit>
    void for_each_coin(f64 from, f64 to, const Visit& visit) const {
        for_each_block([&](const Block& block) {
            if (block.end >= from && block.start <= to) {
                const std::span<const Coin> coins = block.placed_coins();
                for (usize i = 0; i < coins.size(); ++i) {
                    visit(CoinRef{.block = block.rank, .index = static_cast<u16>(i)}, coins[i]);
                }
            }
        });
    }
    // A coin, if its block is still placed.
    [[nodiscard]] const Coin* coin(CoinRef coin) const noexcept;
    // Every lit power-up of the blocks between `from` and `to` (z), with
    // its reference: `visit(PowerUpRef, const PowerUpSpot&)` (C25). Never
    // allocates.
    template <typename Visit>
    void for_each_power_up(f64 from, f64 to, const Visit& visit) const {
        for_each_block([&](const Block& block) {
            if (block.end >= from && block.start <= to) {
                const std::span<const PowerUpSpot> spots = block.power_up_spots();
                for (usize i = 0; i < spots.size(); ++i) {
                    if (spots[i].lit) {
                        visit(PowerUpRef{.block = block.rank, .index = static_cast<u16>(i)},
                              spots[i]);
                    }
                }
            }
        });
    }
    // A power-up's place, if its block is still placed.
    [[nodiscard]] const PowerUpSpot* power_up(PowerUpRef power_up) const noexcept;
    // The piece of an obstacle, if its block is placed.
    [[nodiscard]] const Piece* piece_of(sim::ObstacleId obstacle) const noexcept;
    // The block that holds `z`, if it is placed.
    [[nodiscard]] const Block* block_at(f64 z) const noexcept;

    [[nodiscard]] u64                        seed() const noexcept { return seed_; }
    [[nodiscard]] const SegmentLibrary&      library() const noexcept { return *library_; }
    [[nodiscard]] const sim::ShapeTable&     shapes() const noexcept { return *shapes_; }
    [[nodiscard]] const sim::FlightSettings& flight() const noexcept { return flight_; }
    [[nodiscard]] const WorldSettings&       settings() const noexcept { return settings_; }
    [[nodiscard]] const Heights&             heights() const noexcept { return heights_; }
    [[nodiscard]] f64 start_distance() const noexcept { return start_distance_; }
    // The runway the plane takes off from, just before start_distance()
    // (C13 T3): a decor piece, never an obstacle.
    [[nodiscard]] Runway runway() const noexcept {
        return runway_at(start_distance_, -heights_.cut, settings_.runway);
    }
    // How far into the game's progression the reset put the plane (C09).
    [[nodiscard]] Seconds start_time() const noexcept { return start_time_; }
    // Where the plane is planned to be after `time` seconds of play since
    // the reset, without any bump (B3): the speed curve of the flight
    // settings, from start_time() on.
    [[nodiscard]] f64 planned_distance(Seconds time) noexcept;

private:
    void              clear(f64 start_distance, u64 seed, Seconds start_time) noexcept;
    void              place_lead_in() noexcept;
    void              start_transition(Block& block, Seconds t0) noexcept;
    void              place_next() noexcept;
    [[nodiscard]] i32 choose(Block& block, Seconds time) noexcept;
    // A presentation of one of the `pending` types, if one fits (C09).
    // `must_calm`: only a calm one; else one that is not calm must last
    // `calm_until` seconds at most.
    [[nodiscard]] i32 present(Block& block, ObstacleTypes pending, ObstacleTypes unlocked,
                              bool must_calm, Seconds calm_until) noexcept;
    // Picks among candidates_ (weighted, seeded by the block's rank), and
    // empties it.
    [[nodiscard]] i32 pick(u64 rank) noexcept;
    void              add_row(Block& block, Seconds time, const Cells& cells) noexcept;
    // Lays out the junction's rows before `segment` (none: a rest); returns
    // the time the segment starts at (its rows' gaps count from there).
    // `closer`: its first gap is brought closer by the spacing (C09 T7).
    [[nodiscard]] Seconds junction(Block& block, const Segment* segment, const Progress& pace,
                                   bool closer) noexcept;
    // A row's gap at `pace` (C09, decision 3): its tempo; with `closer`
    // (the first row's, the space before the segment), its spacing too,
    // never under the segment's lead (C09 T7).
    [[nodiscard]] Seconds paced_gap(const Segment& segment, const Row& row, const Progress& pace,
                                    bool closer) const noexcept;
    void                  lay_out(Block& block) noexcept;
    void                  lay_out_row(Block& block, usize row, Random& random) noexcept;
    void add_obstacle(Block& block, PieceKind kind, AssetId model, u32 variant, Vec3d front,
                      sim::QuarterTurn turn, Approach approach = {}) noexcept;
    void add_surface(Block& block, i32 lane, usize first, usize last) noexcept;
    // The coins of the block's cells (C11), once its obstacles are placed:
    // all but the last row's (`next` null), then the last row's once the
    // next block is placed (what comes after them).
    void lay_out_coins(Block& block, const Block* next) noexcept;
    void lay_out_lane_coins(Block& block, i32 lane, const Block* next) noexcept;
    void add_coin_route(Block& block, const CoinRoute& route, f32 speed) noexcept;
    // A power-up place in lane `lane` of row `row`, between `from` and `to`
    // (z, a free stretch of its cell).
    void add_power_up(Block& block, i32 lane, usize row, f64 from, f64 to) noexcept;
    // Lights the block's places from `first` on, in the order they are
    // reached (C25, decision 3).
    void light_power_ups(Block& block, usize first) noexcept;
    // A skybridge over `lanes` (a bit each) of a row at `z`, its model's base at `y`.
    void add_skybridge(Block& block, u32 lanes, f64 y, f64 z, Random& random) noexcept;
    // A scaffold (low or high) over `lanes` of a row at `z`, its model's base at `y`.
    void add_scaffold(Block& block, bool high, u32 lanes, f64 y, f64 z) noexcept;

    const SegmentLibrary*  library_;
    const sim::ShapeTable* shapes_;
    sim::FlightSettings    flight_;
    WorldSettings          settings_;
    Heights                heights_;

    // The models: variants and depths (Kit, in world.cpp).
    std::vector<u32>   roof_variants_; // tower.roof's variants, longest first
    std::vector<f32>   roof_depths_;
    u32                tower_variants_      = 1;
    u32                helicopter_variants_ = 1;
    u32                mast_variants_       = 1;
    std::array<f32, 2> crane_mast_x_{}; // the mast's x in the crane's model, by variant
    // The grid's edge in each skybridge model (its span's face on the core's
    // side): by lanes covered, then the sign and the gondola.
    std::array<f32, 3> skybridge_edge_x_{};
    f32                sign_edge_x_    = 0.0f;
    f32                gondola_edge_x_ = 0.0f;
    // The grid's edge in each scaffold model (low, high), by lanes covered.
    std::array<std::array<f32, 3>, 2> scaffold_edge_x_{};
    f32                               step_depth_ = 50.0f;

    // The families of the segments (variants share one), and the ones this
    // world may pick (its biome).
    std::vector<u16>                       family_of_;
    std::vector<std::vector<SegmentIndex>> eligible_;
    std::vector<SegmentIndex>              candidates_; // reserved: choosing never allocates
    std::vector<u32>                       weights_;

    std::vector<Block> blocks_; // the ring, kRingSize
    u64                first_rank_ = 0;
    u64                count_      = 0;

    usize   biome_           = 0;
    Seconds next_transition_ = 0.0;
    Random  route_{0};
    u64     seed_           = 0;
    f64     start_distance_ = 0.0;
    Seconds start_time_     = 0.0;

    f64 plane_distance_ = 0.0;
    // The script (reset_script), if any.
    std::array<SegmentIndex, 64> script_{};
    usize                        script_size_ = 0;
    bool                         scripted_    = false;

    // The assembly so far: the last row's planned time, the last segments'
    // families and intensities, when the last calm one was.
    Seconds            last_row_time_ = 0.0;
    Seconds            next_time_     = 0.0; // the next block's start
    Portal             exit_;
    Intensity          last_intensity_ = Intensity::Calm;
    u32                intense_run_    = 0;
    Seconds            last_calm_time_ = 0.0;
    std::array<i32, 8> recent_families_{};
    // The power-ups lit so far (C25): when the next one may be, the last
    // one's kind (none yet: kPowerUpCount), how many.
    Seconds next_power_up_ = 0.0;
    u8      last_power_up_ = kPowerUpCount;
    u32     power_ups_lit_ = 0;
    // The types met so far in this game (C09: the presentations).
    ObstacleTypes seen_ = 0;
    // The types known before the game (C14), and those of the segments the
    // plane has reached; the next block to look at for them.
    ObstacleTypes known_         = 0;
    ObstacleTypes met_           = 0;
    u64           next_met_rank_ = 1;
    i32           last_segment_  = kNoSegment;

    // The plan (B3): the planned distance after plan_ticks_ steps.
    u64 plan_ticks_    = 0;
    f64 plan_distance_ = 0.0;
};

// The coins taken in a game (C11, decision 3): a bit per coin of each
// placed block, in fixed memory (a ring slot per block, like the world's),
// and the last ones taken with the time they were, for the view to pop
// them (decision 7). The rules fill it, the view reads it.
// Trivially copyable: part of the rules' state.
class TakenCoins {
public:
    // The most recent takings kept: a pop and its sparks last 0.35 s; even
    // three lanes of coins at the top speed (C25's magnet: 21 a second)
    // take fewer in that time.
    static constexpr usize kRecent = 32;

    struct Taking {
        CoinRef coin;
        Seconds time = 0.0; // the simulation's play time
        // Taken by the magnet's wider volume only (C25): it flies to the
        // plane instead of popping where it was.
        bool attracted = false;
    };

    [[nodiscard]] bool contains(CoinRef coin) const noexcept;
    // Takes `coin` at `time`; a block placed in the ring slot of an older
    // one starts with none taken.
    void take(CoinRef coin, Seconds time, bool attracted = false) noexcept;
    void clear() noexcept { *this = {}; }

    // The last kRecent takings, oldest first (`visit(const Taking&)`).
    template <typename Visit>
    void for_each_recent(const Visit& visit) const {
        const u32 count = recent_count_ < kRecent ? recent_count_ : static_cast<u32>(kRecent);
        for (u32 i = recent_count_ - count; i < recent_count_; ++i) {
            visit(recent_.at(i % kRecent));
        }
    }

private:
    static constexpr usize kWords = (kMaxBlockCoins + 63) / 64;

    struct Slot {
        u64                     block = ~u64{0}; // none yet
        std::array<u64, kWords> bits{};
    };

    std::array<Slot, kRingSize> slots_{};
    std::array<Taking, kRecent> recent_{};
    u32                         recent_count_ = 0; // ever, this game
};

} // namespace g2t::world

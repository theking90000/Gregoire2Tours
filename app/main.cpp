// Entry point: assembles the modules and runs the frame loop. Nothing else.

#include <g2t/assets/library.hpp>
#include <g2t/audio/live_mixer.hpp>
#include <g2t/audio/output.hpp>
#include <g2t/audio/sound_bank.hpp>
#include <g2t/core/assert.hpp>
#include <g2t/core/asset_id.hpp>
#include <g2t/core/calendar.hpp>
#include <g2t/core/fixed_step.hpp>
#include <g2t/core/log.hpp>
#include <g2t/core/time_control.hpp>
#include <g2t/gfx/color.hpp>
#include <g2t/gfx/device.hpp>
#include <g2t/gfx/line_renderer.hpp>
#include <g2t/gfx/render_target.hpp>
#include <g2t/input/event.hpp>
#include <g2t/input/multi_tap.hpp>
#include <g2t/input/touch_timing.hpp>
#include <g2t/platform/app.hpp>
#include <g2t/platform/calendar.hpp>
#include <g2t/platform/display.hpp>
#include <g2t/platform/embedded_files.hpp>
#include <g2t/platform/file.hpp>
#include <g2t/platform/loading_screen.hpp>
#include <g2t/platform/log_file.hpp>
#include <g2t/platform/memory.hpp>
#include <g2t/platform/page.hpp>
#include <g2t/platform/storage.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/save/saves.hpp>
#include <g2t/sim/controls.hpp>
#include <g2t/sim/simulation.hpp>
#include <g2t/ui/font_loader.hpp>
#include <g2t/ui/layout.hpp>
#include <g2t/ui/renderer.hpp>
#include <g2t/view/biome_layout.hpp>
#include <g2t/view/collision_shapes.hpp>
#include <g2t/view/debug_overlay.hpp>
#include <g2t/view/debug_scene.hpp>
#include <g2t/view/hud.hpp>
#include <g2t/view/perf_recording.hpp>
#include <g2t/view/quality.hpp>
#include <g2t/view/scene_view.hpp>
#include <g2t/view/takeoff.hpp>
#include <g2t/world/ambiance.hpp>
#include <g2t/world/biome.hpp>
#include <g2t/world/difficulty.hpp>
#include <g2t/world/segment.hpp>
#include <g2t/world/world.hpp>

#include "game_account.hpp"
#include "game_flow.hpp"
#include "game_missions.hpp"
#include "game_progress.hpp"
#include "game_shop.hpp"
#include "game_sound.hpp"
#include "interface.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <format>
#include <memory>
#include <optional>
#include <random>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace {

using namespace g2t;

// The game's version, from the last git tag v0.N.P (cmake/Version.cmake).
constexpr std::string_view kVersion = G2T_VERSION;

// The world's segments (C07), written by `just segments`, and the
// difficulty's settings (C09), written by hand.
constexpr std::string_view kSegmentsPath   = "world/segments.json";
constexpr std::string_view kDifficultyPath = "world/difficulty.json";
// The biome (C16, decision 9): its file names its ambiances (light, sky,
// fogs), each a file of its own; all written by hand.
constexpr std::string_view kBiomeListPath = "world/biomes.json";
constexpr std::string_view kAmbianceDir   = "world/ambiances/";

// Set to true to log every raw input event (hover moves aside, they would
// flood the log), natively and in the browser console: the way to check
// what a device really sends. The screens log their changes (GameFlow).
constexpr bool kLogInput = false;

// Launch options. Natively: `g2t --start-km=100 --invincible --seed=0x2a`
// (`just dev --start-km=100 --invincible --seed=0x2a`); in the browser,
// `?start_km=100&invincible&seed=0x2a` in the URL (web/src/main.ts passes
// them on). The debug tools (C19) are off unless asked for: without
// options, the game is the player's.
constexpr Seconds kDefaultBiomeInterval = 90.0;

struct Options {
    // --version (C36): writes the version and the data inside the program,
    // then quits before any window: a check that needs no screen.
    bool version = false;
    // Provisional (C01): where the flight starts, in kilometres, to see the
    // scene far from the world's origin (rendering precision, decision 7).
    f64 start_km = 0.0;
    // The plane goes through everything; contacts are logged (C06).
    bool invincible = false;
    // No sound at all (C17): the audio output is not even opened.
    bool mute = false;
    // The plane's engine (C17 T4): its level, × its planned volume; none
    // by default since the user removed it (C17 decision 27), `--engine=0.2`
    // to try it again (app::GameSoundSettings::engine).
    f32 engine = app::GameSoundSettings{}.engine;
    // The music's level (C17 decision 36): `--music=0.6`; none given, the
    // catalog's planned volume.
    std::optional<f32> music;
    // The audio device's buffer in frames (C17 decision 18), to try another
    // latency: `--audio-buffer=2048`; 0 for the default.
    u32 audio_buffer = 0;
    // --audio=worklet (C20 T6, a trial): in the browser, the mixer in an
    // AudioWorklet rather than in the page's callback.
    bool audio_worklet = false;
    // The first game's world (C07, decision 11): the same seed, the same
    // world. Without it, a random one, logged to play it again.
    std::optional<u64> seed;
    // A tuning tool (C09): each game starts this many seconds into the
    // game's progression, its speed and its tiers included.
    f64 start_time = 0.0;
    // The performance counter (C19), shown from the start; a three-finger
    // tap hides and shows it again.
    bool perf = false;
    // The debug keys (C19): pause, slow motion, frame by frame.
    bool debug = false;
    // Plays this segment of the world again and again (C19), e.g.
    // `gate-carrier`.
    std::string segment;
    // The debug drawings shown from the start (C19): `--draw=collision,lanes`.
    view::DebugLayers draw;
    // A screenshot of the game (C19, for agents): the frame rendered after
    // `after` seconds of flight is written to this PNG file, then the game
    // quits. The game starts by itself.
    std::string screenshot;
    f64         after = 3.0;
    // The window's size in points (C18, natively: a portrait screenshot):
    // `--window=390x844`. The browser's canvas fills its page.
    std::optional<std::pair<i32, i32>> window;
    // The ambiance file (C16): world/ambiances/<name>.json, e.g.
    // `cimes-golden`, for every game; empty: drawn from the biome's at the
    // start of each game, from its seed.
    std::string ambiance;
    std::string biome;
    Seconds     biome_every = kDefaultBiomeInterval;
    // The sun's shadows (C16 T4): `--shadows=2048` (a map of 2048 texels,
    // the default), `1024`, `512`, `blob` (the fallback: a round shadow
    // under the plane, no map) or `off`. None: the quality profile's.
    std::optional<view::ShadowQuality> shadows;
    // The quality profile (C20 T3, C32): `--quality=low`, `medium` or
    // `high` forces it (`?quality=`) over the settings' choice (kept as
    // it is), and it never drops; otherwise the settings' choice decides
    // (view::QualityPolicy): Auto is `device_quality`, chosen for the
    // device at start-up (main()), lowered one step when frames stay slow.
    std::optional<view::Quality> quality;
    view::Quality                device_quality = view::Quality::High;
    bool touch_primary = false; // the device favours swipes over keyboard hints
    // The world's curvature (C16 T7): `--curve=80,300` (metres down 1 km
    // past its start, metres ahead of the plane where it starts), instead
    // of the ambiance file's.
    std::optional<std::pair<f32, f32>> curve;
    // Bumps without hitting anything (C10, to see the fighter jets):
    // `--bump-at=3,6`, at these seconds of flight of each game.
    std::vector<f64> bump_at;
    // A crash without hitting anything (C18, to see the explosion):
    // `--crash-at=3`, at these seconds of flight of each game, also with
    // --invincible.
    std::optional<f64> crash_at;
    // Moves without a player (C18, natively: screenshots of the actions'
    // feedback): `--moves=left@2,up@3.5`, at these seconds of flight of
    // each game.
    std::vector<std::pair<sim::Command, f64>> moves;
    // Up and down without end, one move every `move_cycle` seconds of
    // flight (C20 T2: the 54 fps of a phone, without a finger on the
    // screen): `--moves=updown` (every 0.8 s) or `--moves=updown@0.5`.
    f64 move_cycle = 0.0;
    // The power-ups every game starts with (C25, to try them without
    // looking for them): `--bonus=magnet` or `--bonus=magnet,shield`
    // (afterburner, magnet, double, super-jump, shield).
    // World::power_up_bit's, 0 for none.
    world::PowerUps bonus = 0;
    // Where the save lives (C30, decision 2): `--save-dir=<folder>`
    // natively, instead of the system's data folder; `--save=memory` keeps
    // nothing on the device (`?save=memory` in the browser). To try things
    // without touching the real save.
    platform::StorageOptions storage;
    // Logs the save as it is on the device at start-up (C30): `--save-dump`,
    // `?save_dump` in the browser.
    bool save_dump = false;
    // A craft of the hangar to fly without buying it (C33 T3): `--craft=
    // biplane`, in a livery `--livery=mimosa` (alone: that livery's craft);
    // `?craft=`, `?livery=` in the browser. Nothing is written to the save;
    // the games count (every craft flies in the same box).
    std::string craft;
    std::string livery;
    // The balance at start-up (C33 T5, a trial: buying the hangar's crafts
    // without playing for them): `--coins=50000`, `?coins=50000`. Its
    // games count in no real save: kept in memory, or in --save-dir='s.
    std::optional<u64> coins;
    // The day of the daily challenge (C31), instead of the device's:
    // `--day=2026-12-25`, `?day=2026-12-25`, to try another day's world and
    // goal. Its games count in no real save (a challenge paid twice).
    std::optional<Day> day;
};

// The debug keys (C19), shown with --debug. [ and ] are physical keys: ^
// and $ on an AZERTY keyboard.
constexpr std::string_view kDebugHelp =
    "F pause  [ ] speed  N next  C boxes  L lanes  T segments  B bump";

// `argument`'s value after `prefix`, if it is a number in [low, high].
template <typename T>
[[nodiscard]] std::optional<T> parse_number(std::string_view argument, std::string_view prefix,
                                            T low, T high) {
    const std::string_view value = argument.substr(prefix.size());
    T                      number{};
    bool                   whole = false;
    if constexpr (std::is_floating_point_v<T>) {
        // Not std::from_chars: for decimals, macOS has it only from macOS 26
        // (C36: the program must open on older Macs). The C locale's strtod.
        const std::string text(value);
        char*             end = nullptr;
        number                = static_cast<T>(std::strtod(text.c_str(), &end));
        whole                 = !text.empty() && end == std::to_address(text.end());
    } else {
        const char* const last  = std::to_address(value.end());
        const auto [end, error] = std::from_chars(std::to_address(value.begin()), last, number);
        whole                   = error == std::errc{} && end == last;
    }
    if (!whole || !(number >= low) || number > high) {
        return std::nullopt;
    }
    return number;
}

// `argument`'s value after `prefix`: a seed, decimal or hexadecimal (0x…).
[[nodiscard]] std::optional<u64> parse_seed(std::string_view argument,
                                            std::string_view prefix) noexcept {
    std::string_view value = argument.substr(prefix.size());
    int              base  = 10;
    if (value.starts_with("0x") || value.starts_with("0X")) {
        value = value.substr(2);
        base  = 16;
    }
    u64               seed{};
    const char* const last  = std::to_address(value.end());
    const auto [end, error] = std::from_chars(std::to_address(value.begin()), last, seed, base);
    if (value.empty() || error != std::errc{} || end != last) {
        return std::nullopt;
    }
    return seed;
}

// A seed nobody chose: from the system's entropy (the browser's crypto).
[[nodiscard]] u64 random_seed() {
    std::random_device device;
    return (static_cast<u64>(device()) << 32u) ^ static_cast<u64>(device());
}

// The options of the debug tools' pictures (C19): --draw=, --screenshot=,
// --after=. False when `argument` is none of them.
bool parse_capture_option(std::string_view argument, Options& options) noexcept {
    constexpr std::string_view kDraw     = "--draw=";
    constexpr std::string_view kShot     = "--screenshot=";
    constexpr std::string_view kAfter    = "--after=";
    constexpr std::string_view kWindow   = "--window=";
    constexpr f64              kMaxAfter = 3600.0;
    constexpr i32              kMinSide  = 200;
    constexpr i32              kMaxSide  = 4000;
    if (argument.starts_with(kDraw)) {
        if (const auto layers = view::parse_debug_layers(argument.substr(kDraw.size()))) {
            options.draw = *layers;
        } else {
            log::warning("options: ignored {} (collision, lanes, segments)", argument);
        }
    } else if (argument.starts_with(kShot)) {
        options.screenshot = argument.substr(kShot.size());
    } else if (argument.starts_with(kAfter)) {
        if (const auto after = parse_number(argument, kAfter, 0.0, kMaxAfter)) {
            options.after = *after;
        } else {
            log::warning("options: ignored {} (seconds, 0 to {:.0f})", argument, kMaxAfter);
        }
    } else if (argument.starts_with(kWindow)) {
        const std::string_view size  = argument.substr(kWindow.size());
        const usize            cross = size.find('x');
        const auto             width = parse_number(size.substr(0, cross), "", kMinSide, kMaxSide);
        const auto height = cross == std::string_view::npos
                                ? std::nullopt
                                : parse_number(size.substr(cross + 1), "", kMinSide, kMaxSide);
        if (width && height) {
            options.window = std::pair{*width, *height};
        } else {
            log::warning("options: ignored {} (<width>x<height> in points, {} to {}, e.g. "
                         "--window=390x844)",
                         argument, kMinSide, kMaxSide);
        }
    } else {
        return false;
    }
    return true;
}

// --shadows= (C16 T4). False when `argument` is not it.
bool parse_shadows_option(std::string_view argument, Options& options) noexcept {
    constexpr std::string_view kShadows = "--shadows=";
    if (!argument.starts_with(kShadows)) {
        return false;
    }
    const std::string_view value = argument.substr(kShadows.size());
    if (value == "off") {
        options.shadows = {.map_size = 0, .blob = false};
    } else if (value == "blob") {
        options.shadows = {.map_size = 0, .blob = true};
    } else if (const auto size = parse_number(argument, kShadows, 512.0, 4096.0);
               size && (value == "512" || value == "1024" || value == "2048" || value == "4096")) {
        options.shadows = {.map_size = static_cast<u32>(*size), .blob = false};
    } else {
        log::warning("options: ignored {} (off, blob, 512, 1024, 2048 or 4096)", argument);
    }
    return true;
}

// --curve=<down>,<start> (C16 T7). False when `argument` is not it.
bool parse_curve_option(std::string_view argument, Options& options) noexcept {
    constexpr std::string_view kCurve    = "--curve=";
    constexpr f64              kMaxDown  = 1000.0;
    constexpr f64              kMaxStart = 2000.0;
    if (!argument.starts_with(kCurve)) {
        return false;
    }
    const std::string_view value = argument.substr(kCurve.size());
    const usize            comma = value.find(',');
    const auto             down  = comma == std::string_view::npos
                                       ? std::nullopt
                                       : parse_number(value.substr(0, comma), "", 0.0, kMaxDown);
    const auto             start = comma == std::string_view::npos
                                       ? std::nullopt
                                       : parse_number(value.substr(comma + 1), "", 0.0, kMaxStart);
    if (down && start) {
        options.curve = {static_cast<f32>(*down), static_cast<f32>(*start)};
    } else {
        log::warning("options: ignored {} (<metres down at 1 km, 0 to {:.0f}>,<start, metres "
                     "ahead of the plane, 0 to {:.0f}>, e.g. --curve=80,300)",
                     argument, kMaxDown, kMaxStart);
    }
    return true;
}

// --bump-at=<seconds>[,<seconds>…] (C10). False when `argument` is not it.
bool parse_bump_option(std::string_view argument, Options& options) {
    constexpr std::string_view kBumpAt   = "--bump-at=";
    constexpr usize            kMaxBumps = 8;
    constexpr f64              kMaxTime  = 3600.0;
    if (!argument.starts_with(kBumpAt)) {
        return false;
    }
    std::vector<f64> times;
    std::string_view rest = argument.substr(kBumpAt.size());
    while (times.size() <= kMaxBumps) {
        const usize comma = rest.find(',');
        const auto  time  = parse_number(rest.substr(0, comma), "", 0.0, kMaxTime);
        if (!time || (!times.empty() && *time < times.back())) {
            times.clear();
            break;
        }
        times.push_back(*time);
        if (comma == std::string_view::npos) {
            break;
        }
        rest = rest.substr(comma + 1);
    }
    if (times.empty() || times.size() > kMaxBumps) {
        log::warning("options: ignored {} (seconds of flight, in order, at most {}, e.g. "
                     "--bump-at=3,6)",
                     argument, kMaxBumps);
    } else {
        options.bump_at = std::move(times);
    }
    return true;
}

// The settings' volumes, saved (progress), shown (view) and heard (app):
// the same levels, 0 to 5 (C32 decision 6).
static_assert(progress::kTopVolume == view::kTopLevel);
static_assert(app::kVolumeLevels == view::kTopLevel + 1);
static_assert(progress::kQualityChoices.size() == view::kQualityChoices);

// The settings' quality choice, saved (progress) and shown (view): the
// same four, in the same order (C32).
[[nodiscard]] view::QualityChoice shown_choice(progress::QualityChoice choice) noexcept {
    switch (choice) {
    case progress::QualityChoice::Auto: return view::QualityChoice::Auto;
    case progress::QualityChoice::High: return view::QualityChoice::High;
    case progress::QualityChoice::Medium: return view::QualityChoice::Medium;
    case progress::QualityChoice::Low: return view::QualityChoice::Low;
    }
    return view::QualityChoice::Auto;
}

[[nodiscard]] progress::QualityChoice saved_choice(view::QualityChoice choice) noexcept {
    switch (choice) {
    case view::QualityChoice::Auto: return progress::QualityChoice::Auto;
    case view::QualityChoice::High: return progress::QualityChoice::High;
    case view::QualityChoice::Medium: return progress::QualityChoice::Medium;
    case view::QualityChoice::Low: return progress::QualityChoice::Low;
    }
    return progress::QualityChoice::Auto;
}

// --quality=low|medium|high (C20 T3). False when `argument` is not it.
bool parse_quality_option(std::string_view argument, Options& options) {
    constexpr std::string_view kQuality = "--quality=";
    if (!argument.starts_with(kQuality)) {
        return false;
    }
    if (const auto quality = view::parse_quality(argument.substr(kQuality.size()))) {
        options.quality = *quality;
    } else {
        log::warning("options: ignored {} (low, medium or high)", argument);
    }
    return true;
}

// --moves=updown or --moves=updown@<seconds> (C20 T2), past "--moves=".
// False when `value` is not it.
bool parse_move_cycle(std::string_view value, Options& options) {
    constexpr std::string_view kUpDown       = "updown";
    constexpr f64              kDefaultCycle = 0.8;
    constexpr f64              kMinCycle     = 0.1;
    constexpr f64              kMaxCycle     = 60.0;
    if (!value.starts_with(kUpDown)) {
        return false;
    }
    const std::string_view period = value.substr(kUpDown.size());
    std::optional<f64>     cycle;
    if (period.empty()) {
        cycle = kDefaultCycle;
    } else if (period.starts_with('@')) {
        cycle = parse_number(period.substr(1), "", kMinCycle, kMaxCycle);
    }
    if (cycle) {
        options.move_cycle = *cycle;
    } else {
        log::warning("options: ignored --moves={} (e.g. --moves=updown or --moves=updown@0.5)",
                     value);
    }
    return true;
}

// --moves=<move>@<seconds>[,…] (C18): left, right, up or down. False when
// `argument` is not it.
bool parse_moves_option(std::string_view argument, Options& options) {
    constexpr std::string_view kMoves    = "--moves=";
    constexpr usize            kMaxMoves = 16;
    constexpr f64              kMaxTime  = 3600.0;
    if (!argument.starts_with(kMoves)) {
        return false;
    }
    if (parse_move_cycle(argument.substr(kMoves.size()), options)) {
        return true;
    }
    std::vector<std::pair<sim::Command, f64>> moves;
    std::string_view                          rest = argument.substr(kMoves.size());
    bool                                      good = true;
    while (good && !rest.empty() && moves.size() < kMaxMoves) {
        const usize            comma = rest.find(',');
        const std::string_view move  = rest.substr(0, comma);
        const usize            at    = move.find('@');
        const std::string_view name  = move.substr(0, at);
        const auto             time  = at == std::string_view::npos
                                           ? std::nullopt
                                           : parse_number(move.substr(at + 1), "", 0.0, kMaxTime);
        std::optional<sim::Command> command;
        if (name == "left") {
            command = sim::Command::Left;
        } else if (name == "right") {
            command = sim::Command::Right;
        } else if (name == "up") {
            command = sim::Command::Up;
        } else if (name == "down") {
            command = sim::Command::Down;
        }
        good = command && time && (moves.empty() || *time >= moves.back().second);
        if (good) {
            moves.emplace_back(*command, *time);
        }
        rest = comma == std::string_view::npos ? std::string_view{} : rest.substr(comma + 1);
    }
    if (!good || moves.empty() || !rest.empty()) {
        log::warning("options: ignored {} (left, right, up or down @ seconds of flight, in "
                     "order, at most {}, e.g. --moves=left@2,up@3.5)",
                     argument, kMaxMoves);
    } else {
        options.moves = std::move(moves);
    }
    return true;
}

// --crash-at=<seconds> (C18). False when `argument` is not it.
bool parse_crash_option(std::string_view argument, Options& options) noexcept {
    constexpr std::string_view kCrashAt = "--crash-at=";
    constexpr f64              kMaxTime = 3600.0;
    if (!argument.starts_with(kCrashAt)) {
        return false;
    }
    if (const auto time = parse_number(argument, kCrashAt, 0.0, kMaxTime)) {
        options.crash_at = *time;
    } else {
        log::warning("options: ignored {} (seconds of flight, 0 to {:.0f}, e.g. --crash-at=3)",
                     argument, kMaxTime);
    }
    return true;
}

// --bonus=<name>[,<name>…] (C25). False when `argument` is not it.
bool parse_bonus_option(std::string_view argument, Options& options) noexcept {
    constexpr std::string_view kBonus = "--bonus=";
    if (!argument.starts_with(kBonus)) {
        return false;
    }
    world::PowerUps  bonus = 0;
    std::string_view names = argument.substr(kBonus.size());
    while (true) {
        const usize                         comma = names.find(',');
        const std::optional<world::PowerUp> one   = world::parse_power_up(names.substr(0, comma));
        if (!one) {
            log::warning("options: ignored {} (afterburner, magnet, double, super-jump or "
                         "shield, e.g. --bonus=magnet,shield)",
                         argument);
            return true;
        }
        bonus |= world::power_up_bit(*one);
        if (comma == std::string_view::npos) {
            break;
        }
        names.remove_prefix(comma + 1);
    }
    options.bonus = bonus;
    return true;
}

// --ambiance= (C16). False when `argument` is not it.
bool parse_ambiance_option(std::string_view argument, Options& options) noexcept {
    constexpr std::string_view kBiomeOption = "--biome=";
    if (argument.starts_with(kBiomeOption)) {
        const auto name = argument.substr(kBiomeOption.size());
        if (world::is_data_name(name)) {
            options.biome = name;
        } else {
            log::warning("options: ignored {} (expected a biome name)", argument);
        }
        return true;
    }
    constexpr std::string_view kAmbianceOption = "--ambiance=";
    if (!argument.starts_with(kAmbianceOption)) {
        return false;
    }
    if (const std::string_view name = argument.substr(kAmbianceOption.size());
        world::is_data_name(name)) {
        options.ambiance = name;
    } else {
        log::warning("options: ignored {} (a file of assets/{}, without .json)", argument,
                     kAmbianceDir);
    }
    return true;
}

// --engine=, --music=, --audio-buffer= (C17) and --audio= (C20 T6). False
// when `argument` is none of them.
bool parse_sound_option(std::string_view argument, Options& options) noexcept {
    constexpr std::string_view kEngine = "--engine=";
    constexpr std::string_view kBuffer = "--audio-buffer=";
    constexpr std::string_view kMusic  = "--music=";
    constexpr u32              kPacket = 128; // sokol_audio's packets (audio::Output)
    if (argument.starts_with(kMusic)) {
        if (const auto level = parse_number(argument, kMusic, 0.0f, 1.5f)) {
            options.music = *level;
        } else {
            log::warning("options: ignored {} (the music's level, 0 to 1.5)", argument);
        }
        return true;
    }
    if (argument.starts_with(kEngine)) {
        if (const auto level = parse_number(argument, kEngine, 0.0f, 2.0f)) {
            options.engine = *level;
        } else {
            log::warning("options: ignored {} (the engine's level, 0 to 2; 0: none)", argument);
        }
        return true;
    }
    if (argument == "--audio=worklet" || argument == "--audio=page") {
        options.audio_worklet = argument == "--audio=worklet";
        if (options.audio_worklet && !platform::in_browser()) {
            log::info("options: --audio=worklet is for the browser; natively the mixer has its "
                      "own thread already");
        }
        return true;
    }
    if (argument.starts_with(kBuffer)) {
        const auto frames = parse_number(argument, kBuffer, kPacket, 16u * 1024u);
        if (frames && *frames % kPacket == 0) {
            options.audio_buffer = *frames;
        } else {
            log::warning("options: ignored {} (frames, a multiple of {}: 512, 1024, 2048…)",
                         argument, kPacket);
        }
        return true;
    }
    return false;
}

// --save-dir= and --save= (C30). False when `argument` is neither.
bool parse_save_option(std::string_view argument, Options& options) {
    constexpr std::string_view kSaveDir = "--save-dir=";
    constexpr std::string_view kSave    = "--save=";
    if (argument.starts_with(kSaveDir)) {
        const std::string_view folder = argument.substr(kSaveDir.size());
        if (platform::in_browser()) {
            log::warning("options: ignored {} (the browser keeps the save in localStorage)",
                         argument);
        } else if (folder.empty()) {
            log::warning("options: ignored {} (a folder: --save-dir=build/save)", argument);
        } else {
            options.storage.folder = folder;
        }
        return true;
    }
    if (argument.starts_with(kSave)) {
        if (argument.substr(kSave.size()) == "memory") {
            options.storage.memory = true;
        } else {
            log::warning("options: ignored {} (only --save=memory: nothing written)", argument);
        }
        return true;
    }
    return false;
}

// The moves without a player (C18, C20), said in the log.
void log_moves(const Options& options) {
    if (!options.moves.empty()) {
        log::info("debug: {} moves of each game", options.moves.size());
    }
    if (options.move_cycle > 0.0) {
        log::info("debug: up and down without end, a move every {:.2f} s of flight",
                  options.move_cycle);
    }
}

// The option that makes the games no player's, if any (C14 T5, validated
// by the user): a capture (--screenshot, left in flight when it quits), a
// game started further on, a world forced, bonuses given, the plane
// invincible, bumps, crashes or moves without a player, the debug keys
// (pause, slow motion, bumps). Their games would count in the real save:
// records, coins, types met never presented again.
[[nodiscard]] std::string_view assisted_option(const Options& options) noexcept {
    if (options.start_km > 0.0) {
        return "--start-km=";
    }
    if (options.start_time > 0.0) {
        return "--start-time=";
    }
    if (!options.segment.empty()) {
        return "--segment=";
    }
    if (options.bonus != 0) {
        return "--bonus=";
    }
    if (options.invincible) {
        return "--invincible";
    }
    if (options.coins) {
        return "--coins=";
    }
    if (options.day) {
        return "--day=";
    }
    if (options.crash_at || !options.bump_at.empty() || !options.moves.empty() ||
        options.move_cycle > 0.0) {
        return "--crash-at=, --bump-at= or --moves=";
    }
    return {};
}

[[nodiscard]] std::string_view unfair_option(const Options& options) noexcept {
    if (!options.screenshot.empty()) {
        return "--screenshot=";
    }
    if (const auto assisted = assisted_option(options); !assisted.empty()) {
        return assisted;
    }
    return options.debug ? "--debug" : "";
}

// Such games keep the save in memory, unless a folder is given
// (--save-dir=): said in the log.
void keep_unfair_games_off_the_save(Options& options) {
    const std::string_view unfair = unfair_option(options);
    if (unfair.empty() || !options.storage.folder.empty() || options.storage.memory) {
        return;
    }
    options.storage.memory = true;
    log::info("save: kept in memory, nothing written ({} changes the game; --save-dir= to "
              "keep it in a folder)",
              unfair);
}

// The hangar's trials (C33): --craft=, --livery=, --coins=. False when
// `argument` is none of them.
bool parse_hangar_option(std::string_view argument, Options& options) {
    constexpr std::string_view kCraft    = "--craft=";
    constexpr std::string_view kLivery   = "--livery=";
    constexpr std::string_view kCoins    = "--coins=";
    constexpr u64              kMaxCoins = 100'000'000;
    if (argument.starts_with(kCraft)) {
        options.craft = argument.substr(kCraft.size());
    } else if (argument.starts_with(kLivery)) {
        options.livery = argument.substr(kLivery.size());
    } else if (argument.starts_with(kCoins)) {
        options.coins = parse_number<u64>(argument, kCoins, 0, kMaxCoins);
        if (!options.coins) {
            log::warning("options: ignored {} (a whole number of coins, 0 to {})", argument,
                         kMaxCoins);
        }
    } else {
        return false;
    }
    return true;
}

// The day of the daily challenge (C31): --day=2026-12-25. False when
// `argument` is not it.
bool parse_day_option(std::string_view argument, Options& options) {
    constexpr std::string_view kDay = "--day=";
    if (!argument.starts_with(kDay)) {
        return false;
    }
    options.day = parse_day(argument.substr(kDay.size()));
    if (!options.day) {
        log::warning("options: ignored {} (a day: 2026-12-25)", argument);
    }
    return true;
}

// The options without a value.
[[nodiscard]] bool parse_flag(std::string_view argument, Options& options) noexcept {
    using Flag       = std::pair<std::string_view, bool*>;
    const auto flags = std::to_array<Flag>({
        {"--invincible", &options.invincible},
        {"--mute", &options.mute},
        {"--perf", &options.perf},
        {"--debug", &options.debug},
        {"--save-dump", &options.save_dump},
        {"--version", &options.version},
    });
    // NOLINTNEXTLINE(readability-qualified-auto): an iterator, a pointer in some libraries only
    const auto found = std::ranges::find(flags, argument, &Flag::first);
    if (found == flags.end()) {
        return false;
    }
    *found->second = true;
    return true;
}

[[nodiscard]] Options parse_options(std::span<char* const> arguments) {
    constexpr std::string_view kStartKm    = "--start-km=";
    constexpr std::string_view kSeed       = "--seed=";
    constexpr std::string_view kSegment    = "--segment=";
    constexpr std::string_view kBiomeEvery = "--biome-every=";
    constexpr std::string_view kStartTime  = "--start-time=";
    constexpr f64              kMaxKm      = 100'000.0; // well past any real flight
    constexpr f64              kMaxTime    = 3600.0;
    Options                    options;
    // The first argument is the program.
    for (const std::string_view argument :
         arguments.subspan(std::min<usize>(1, arguments.size()))) {
        if (parse_flag(argument, options) || parse_capture_option(argument, options) ||
            parse_ambiance_option(argument, options) || parse_shadows_option(argument, options) ||
            parse_curve_option(argument, options) || parse_bump_option(argument, options) ||
            parse_crash_option(argument, options) || parse_moves_option(argument, options) ||
            parse_bonus_option(argument, options) || parse_sound_option(argument, options) ||
            parse_save_option(argument, options) || parse_quality_option(argument, options) ||
            parse_hangar_option(argument, options) || parse_day_option(argument, options)) {
            // --invincible, --mute, --perf, --debug, --save-dump, --version,
            // --draw=, --screenshot=, --after=, --window=, --ambiance=, --shadows=, --curve=,
            // --bump-at=, --crash-at=, --moves=, --bonus=, --engine=, --music=, --audio-buffer=,
            // --save-dir=, --save=, --quality=, --craft=, --livery=, --coins=, --day=
        } else if (argument.starts_with(kSegment)) {
            options.segment = argument.substr(kSegment.size());
        } else if (argument.starts_with(kSeed)) {
            options.seed = parse_seed(argument, kSeed);
            if (!options.seed) {
                log::warning("options: ignored {} (a whole number, or hexadecimal: 0x…)", argument);
            }
        } else if (argument.starts_with(kBiomeEvery)) {
            if (const auto interval = parse_number(argument, kBiomeEvery, 5.0, kMaxTime)) {
                options.biome_every = *interval;
            } else {
                log::warning("options: ignored {} (expected 5 to 3600 seconds)", argument);
            }
        } else if (argument.starts_with(kStartTime)) {
            if (const auto time = parse_number(argument, kStartTime, 0.0, kMaxTime)) {
                options.start_time = *time;
            } else {
                log::warning("options: ignored {} (seconds of flight, 0 to {:.0f})", argument,
                             kMaxTime);
            }
        } else if (argument.starts_with(kStartKm)) {
            if (const auto km = parse_number(argument, kStartKm, 0.0, kMaxKm)) {
                options.start_km = *km;
            } else {
                log::warning("options: ignored {} (kilometres, 0 to {:.0f})", argument, kMaxKm);
            }
        } else {
            log::warning("options: unknown {}", argument);
        }
    }
    keep_unfair_games_off_the_save(options);
    return options;
}

class InputLog {
public:
    void write(const input::EventQueue& events) noexcept {
        if constexpr (!kLogInput) {
            return;
        }
        for (const input::Event& event : events) {
            if (event.type == input::EventType::PointerDown) {
                pressed_ = true;
            }
            if (event.is_pointer()) {
                if (event.type != input::EventType::PointerMove || pressed_) {
                    log::info("input {:.3f} {} {} #{} ({:.3f}, {:.3f}) on {}x{}", event.time,
                              input::name(event.type),
                              event.kind == input::PointerKind::Touch ? "touch" : "mouse",
                              event.pointer, event.position.x, event.position.y, event.screen.x,
                              event.screen.y);
                }
            } else if (event.type == input::EventType::KeyDown ||
                       event.type == input::EventType::KeyUp) {
                log::info("input {:.3f} {} {}{}", event.time, input::name(event.type),
                          input::name(event.key), event.repeat ? " (repeat)" : "");
            } else {
                log::info("input {:.3f} {}", event.time, input::name(event.type));
            }
            if (event.type == input::EventType::PointerUp ||
                event.type == input::EventType::PointerCancel) {
                pressed_ = false;
            }
        }
    }

private:
    bool pressed_ = false;
};

class App final : public platform::Application {
public:
    explicit App(const Options& options)
        : options_(options), seed_(options.seed ? *options.seed : random_seed()) {
        log::info("world: seed {:#x} (play it again: --seed={:#x}, ?seed={:#x} in the browser)",
                  seed_, seed_, seed_);
        if (options.start_km > 0.0) {
            log::info("flight: starts at {:.3f} km", options.start_km);
        }
        if (options.start_time > 0.0) {
            log::info("flight: each game starts {:.1f} s into the game (speed and tiers)",
                      options.start_time);
        }
        if (options.invincible) {
            log::info("rules: invincible, contacts are only logged");
        }
        shop_.try_on(options.craft, options.livery); // C33: never bought nor saved
        if (options.perf) {
            log::info("debug: performance counter (a three-finger tap hides or shows it), "
                      "each game recorded, its report at the end (C20)");
            perf_recording_.emplace(); // its buffers, once
        }
        if (options.debug) {
            log::info("debug: keys {}", kDebugHelp);
        }
        if (!options.bump_at.empty()) {
            std::string times;
            for (const f64 time : options.bump_at) {
                times += std::format("{}{:.1f}", times.empty() ? "" : ", ", time);
            }
            log::info("debug: a bump at {} s of flight of each game", times);
        }
        for (usize i = 0; i < world::kPowerUpCount; ++i) {
            const auto power_up = static_cast<world::PowerUp>(i);
            if ((options.bonus & world::power_up_bit(power_up)) != 0) {
                log::info("debug: every game starts with the power-up {}", world::name(power_up));
            }
        }
        if (options.crash_at) {
            log::info("debug: a crash at {:.2f} s of flight of each game", *options.crash_at);
        }
        log_moves(options);
        if (options.draw.any()) {
            log::info("debug: drawings{}{}{}", options.draw.collision ? " collision" : "",
                      options.draw.lanes ? " lanes" : "", options.draw.segments ? " segments" : "");
        }
        // Natively, G2T_NETWORK_LATENCY_MS / G2T_NETWORK_KBPS make files
        // arrive like slow downloads: the way to watch the loading.
        const platform::SimulatedNetwork network = platform::simulated_network_from_environment();
        if (network.is_active()) {
            log::info("files: simulated network, {:.0f} ms per file, {:.0f} KB/s",
                      network.latency * 1000.0, network.bytes_per_second / 1024.0);
            files_.simulate_network(network);
        }
        load_save();
    }

    void init() override {
        if (!options_.screenshot.empty()) {
            if (gfx::RenderTarget::can_read()) {
                log::info("debug: screenshot to {} after {:.1f} s of game, then quit",
                          options_.screenshot, options_.after);
            } else {
                log::warning("options: --screenshot ignored (not supported here yet)");
                options_.screenshot.clear();
            }
        }
        const view::QualityProfile profile = view::quality_profile(quality_.quality());
        const view::ShadowQuality  shadows = options_.shadows.value_or(profile.shadows);
        std::string_view           source  = "the player's choice";
        if (quality_.forced()) {
            source = "forced";
        } else if (quality_.watched()) {
            source = "chosen for the device";
        }
        log::info("graphics: quality {} ({}), pixel ratio up to {:.2f}, {} particles",
                  view::name(quality_.quality()), source, profile.max_pixel_ratio,
                  profile.particles);
        if (shadows.map_size > 0) {
            log::info("graphics: shadows, a map of {} texels", shadows.map_size);
        } else {
            log::info("graphics: shadows {}",
                      shadows.blob ? "blob (round, under the plane)" : "off");
        }
        start_audio();
        graphics_.emplace(shadows, options_.perf || options_.debug || options_.draw.any(),
                          options_.debug || options_.draw.any());
        graphics_->scene.set_quality(shadows, profile.particles);
        if (options_.perf) {
            platform::watch_page(); // the swipe lag on iPhone (C19 T3)
        }
    }

    void frame(Seconds frame_time, Seconds now, const input::EventQueue& events) override {
        const auto    work_start = std::chrono::steady_clock::now();
        const Seconds interval   = frame_interval(frame_time, now);
        input_log_.write(events);
        load_assets(now);
        load_font();
        interface_.load(files_);
        shop_.load(files_);
        missions_.load(files_);
        load_segments();
        load_ambiances();
        start_game();

        // Where the game virtually is before and after this frame: the
        // frame's input events are spread over that span. Before the game
        // exists (loading), they are dropped.
        const Seconds game_time = game_ ? game_->state().time : 0.0;
        const Seconds sim_begin = game_time + clock_.accumulated();
        // The debug keys change the time given to the clock, never the
        // simulation's step.
        const Seconds elapsed = options_.debug ? time_.frame(frame_time) : frame_time;
        const u32     steps   = clock_.advance(
            game_ && world_ ? flow_.flight_frame(*world_, *game_, elapsed, now) : elapsed);
        const Seconds sim_end =
            game_time + static_cast<Seconds>(steps) * clock_.step() + clock_.accumulated();
        command_clock_.begin_frame(now, sim_begin, sim_end);
        measure_touches(now);
        measure_sound(now);

        for (const input::Event& event : events) {
            count_fingers(event); // the perf report and the quality's watch
            if (options_.perf) {
                touch_timing_.feed(event);
            }
            if (debug_input(event)) {
                continue; // the debug tools' own: never a game command
            }
            if (!options_.screenshot.empty()) {
                // A screenshot's game plays alone: a click, or the window
                // losing the focus (a pause), would change or stop it.
                continue;
            }
            if (game_ &&
                flow_.route(event, command_clock_.to_sim_time(event.time), &interface_, *game_) &&
                options_.perf) {
                touch_timing_.gesture(event);
            }
        }

        apply_shop_orders();

        if (game_) {
            rules::Game& game = *game_;
            flow_.update(static_cast<f32>(interval), sim_end, game);
            update_online(game, now);
            missions_.update(flow_.flow().screen());
            launch_game(game);
            for (u32 i = 0; i < steps; ++i) {
                scheduled_bump(game);
                scheduled_crash(game);
                scheduled_moves(game);
                game.step(clock_.step(), flow_.carpet_supply(shop_));
                flow_.buy_offers(game, shop_);
                record_flight(game);
                missions_.step(game); // and its missions (C31)
                if (sound_) {
                    sound_->step(game); // every step's events, not only the last's
                }
            }
        }

        keep_settings(); // written when changed (C14)
        play_sound();
        draw(interval, now);
        missions_.clear_fresh(); // the banner has them
        saves_.update(now);      // writes only what changed, now and then (C30)
        note_title(now);
        const bool touching = touched_ || fingers_ > 0;
        touched_            = false;
        record_perf(interval, std::chrono::steady_clock::now() - work_start, touching);
        watch_quality(interval, touching);
    }

    // The game's lifecycle (C30, decision 13), at once, maybe between frames
    // that no longer run: the pause follows it through the FocusLost event
    // of the next frame (GameFlow), the sound and the save here.
    // Android's back (C35): the pause in flight, back from a menu, and the
    // system's own at the title (the app goes to the background).
    [[nodiscard]] bool takes_back() const override {
        return flow_.flow().screen() != view::GameScreen::Title;
    }

    void lifecycle(platform::LifecycleChange change) override {
        log::info("app: {} -> {}", platform::name(change.from), platform::name(change.to));
        audio_output_.hold(platform::in_background(change.to));
        if (change.to == platform::Lifecycle::Closing && game_) {
            // Leaving in flight: the game counts as abandoned (C14, option
            // B), written at once just below (synchronously, even from the
            // browser's pagehide).
            progress_.close(*game_);
            missions_.close(*game_);
        }
        if (!platform::has_focus(change.to)) {
            saves_.flush(); // changes not written yet, out of harm's way
        }
    }

    // The quality profile now (the window's pixel ratio at start-up).
    [[nodiscard]] view::Quality quality() const noexcept { return quality_.quality(); }

    void shutdown() override {
        saves_.flush();
        audio_output_.close();
        graphics_.reset();
    }

private:
    void record_flight(const rules::Game& game) {
        const auto result = progress_.step(game);
        // Assisted sessions have no account. A forced route or an overlay
        // showing collisions also rules out ranking, but still saves locally.
        if (result && !options_.seed && options_.biome.empty() &&
            options_.biome_every == kDefaultBiomeInterval && !options_.draw.any()) {
            account_.record_score(saves_, *result, game.simulation().current().play_time,
                                  game.state().score.base);
        }
    }

    // Defer all network results while playing, even if a request finished.
    // A changed profile can safely update the cached menu data here.
    void update_online(rules::Game& game, Seconds now) {
        using enum view::GameScreen;
        const auto screen = flow_.flow().screen();
        if (screen != Title && screen != Account && screen != Ranking && screen != Settings &&
            screen != Shop && screen != Over) {
            return;
        }
        account_.update(interface_.take_account());
        if (account_.synchronize(saves_, now)) {
            shop_.refresh();
            missions_.profile_changed(game);
            if (world_) {
                progress_.prepare(*world_);
            }
        }
        account_.update_leaderboard(now, screen == Ranking);
    }

    // The save (C30): read once, before anything uses it.
    void load_save() {
        if (options_.save_dump) {
            save::log_dump(*storage_);
        }
        saves_.load();
        if (!unfair_option(options_).empty() || saves_.profile().best_of(app::kTrialProfile) != 0) {
            account_.disable();
        }
        if (!options_.storage.folder.empty() && !assisted_option(options_).empty()) {
            progress_.assisted();
        }
        if (options_.coins) {
            if (!options_.storage.folder.empty()) {
                saves_.change_profile().best[std::string(app::kTrialProfile)].offer(1);
            }
            progress::set_balance(saves_.change_profile(), saves_.device(), *options_.coins);
            log::info("debug: a balance of {} coins (--coins=)", *options_.coins);
        }
        // The daily challenge's day (C31): the device's, or --day='s.
        log::info("missions: today is {}{}",
                  format_day(options_.day.value_or(platform::today())).view(),
                  options_.day ? " (--day=)" : "");
        // The settings as they were left (C14, C32): before the sound
        // starts, and the quality before the window opens.
        const progress::PlayerSettings settings = progress_.settings();
        const view::QualityChoice      quality  = shown_choice(settings.quality);
        interface_.set_settings({
            .music   = settings.music,
            .effects = settings.effects,
            .quality = quality,
        });
        static_cast<void>(quality_.choose(quality));
    }

    // The interface's settings into the save (C32), each frame: written
    // only when they differ.
    void keep_settings() {
        progress::PlayerSettings   settings = progress_.settings();
        const view::SettingsValues values   = interface_.settings();
        settings.music                      = values.music;
        settings.effects                    = values.effects;
        settings.quality                    = saved_choice(values.quality);
        progress_.keep_settings(settings);
        // A quality chosen: at once, even on the title (C32 decision 3).
        if (const std::optional<view::Quality> changed = quality_.choose(values.quality)) {
            log::info("graphics: quality {} (the settings: {})", view::name(*changed),
                      progress::name(settings.quality));
            apply_quality(*changed);
        }
    }

    // A quality profile, now: the pixel ratio (the browser's canvas), the
    // shadow map (made again), the particles' budget (C20 T3's levers).
    void apply_quality(view::Quality quality) {
        const view::QualityProfile profile = view::quality_profile(quality);
        platform::change_max_pixel_ratio(profile.max_pixel_ratio);
        if (graphics_) {
            graphics_->scene.set_quality(options_.shadows.value_or(profile.shadows),
                                         profile.particles);
        }
    }

    // Graphics objects need the window, which exists only from init() on.
    // Member order matters: the device outlives every GPU resource.
    struct Graphics {
        Graphics(view::ShadowQuality shadows, bool overlay, bool drawings)
            : scene{device, shadows} {
            if (overlay) {
                debug_overlay.emplace(device);
            }
            if (drawings) {
                debug_scene.emplace();
                line_renderer.emplace(device, view::DebugScene::kMaxLines);
            }
        }

        gfx::Device     device;
        view::SceneView scene;
        // Only for the debug tools (C19): their text, and their drawings.
        std::optional<view::DebugOverlay> debug_overlay;
        std::optional<view::DebugScene>   debug_scene;
        std::optional<gfx::LineRenderer>  line_renderer;
        // The interface (C12), once its font has arrived.
        std::optional<ui::Renderer> ui;
    };

    void draw(Seconds interval, Seconds now) {
        if (!graphics_) {
            return; // the platform never calls frame() before init()
        }
        Graphics& graphics = *graphics_;
        // Before the pass: models that arrived go to the GPU.
        graphics.scene.update(library_);
        // The frame's scene, and its shadow map (a pass of its own) before
        // the frame's pass.
        if (game_ && world_) {
            const rules::Game&     game = *game_;
            const anim::StateBlend blend{game.blend_alpha(clock_.alpha())};
            const world::World&    world = *world_;
            dress_game(graphics.scene, world, game.state().seed,
                       blend(game.simulation().previous().flight.distance,
                             game.simulation().current().flight.distance));
            const app::PlaneLooks crafts =
                shop_.update(flow_.flow().screen(), interface_.looked_livery(), library_);
            graphics.scene.prepare(
                game.simulation(), blend, world,
                {
                    .aspect          = platform::aspect_ratio(),
                    .safe            = platform::safe_rect(),
                    .frame_time      = interval,
                    .now             = now,
                    .crash           = crash_progress(game, anim::StateBlend{clock_.alpha()}),
                    .ended           = ended_time(game, anim::StateBlend{clock_.alpha()}),
                    .bumps           = game.state().bumps,
                    .forgiven        = game.state().forgiven,
                    .escort          = escort_frame(game, anim::StateBlend{clock_.alpha()}),
                    .taken           = &game.state().taken,
                    .taken_power_ups = &game.state().taken_power_ups,
                    .shield_left =
                        game.state().power_ups.at(static_cast<usize>(world::PowerUp::Shield)),
                    .shield_broke = game.state().shield_broke,
                    .carpet       = {.left     = game.state().carpet.left,
                                     .duration = game.settings().carpet_duration,
                                     .broke    = game.state().carpet.broke},
                    .afterburner_left =
                        game.state().power_ups.at(static_cast<usize>(world::PowerUp::Afterburner)),
                    .sky_coins    = &game.state().sky_coins,
                    .takeoff      = takeoff_time(game, anim::StateBlend{clock_.alpha()}),
                    .takeoff_time = game.settings().takeoff_time,
                    .shot         = flow_.shot(game),
                    // The craft flown in its livery, and the one looked at in
                    // the shop (C15, C33).
                    .plane_craft  = crafts.plane,
                    .parked_craft = crafts.parked,
                    .plane_room   = interface_.shop_plane_room(),
                });
        }
        // The screenshot's frame is drawn off screen, to be read back.
        std::optional<gfx::RenderTarget> capture;
        if (screenshot_due()) {
            const Vec2 size = platform::framebuffer_size();
            capture.emplace(graphics.device, static_cast<i32>(size.x), static_cast<i32>(size.y));
        }
        graphics.device.begin_frame(graphics.scene.clear_color(), capture ? &*capture : nullptr);
        // The first screen waits for the essential assets.
        std::span<const view::ScreenText> labels;
        if (game_ && world_) {
            const rules::Game&     game = *game_;
            const anim::StateBlend blend{game.blend_alpha(clock_.alpha())};
            graphics.scene.render();
            labels = draw_debug(graphics, game, blend);
            draw_hud(graphics, game, interval);
        }
        draw_overlay(graphics.scene, graphics.debug_overlay, labels);
        graphics.device.end_frame();
        if (capture) {
            save_screenshot(*capture);
        }
    }

    // The screenshot (C19): once the game has run `--after` seconds. The
    // game's clock, not the flight's: once the game ends (a crash, the
    // jets' capture, C10) the flight stops, the game's clock does not.
    [[nodiscard]] bool screenshot_due() const noexcept {
        return !options_.screenshot.empty() && !screenshot_taken_ && game_ &&
               game_->state().time - game_->state().start_time >= options_.after;
    }

    void save_screenshot(const gfx::RenderTarget& target) {
        screenshot_taken_   = true;
        const Seconds flown = game_ ? game_->state().time - game_->state().start_time : 0.0;
        auto          image = target.read();
        if (!image) {
            log::error("debug: no screenshot: {}", image.error());
        } else if (const auto written = gfx::write_png(options_.screenshot, *image); !written) {
            log::error("debug: no screenshot: {}", written.error());
        } else {
            log::info("debug: screenshot {} ({}x{}, after {:.2f} s of game)", options_.screenshot,
                      image->width, image->height, flown);
        }
        platform::quit();
    }

    // The debug drawings (C19) over the scene; their labels, for the
    // overlay.
    [[nodiscard]] std::span<const view::ScreenText>
    draw_debug(Graphics& graphics, const rules::Game& game, anim::StateBlend blend) noexcept {
        if (!layers_.any() || !graphics.debug_scene || !graphics.line_renderer || !world_) {
            return {};
        }
        const view::CameraRig& rig = graphics.scene.camera_rig();
        graphics.debug_scene->build(layers_, game.simulation(), blend, *world_, rig,
                                    graphics.device.clip_depth());
        graphics.line_renderer->draw(rig.camera, graphics.debug_scene->lines());
        return graphics.debug_scene->labels();
    }

    // The interface's font (C12), then the HUD. Without it (a broken
    // file), the game plays on without its HUD.
    void load_font() {
        if (interface_.ready() || !graphics_) {
            return;
        }
        std::optional<ui::FontResult> result = font_loader_.poll(files_);
        if (!result) {
            return;
        }
        if (!*result) {
            log::error("ui: {}", result->error().message);
            return;
        }
        const ui::LoadedFont& loaded = **result;
        graphics_->ui.emplace(graphics_->device, loaded.font, loaded.image);
        interface_.create(loaded.font);
    }

    [[nodiscard]] static ui::Screen screen() noexcept {
        return ui::Screen::of(platform::framebuffer_size(), platform::pixel_scale(),
                              platform::safe_rect(), view::kUiStyle.scale);
    }

    // The interface (C12, C13): the HUD, then the screens over it, in one
    // batch (one draw call). Over the scene and the debug drawings, under
    // the debug text.
    void draw_hud(Graphics& graphics, const rules::Game& game, Seconds interval) noexcept {
        if (!interface_.ready() || !graphics.ui) {
            return;
        }
        const Seconds    scaled = game.settings().takeoff_time / view::TakeoffLook{}.length;
        const ui::Screen on     = screen();
        graphics.ui->draw(
            interface_.build(flow_.flow(), game,
                             {
                                 .time     = takeoff_time(game, anim::StateBlend{clock_.alpha()}),
                                 .lift_off = view::TakeoffLook{}.lift_off * scaled,
                             },
                             static_cast<f32>(interval), on,
                             {
                                 .standing       = progress_.standing(),
                                 .last           = progress_.last(),
                                 .shop           = shop_.frame(),
                                 .missions       = missions_.frame(),
                                 .pause_missions = missions_.pause(),
                                 .over_missions  = missions_.over(),
                                 .banners        = missions_.fresh(),
                                 .hint           = flow_.hint(),
                                 .offers         = flow_.offers(game, shop_),
                                 .account        = account_.frame(),
                             },
                             graphics.scene.flash()),
            on.size);
    }

    // Where the debug text goes: the safe area, under the HUD's top row.
    [[nodiscard]] Rect overlay_area() const noexcept {
        Rect area = platform::safe_rect();
        if (const view::Hud* hud = interface_.hud()) {
            const view::HudLayout& layout = hud->layout();
            const f32 below = std::max(layout.pause_touch.max.y, layout.coins.max.y); // points
            area.min.y      = std::max(area.min.y, below / screen().size.y);
        }
        return area;
    }

    // The debug tools' input (C19): a three-finger tap shows or hides the
    // performance counter. True when the event is theirs alone.
    [[nodiscard]] bool debug_input(const input::Event& event) noexcept {
        if (options_.debug && debug_key(event)) {
            if (!options_.storage.folder.empty() &&
                (!time_.normal() || event.key == input::Key::B)) {
                progress_.assisted();
            }
            return true;
        }
        if (!options_.perf) {
            return false;
        }
        const input::MultiTapResult touch = multi_tap_.feed(event);
        if (touch.cancel) {
            // The first finger was the game's: it must not end as a tap or a
            // swipe.
            input::Event cancel = event;
            cancel.type         = input::EventType::PointerCancel;
            cancel.pointer      = *touch.cancel;
            static_cast<void>(flow_.controls().feed(cancel));
        }
        if (touch.tap) {
            perf_shown_ = !perf_shown_;
        }
        return touch.claimed;
    }

    // The time since the last frame started, unsmoothed (the platform's
    // `frame_time` is smoothed and would hide the hitches the counter is
    // for).
    [[nodiscard]] Seconds frame_interval(Seconds frame_time, Seconds now) noexcept {
        const Seconds interval = last_frame_start_ ? now - *last_frame_start_ : frame_time;
        last_frame_start_      = now;
        return interval;
    }

    // A debug drawing's key: on, off (held: once).
    static void toggle(const input::Event& event, bool& layer) noexcept {
        if (!event.repeat) {
            layer = !layer;
        }
    }

    // The debug keys (C19, with --debug): F pauses (P is the game's own
    // pause), [ and ] slow down and speed up, N steps once while paused; C,
    // L and T show or hide the debug drawings. True when the key is theirs.
    [[nodiscard]] bool debug_key(const input::Event& event) noexcept {
        if (event.type != input::EventType::KeyDown) {
            return false;
        }
        switch (event.key) {
        case input::Key::F:
            if (!event.repeat) {
                time_.toggle_pause();
            }
            return true;
        case input::Key::N: time_.step_once(); return true; // held: steps on
        case input::Key::LeftBracket:
            if (!event.repeat) {
                time_.slower();
            }
            return true;
        case input::Key::RightBracket:
            if (!event.repeat) {
                time_.faster();
            }
            return true;
        case input::Key::C: toggle(event, layers_.collision); return true;
        case input::Key::L: toggle(event, layers_.lanes); return true;
        case input::Key::T: toggle(event, layers_.segments); return true;
        case input::Key::B:
            // A bump without hitting anything: the fighter jets (C10).
            if (!event.repeat && game_) {
                game_->bump_now();
            }
            return true;
        default: return false;
        }
    }

    void draw_overlay(const view::SceneView& scene, std::optional<view::DebugOverlay>& overlay,
                      std::span<const view::ScreenText> labels) {
        if (!overlay) {
            return;
        }
        std::array<std::string_view, 11> lines{};
        usize                            count = 0;
        if (perf_shown_) {
            if (perf_recording_ && perf_recording_->recording()) {
                lines.at(count++) = perf_status_.view();
            }
            for (const view::TextLine& line : touch_lines_) {
                lines.at(count++) = line.view();
            }
            if (mixer_ && audio_output_.is_open()) {
                lines.at(count++) = sound_line_.view();
            }
        }
        // The last game's report (C20 T2), at the bottom, clear of the menus,
        // until the next game starts.
        std::array<std::string_view, std::tuple_size_v<decltype(view::PerfLines::lines)>> report{};
        usize report_count = 0;
        if (perf_shown_ && perf_report_ && perf_recording_ && !perf_recording_->recording()) {
            for (const view::TextLine& line : perf_report_->view()) {
                report.at(report_count++) = line.view();
            }
        }
        if (options_.debug) {
            lines.at(count++) = kDebugHelp;
            if (!time_.normal()) {
                lines.at(count++) = time_state();
            }
            if (game_ && world_) {
                describe_progress(game_->simulation().current().flight, *world_,
                                  game_->state().coins);
                lines.at(count++) = progress_lines_.at(0).view();
                lines.at(count++) = progress_lines_.at(1).view();
                lines.at(count++) = progress_lines_.at(2).view();
                lines.at(count++) = progress_lines_.at(3).view();
            }
        }
        overlay->draw(perf_shown_ ? &scene.stats().live() : nullptr, std::span(lines).first(count),
                      overlay_area(), platform::framebuffer_size(), platform::pixel_scale(), labels,
                      std::span(report).first(report_count));
    }

    // The loading time (C20 T2): from the launch (in the browser, the page's
    // start, its .wasm included) to the first frame of the title screen.
    void note_title(Seconds now) {
        if (title_time_ || !game_ || !interface_.ready()) {
            return;
        }
        const std::optional<Seconds> page = platform::page_age();
        title_time_                       = page.value_or(now);
        log::info("app: title screen after {:.2f} s (since {})", *title_time_,
                  page ? "the page started loading" : "the start");
    }

    // Whether a finger is on the screen this frame (C20 T2: the swipes'
    // cost on a phone, apart from the moves').
    void count_fingers(const input::Event& event) noexcept {
        if (event.type == input::EventType::FocusLost) {
            fingers_ = 0;
        }
        if (event.kind != input::PointerKind::Touch) {
            return;
        }
        switch (event.type) {
        case input::EventType::PointerDown: ++fingers_; break;
        case input::EventType::PointerUp:
        case input::EventType::PointerCancel: fingers_ = fingers_ > 0 ? fingers_ - 1 : 0; break;
        default: break;
        }
        touched_ = true;
    }

    // The game's frames, recorded with --perf (C20 T2): from the take-off to
    // the end of the crash (or an abandon); the report at the end, on
    // screen and in the log.
    void record_perf(Seconds interval, std::chrono::steady_clock::duration work, bool touching) {
        if (!perf_recording_ || !game_) {
            return;
        }
        view::PerfRecording& recording = *perf_recording_;
        const rules::Game&   game      = *game_;
        const rules::Phase   phase     = game.state().phase;
        const bool playing = phase == rules::Phase::TakingOff || phase == rules::Phase::Flying ||
                             phase == rules::Phase::Crashing;
        if (playing && !recording.recording()) {
            // This frame's interval still belongs to the title screen.
            recording.start();
            return;
        }
        if (!playing && recording.recording()) {
            report_perf(recording.finish(), recording.budget());
            return;
        }
        if (!recording.recording()) {
            return;
        }
        const sim::Flight& flight = game.simulation().current().flight;
        const bool         moving = flight.hop != sim::Hop::None || !flight.sideways.finished() ||
                                    !flight.impact.finished();
        recording.add(
            {
                .interval_ms = static_cast<f32>(interval * 1000.0),
                .work_ms     = std::chrono::duration<f32, std::milli>(work).count(),
                .moving      = moving,
                .touching    = touching,
            },
            game.paused());
        perf_status_ = view::text_line("rec {:.0f} s", game.state().time - game.state().start_time);
    }

    // The quality's watch (C20 T3): frames of play without a finger on the
    // screen; one step down at once when they stay slow.
    void watch_quality(Seconds interval, bool touching) {
        if (!game_ || !graphics_) {
            return;
        }
        const rules::Game& game   = *game_;
        const bool         flying = game.state().phase == rules::Phase::Flying;
        const auto lower = quality_.add(interval * 1000.0, flying && !game.paused() && !touching);
        if (!lower) {
            return;
        }
        log::warning("graphics: frames slow for {:.0f} s, quality lowered to {}",
                     view::QualityWatchSettings{}.window, view::name(*lower));
        apply_quality(*lower);
    }

    void report_perf(const view::PerfReport& report, const view::PerfBudget& budget) {
        const platform::MemoryReading memory = platform::read_memory();
        const view::PerfContext       context{
            .backend         = graphics_ ? graphics_->device.backend() : std::string_view{},
            .quality         = view::name(quality_.quality()),
            .memory_used     = memory.used,
            .memory_reserved = memory.reserved,
            .memory_script   = memory.script,
            .memory_peak     = memory.peak,
            .title           = title_time_,
        };
        perf_report_ = view::format_report(report, context, budget);
        view::log_report(report, context, budget);
        if (mixer_ && audio_output_.is_open()) {
            // The sound's delay (C20 T6), as the ?perf line shows it.
            const SoundWorst worst = sound_worst();
            log::info("perf: sound on the {}: orders wait {:.1f} ms (worst {:.1f} of the last "
                      "seconds), + a block of {:.1f} ms, + the browser's output {:.1f} ms; "
                      "device callbacks {:.1f} ms apart at worst, mixing {:.2f} ms at worst, "
                      "{} late (more than 1.5 blocks apart) since it opened; {} orders dropped "
                      "since the start",
                      audio_output_.mode(), mixer_->take_wait().last, worst.wait,
                      1000.0 * audio_output_.block_time(),
                      1000.0 * platform::browser_audio_latency().value_or(0.0), worst.gap,
                      worst.render, sound_late_, mixer_->dropped());
        }
    }

    // The touch measures under the counter (C19 T3: the swipe lag on
    // iPhone). See the C19 sheet, « Interfaces », to read them.
    void measure_touches(Seconds now) {
        ++frames_;
        if (!options_.perf) {
            return;
        }
        touch_timing_.begin_frame(now);
        const platform::PageReadings page = platform::read_page();
        if (now - page_window_start_ >= input::TouchTiming::kWindow) {
            page_worst_.at(1)  = page_worst_.at(0);
            page_worst_.at(0)  = 0.0;
            page_window_start_ = now;
        }
        page_worst_.at(0)    = std::max(page_worst_.at(0), page.touch_delay_worst_ms);
        const f64 page_worst = std::max(page_worst_.at(0), page_worst_.at(1));

        const input::TouchReading touch = touch_timing_.reading();
        touch_lines_.at(0) = view::text_line("touch {:.0f}/{:.0f} wait {:.0f}/{:.0f} ms b{}/{}",
                                             page.touch_delay_ms, page_worst, touch.wait_ms,
                                             touch.wait_ms_worst, touch.burst, touch.burst_worst);
        touch_lines_.at(1) = view::text_line("swipe {:.0f}/{:.0f} ms {}mv y{:.0f}%",
                                             touch.gesture_ms, touch.gesture_ms_worst,
                                             touch.gesture_moves, touch.gesture_start_y * 100.0f);
        touch_lines_.at(2) = view::text_line(
            "scr{} vv{} y{:.0f} foc{}{} #{}", page.scrolls, page.viewport_changes, page.scroll_y,
            touch.focus_losses, page.standalone ? " PWA" : "", frames_);
    }

    // The sound's worst: an order's wait, the gap between the device's
    // callbacks and their mixing time (ms).
    struct SoundWorst {
        f32 wait   = 0.0f;
        f32 gap    = 0.0f;
        f32 render = 0.0f;
    };

    // The sound's delay under the counter (C20 T6): an order's wait before
    // the audio side mixes it (last / worst of the last seconds), the
    // device block it is mixed into (heard a block later at most), and
    // what the browser says its output adds; then the device's callbacks
    // and the orders lost since the start (D, LiveMixer::dropped()). Read in
    // the C20 sheet, « Son (T6) ».
    void measure_sound(Seconds now) {
        if (!options_.perf || !mixer_) {
            return;
        }
        const audio::OrderWait      wait   = mixer_->take_wait();
        const audio::Output::Timing timing = audio_output_.take_timing();
        if (now - sound_window_start_ >= input::TouchTiming::kWindow) {
            sound_worst_.at(1)  = sound_worst_.at(0);
            sound_worst_.at(0)  = {};
            sound_window_start_ = now;
        }
        SoundWorst& window     = sound_worst_.at(0);
        window.wait            = std::max(window.wait, wait.worst);
        window.gap             = std::max(window.gap, timing.gap_ms);
        window.render          = std::max(window.render, timing.render_ms);
        sound_late_            = timing.late;
        const SoundWorst worst = this->sound_worst();
        const Seconds    out   = platform::browser_audio_latency().value_or(0.0);
        sound_line_            = view::text_line(
            "snd {} {:.0f}/{:.0f} +{:.0f} +{:.0f} cb{:.0f}/{:.1f} L{} D{}", audio_output_.mode(),
            wait.last, worst.wait, 1000.0 * audio_output_.block_time(), 1000.0 * out, worst.gap,
            worst.render, timing.late, mixer_->dropped());
    }

    // The worst of the last two windows.
    [[nodiscard]] SoundWorst sound_worst() const noexcept {
        return {
            .wait   = std::max(sound_worst_.at(0).wait, sound_worst_.at(1).wait),
            .gap    = std::max(sound_worst_.at(0).gap, sound_worst_.at(1).gap),
            .render = std::max(sound_worst_.at(0).render, sound_worst_.at(1).render),
        };
    }

    // Where the game is in its progression (C09, with --debug): the time of
    // flight, the speed, the tier the segment under the plane was chosen in
    // and its tempo, the coins taken (C11), then that segment and its difficulty (and the type
    // it presents, if any).
    void describe_progress(const sim::Flight& flight, const world::World& world,
                           u32 coins) noexcept {
        // The biome and the game's ambiance (C16).
        progress_lines_.at(2) =
            ambiances_ready_
                ? view::text_line("biome {}  ambiance {}", ambiances_.at(ambiance_index_).biome,
                                  ambiance_names_.at(ambiance_index_))
                : view::text_line("");
        const world::Block* block = world.block_at(flight.distance);
        progress_lines_.at(0)     = view::text_line(
            "t {:.1f} s  {:.0f} m/s  tier {}  d<={}  tempo {:.2f}", flight.flying_time,
            flight.speed, block != nullptr ? block->tier : 0, block != nullptr ? block->hardest : 0,
            block != nullptr ? block->tempo : 1.0f);
        progress_lines_.at(3) = view::text_line("coins {}", coins);
        if (block == nullptr || block->segment == world::kNoSegment) {
            progress_lines_.at(1) =
                view::text_line("{}", block != nullptr && block->rank == 0 ? "lead-in" : "rest");
            return;
        }
        const world::Segment& segment =
            world.library()[static_cast<world::SegmentIndex>(block->segment)];
        progress_lines_.at(1) = block->presents
                                    ? view::text_line("{} d{} +{}", segment.id, segment.difficulty,
                                                      world::name(*block->presents))
                                    : view::text_line("{} d{}", segment.id, segment.difficulty);
    }

    // The line under the debug keys' help when time is not normal.
    [[nodiscard]] std::string_view time_state() const noexcept {
        if (time_.paused()) {
            return "PAUSED";
        }
        return time_.speed() >= 0.5 ? "SLOW x0.5" : "SLOW x0.25";
    }

    // `--segment=`: the segment every world plays (C19), if it exists.
    void force_segment(const world::SegmentLibrary& library) {
        if (options_.segment.empty()) {
            return;
        }
        if (const auto index = library.find(options_.segment)) {
            world_settings_.forced_segment = *index;
            log::info("world: only segment {}, again and again", options_.segment);
            return;
        }
        std::string names;
        for (const world::Segment& segment : library.segments()) {
            names += names.empty() ? "" : ", ";
            names += segment.id;
        }
        log::warning("options: no segment \"{}\", the world is the usual one; segments: {}",
                     options_.segment, names);
    }

    // The world's segments (C07) and the difficulty's settings (C09): read
    // once, at startup, like the catalog. The game cannot be played without
    // them. The difficulty first: the segments are checked against its
    // speed curve.
    void load_segments() {
        if (segments_ || data_failed_) {
            return;
        }
        if (!segments_request_ || !difficulty_request_) {
            segments_request_ =
                segments_request_ ? segments_request_ : files_.request(kSegmentsPath);
            difficulty_request_ =
                difficulty_request_ ? difficulty_request_ : files_.request(kDifficultyPath);
            return;
        }
        if (files_.status(*segments_request_) == platform::FileStatus::Pending ||
            files_.status(*difficulty_request_) == platform::FileStatus::Pending) {
            return;
        }
        auto data           = files_.take(*segments_request_);
        auto difficulty     = files_.take(*difficulty_request_);
        segments_request_   = std::nullopt;
        difficulty_request_ = std::nullopt;
        if (!difficulty) {
            fail_data(difficulty.error().message());
            return;
        }
        if (const auto read = world::read_difficulty(text_of(*difficulty), kDifficultyPath,
                                                     flight_settings_, world_settings_);
            !read) {
            fail_data(read.error().message);
            return;
        }
        log::info("world: difficulty in {} tiers, {:.0f} to {:.0f} m/s",
                  world_settings_.tiers.size(), flight_settings_.start_speed,
                  flight_settings_.top_speed);
        if (!data) {
            fail_data(data.error().message());
            return;
        }
        auto library =
            world::SegmentLibrary::parse(text_of(*data), kSegmentsPath, flight_settings_);
        if (!library) {
            fail_data(library.error().message);
            return;
        }
        log::info("world: {} segments", library->size());
        force_segment(*library);
        segments_.emplace(std::move(*library));
    }

    // Consume a metadata file once it arrives. Retry later if the shared
    // file queue was full (models load at the same time).
    std::optional<std::string> read_metadata(std::string_view path) {
        if (!biome_request_) {
            biome_request_ = files_.request(path);
            return std::nullopt;
        }
        if (files_.status(*biome_request_) == platform::FileStatus::Pending) {
            return std::nullopt;
        }
        auto data = files_.take(*biome_request_);
        biome_request_.reset();
        if (!data) {
            fail_data(data.error().message());
            return std::nullopt;
        }
        return text_of(*data);
    }

    void load_biome_list() {
        const auto data = read_metadata(kBiomeListPath);
        if (!data) {
            return;
        }
        auto list = world::read_biomes(*data, kBiomeListPath);
        if (!list) {
            fail_data(list.error().message);
            return;
        }
        biome_names_ = std::move(list->playable);
        if (std::ranges::find(list->tests, options_.biome) != list->tests.end()) {
            biome_names_.push_back(options_.biome);
        }
        if (!options_.biome.empty()) {
            const auto found = std::ranges::find(biome_names_, options_.biome);
            if (found == biome_names_.end()) {
                log::warning("options: unknown biome {}, ignoring", options_.biome);
            } else {
                world_settings_.first_biome = static_cast<usize>(found - biome_names_.begin());
            }
        }
        world_settings_.biome_every = options_.biome_every;
        world_settings_.biomes.resize(biome_names_.size());
    }

    void load_biome() {
        const auto& name = biome_names_.at(biomes_.size());
        const auto  path = std::format("world/biomes/{}.json", name);
        const auto  data = read_metadata(path);
        if (!data) {
            return;
        }
        auto biome = world::read_biome(*data, path);
        if (!biome || biome->name != name) {
            fail_data(biome ? std::format("{}: expected biome {}", path, name)
                            : biome.error().message);
            return;
        }
        ambiance_offsets_.push_back(ambiance_names_.size());
        if (options_.ambiance.empty()) {
            for (const auto& ambiance : biome->ambiances) {
                ambiance_names_.push_back(ambiance.name);
                ambiance_owners_.push_back(biomes_.size());
            }
        } else if (ambiance_names_.empty()) {
            ambiance_names_.push_back(options_.ambiance);
        }
        biomes_.push_back(std::move(*biome));
    }

    // Only the small settings files are needed here. A forced ambiance
    // overrides the entire route, including the test biome.
    void load_ambiances() {
        if (ambiances_ready_ || data_failed_) {
            return;
        }
        if (biome_names_.empty()) {
            load_biome_list();
            return;
        }
        if (biomes_.size() < biome_names_.size()) {
            load_biome();
            return;
        }
        const usize i    = ambiances_.size();
        const auto  path = std::format("{}{}.json", kAmbianceDir, ambiance_names_.at(i));
        const auto  data = read_metadata(path);
        if (!data) {
            return;
        }
        auto ambiance = world::read_ambiance(*data, path);
        if (!ambiance) {
            fail_data(ambiance.error().message);
            return;
        }
        if (options_.ambiance.empty() &&
            ambiance->biome != biome_names_.at(ambiance_owners_.at(i))) {
            fail_data(std::format("{}: unexpected biome {}", path, ambiance->biome));
            return;
        }
        if (options_.curve) {
            ambiance->curvature       = options_.curve->first;
            ambiance->curvature_start = options_.curve->second;
        }
        ambiances_.push_back(std::move(*ambiance));
        ambiances_ready_ = ambiances_.size() == ambiance_names_.size();
    }

    [[nodiscard]] usize ambiance_for(usize biome, u64 seed) const noexcept {
        return options_.ambiance.empty()
                   ? ambiance_offsets_.at(biome) + world::pick_ambiance(biomes_.at(biome), seed)
                   : 0;
    }

    // The ground and the first silhouettes on the far bank are already
    // in sight before the light changes. Prioritize just those variants
    // within the existing stream, once when the next biome enters it.
    void prepare_crossing(usize current, usize next) {
        const auto  revision = library_.revision();
        const auto& from     = biomes_.at(current);
        const auto& to       = biomes_.at(next);
        library_.keep_biomes(from.models, to.models);
        if (current == next || library_.revision() == revision || to.scene.layers.empty()) {
            return;
        }
        constexpr assets::Priority kGroundPriority = 4;
        constexpr assets::Priority kBankPriority   = 3;
        const auto&                ground          = to.scene.layers.front();
        library_.request(ground.model, kGroundPriority, ground.variant);
        if (from.scene.layers.empty() && to.scene.edge) {
            library_.request(to.scene.edge->model, kGroundPriority);
        }
        for (const auto& bank : to.scene.crossing) {
            library_.request(bank.model, kBankPriority, bank.variant);
        }
    }

    // Use the same interpolated distance as the view. Pausing or slowing
    // down also pauses or slows the transition.
    void dress_game(view::SceneView& scene, const world::World& world, u64 seed, f64 distance) {
        const auto* block = world.block_at(distance);
        if (block == nullptr) {
            return;
        }
        usize next = block->next_biome;
        world.for_each_block([&](const world::Block& ahead) {
            if (next == block->biome && ahead.rank > block->rank && ahead.transition()) {
                next = ahead.next_biome;
            }
        });
        prepare_crossing(block->biome, next);
        // On the first frame of a layered start, put the deck and title
        // scenery ahead of distant models, still below the shop's craft.
        const auto& departure = biomes_.at(block->biome).scene.departure;
        if (block->rank == 0 && dressed_seed_ != seed && !departure.empty()) {
            constexpr assets::Priority kDeckPriority    = 10;
            constexpr assets::Priority kSceneryPriority = 5;
            library_.request(world.runway().model, kDeckPriority);
            for (const auto& layer : departure) {
                library_.request(layer.model, kSceneryPriority, layer.variant);
            }
        }
        race_music_          = biomes_.at(block->biome).music;
        next_music_          = biomes_.at(next).music;
        const usize index    = ambiance_for(block->biome, seed);
        const auto& ambiance = ambiances_.at(index);
        if (block->transition() && options_.ambiance.empty()) {
            const auto& destination = ambiances_.at(ambiance_for(block->next_biome, seed));
            const auto  t =
                static_cast<f32>((distance - block->start) / (block->end - block->start));
            scene.set_ambiance(ambiance, destination, smoothstep(0.0f, 1.0f, t));
            dressed_seed_.reset();
            ambiance_index_ = index;
            return;
        }
        if (dressed_seed_ == seed && ambiance_index_ == index) {
            return;
        }
        dressed_seed_   = seed;
        ambiance_index_ = index;
        scene.set_ambiance(ambiance);
        // The web page around the canvas takes the sky's colour (C16 T6),
        // only when it changes (ROADMAP §7: nothing to the page each frame).
        const u32 page = gfx::srgb_code(scene.page_color());
        if (page != page_color_) {
            page_color_ = page;
            platform::set_page_color(page);
            log::info("page: background #{:06X}", page);
        }
        log::info("world: ambiance {} (biome {}, seed {:#x})", ambiance_names_.at(ambiance_index_),
                  ambiances_.at(ambiance_index_).biome, seed);
        log::info("world: curvature {:.0f} m down 1 km past {:.0f} m ahead of the plane{}",
                  ambiance.curvature, ambiance.curvature_start,
                  options_.curve ? " (--curve=)" : "");
    }

    [[nodiscard]] static std::string text_of(const platform::FileData& data) {
        std::string text(data.size(), '\0');
        std::memcpy(text.data(), data.data(), data.size());
        return text;
    }

    void fail_data(std::string_view message) {
        data_failed_ = true;
        log::error("world: {}", message);
        loading_screen_.show_error(message);
    }

    // The game starts once the catalog (the collisions need its shapes,
    // C06) and the world's segments are in.
    void start_game() {
        if (data_failed_ || game_ || !segments_ || !ambiances_ready_ ||
            library_.startup_state() != assets::LoadState::Ready) {
            return;
        }
        const assets::Catalog* const catalog = library_.catalog();
        if (catalog == nullptr) {
            return;
        }
        for (usize i = 0; i < biomes_.size(); ++i) {
            auto layout = view::biome_layout(biomes_.at(i), *segments_, *catalog);
            if (!layout) {
                fail_data(layout.error().message);
                return;
            }
            world_settings_.biomes.at(i) = std::move(*layout);
        }
        shapes_ = view::collision_shapes(*catalog, view::kPlaneModel);
        if (!shapes_) {
            return; // logged; the game cannot be played without them
        }
        world_.emplace(*segments_, shapes_->table, flight_settings_, world_settings_);
        progress_.prepare(*world_); // the types met before: never presented again (C14)
        game_.emplace(seed_, flight_settings_, *world_,
                      sim::CollisionSettings{.plane_box = shapes_->plane_box}, rules_settings(),
                      options_.start_km * 1000.0, options_.start_time);
        if (!options_.screenshot.empty()) {
            // Nobody will press a key: the game starts by itself.
            static_cast<void>(game_->push({.command = sim::Command::Action, .time = 0.0}));
        }
    }

    void apply_shop_orders() {
        // The shop's purchases and choices (C15), into the save.
        const app::ShopOrders orders = flow_.take_shop();
        if (orders.craft) {
            shop_.choose(*orders.craft);
        }
        if (orders.buy) {
            shop_.buy(*orders.buy);
        }
        if (orders.upgrade) {
            shop_.upgrade(orders.upgrade->power_up, orders.upgrade->target);
        }
        if (orders.buy_carpet) {
            shop_.buy_carpet();
        }
        if (orders.wear) {
            shop_.wear(*orders.wear);
        }
    }

    void launch_game(rules::Game& game) {
        const auto launch = flow_.take_launch();
        if (launch) {
            game.set_power_up_levels(shop_.levels());
        }
        missions_.launch(launch, game); // the challenge's world (C31)
        // A challenge also consumes the first departure, but always keeps
        // the common course. Automated flights must run unassisted.
        if (launch && world_ && unfair_option(options_).empty() && progress_.first_departure() &&
            *launch == app::Launch::Start) {
            flow_.start_tutorial(*world_, options_.touch_primary);
        }
    }

    // The rules, with the options' (--invincible, --bonus=).
    [[nodiscard]] rules::RulesSettings rules_settings() const noexcept {
        rules::RulesSettings settings{.invincible = options_.invincible};
        settings.power_ups.start  = options_.bonus;
        settings.power_ups.levels = shop_.levels();
        return settings;
    }

    // `--bump-at=` (C10): a bump at each of its times of flight, in every
    // game.
    void scheduled_bump(rules::Game& game) noexcept {
        if (options_.bump_at.empty()) {
            return;
        }
        const rules::GameState& state = game.state();
        if (state.game != bump_game_) {
            bump_game_ = state.game;
            next_bump_ = 0;
        }
        if (next_bump_ < options_.bump_at.size() && state.phase == rules::Phase::Flying &&
            game.simulation().current().play_time >= options_.bump_at.at(next_bump_)) {
            ++next_bump_;
            game.bump_now();
        }
    }

    // `--crash-at=` (C18): a crash at its time of flight, in every game.
    void scheduled_crash(rules::Game& game) noexcept {
        if (!options_.crash_at) {
            return;
        }
        const rules::GameState& state = game.state();
        if (state.game != crash_game_) {
            crash_game_    = state.game;
            crash_ordered_ = false;
        }
        if (!crash_ordered_ && state.phase == rules::Phase::Flying &&
            game.simulation().current().play_time >= *options_.crash_at) {
            crash_ordered_ = true;
            game.crash_now();
        }
    }

    // `--moves=` (C18): each move at its time of flight, in every game.
    // `--moves=updown` (C20 T2): up, down, up… every move_cycle seconds.
    void scheduled_moves(rules::Game& game) noexcept {
        if (options_.moves.empty() && options_.move_cycle <= 0.0) {
            return;
        }
        const rules::GameState& state = game.state();
        if (state.game != moves_game_) {
            moves_game_ = state.game;
            next_move_  = 0;
        }
        if (options_.move_cycle > 0.0) {
            const Seconds played = game.simulation().current().play_time;
            if (state.phase == rules::Phase::Flying &&
                played >= static_cast<f64>(next_move_ + 1) * options_.move_cycle) {
                static_cast<void>(game.push({
                    .command = next_move_ % 2 == 0 ? sim::Command::Up : sim::Command::Down,
                    .time    = game.simulation().current().time,
                }));
                ++next_move_;
            }
            return;
        }
        if (next_move_ < options_.moves.size() && state.phase == rules::Phase::Flying &&
            game.simulation().current().play_time >= options_.moves.at(next_move_).second) {
            static_cast<void>(game.push({
                .command = options_.moves.at(next_move_).first,
                .time    = game.simulation().current().time,
            }));
            ++next_move_;
        }
    }

    // The fighter jets' chase (C10) for the view: its stage, and how far
    // their arrival or their leaving has played out.
    [[nodiscard]] static std::optional<view::EscortFrame>
    escort_frame(const rules::Game& game, anim::StateBlend blend) noexcept {
        const rules::GameState&     state    = game.state();
        const rules::GameState&     previous = game.previous();
        const rules::RulesSettings& settings = game.settings();
        const Seconds               played   = previous.chase == state.chase
                                                   ? blend(previous.chase_time, state.chase_time)
                                                   : state.chase_time;
        switch (state.chase) {
        case rules::Chase::Absent: return std::nullopt;
        case rules::Chase::Arriving:
            return view::EscortFrame{
                .stage    = view::EscortStage::Arriving,
                .progress = static_cast<f32>(played / settings.chase_arrival),
            };
        case rules::Chase::Present: return view::EscortFrame{.stage = view::EscortStage::Present};
        case rules::Chase::Leaving:
            return view::EscortFrame{
                .stage    = view::EscortStage::Leaving,
                .progress = static_cast<f32>(played / settings.chase_leave),
            };
        case rules::Chase::Capture:
            return view::EscortFrame{
                .stage    = view::EscortStage::Capture,
                .progress = static_cast<f32>(played / settings.crash_time),
            };
        }
        return std::nullopt;
    }

    // How long the game has been over, for the view's animations (C10).
    [[nodiscard]] static Seconds ended_time(const rules::Game& game,
                                            anim::StateBlend   blend) noexcept {
        const rules::GameState& state    = game.state();
        const rules::GameState& previous = game.previous();
        if (state.phase != rules::Phase::Crashing && state.phase != rules::Phase::Over) {
            return 0.0;
        }
        // Over starts once crash_time has played: its time follows on.
        const auto since = [&](const rules::GameState& at) {
            return at.phase == rules::Phase::Over ? game.settings().crash_time + at.phase_time
                                                  : at.phase_time;
        };
        const bool ended_before =
            previous.phase == rules::Phase::Crashing || previous.phase == rules::Phase::Over;
        return ended_before ? blend(since(previous), since(state)) : since(state);
    }

    // How far the take-off has played out (C13 T3), blended: 0 while the
    // plane waits on its runway; none once it flies, or without a take-off.
    [[nodiscard]] static std::optional<Seconds> takeoff_time(const rules::Game& game,
                                                             anim::StateBlend   blend) noexcept {
        const rules::GameState& state    = game.state();
        const rules::GameState& previous = game.previous();
        if (game.settings().takeoff_time <= 0.0) {
            return std::nullopt;
        }
        switch (state.phase) {
        case rules::Phase::Ready: return 0.0;
        case rules::Phase::TakingOff:
            return blend(previous.phase == rules::Phase::TakingOff ? previous.phase_time : 0.0,
                         state.phase_time);
        default: return std::nullopt;
        }
    }

    // The crash animation's progress for the view.
    [[nodiscard]] static std::optional<f32> crash_progress(const rules::Game& game,
                                                           anim::StateBlend   blend) noexcept {
        const rules::GameState& state    = game.state();
        const rules::GameState& previous = game.previous();
        if (state.phase == rules::Phase::Over) {
            return 1.0f;
        }
        if (state.phase != rules::Phase::Crashing) {
            return std::nullopt;
        }
        const Seconds played = previous.phase == rules::Phase::Crashing
                                   ? blend(previous.phase_time, state.phase_time)
                                   : state.phase_time;
        return static_cast<f32>(played / game.settings().crash_time);
    }

    // Startup loading: progress on the browser's loading screen (logged
    // natively by the library), which closes once the essentials are in.
    // The other models then stream in the background (logged as they come).
    // Sound (C17): the output, the mixer, the sounds and their link to the
    // game. Without a sound card (or with --mute) the mixer still exists,
    // silent, and nothing is loaded: app::GameSound then does nothing. The
    // game never waits for its sounds.
    void start_audio() {
        if (options_.mute) {
            log::info("sound: off (--mute)");
        } else if (audio_output_.open({
                       .buffer_frames = options_.audio_buffer,
                       .worklet       = options_.audio_worklet,
                   })) {
            audio::LiveMixer& mixer =
                mixer_.emplace(audio::MixerConfig{.output_rate = audio_output_.sample_rate()});
            audio_output_.connect(mixer);
            // The menus' music first: heard on the title, as soon as can be
            // (C17 decision 37).
            audio::SoundBankSettings bank{
                .first          = {asset_id("music.menu")},
                .fallback_music = asset_id("music.race"),
                .resident_music = {asset_id("music.menu"), asset_id("music.jet-chase")}};
            if (options_.engine <= 0.0f) {
                bank.skip.push_back(asset_id("loop.engine")); // removed (C17 decision 27)
            } else {
                log::info("sound: the plane's engine at {:.2f} (--engine=)", options_.engine);
            }
            sounds_.emplace(files_, mixer, std::move(bank));
            // The settings' volumes as the interface starts with them (as
            // the save kept them, C14): at 0, not even the first frame is heard.
            const view::SettingsValues values = interface_.settings();
            sound_.emplace(mixer, app::GameSoundSettings{
                                      .engine        = options_.engine,
                                      .music         = options_.music.value_or(-1.0f),
                                      .music_level   = values.music,
                                      .effects_level = values.effects,
                                  });
            if (options_.music) {
                log::info("sound: the music at {:.2f} (--music=)", *options_.music);
            }
            return;
        }
        mixer_.emplace();
    }

    // Once a frame, after the steps: the sounds that arrived, what the
    // screens and the game sound like now, then the frame's orders to the
    // audio thread (C20 T6).
    void play_sound() {
        const u32  presses = flow_.take_presses();
        const bool trial   = interface_.take_trial(); // never heard late
        // The celebrations' sounds the screens asked for last frame (C37).
        const std::span<const view::Cue> cues = interface_.take_cues();
        if (!sounds_ || !sound_ || !mixer_) {
            return;
        }
        const auto selected = sounds_->keep_music(race_music_, next_music_);
        sounds_->update();
        if (!sound_->attached()) {
            if (const audio::SoundCatalog* catalog = sounds_->catalog()) {
                sound_->attach(*catalog);
            }
        }
        // The settings' volumes, changed this frame or not (C32), then the
        // effects' trial at its new level.
        const view::SettingsValues values = interface_.settings();
        if (const auto* catalog = sounds_->catalog()) {
            sound_->select_race_music(*catalog, selected);
        }
        sound_->set_music_level(values.music);
        sound_->set_effects_level(values.effects);
        if (trial) {
            sound_->play_trial();
        }
        if (game_) {
            sound_->update(app::sound_scene(flow_.flow(), *game_, presses, cues));
        }
        mixer_->send();
    }

    void load_assets(Seconds now) {
        files_.update();
        if (!ambiances_ready_) {
            return;
        }
        if (!world_) {
            library_.keep_biomes(biomes_.at(world_settings_.starting_biome(seed_)).models);
        }
        library_.update(now);
        switch (library_.startup_state()) {
        case assets::LoadState::Ready:
            if (!catalog_logged_) {
                catalog_logged_ = true;
                library_.log_catalog();
            }
            if (!data_failed_) {
                loading_screen_.hide();
            }
            break;
        case assets::LoadState::Failed: loading_screen_.show_error(library_.error().message); break;
        default: loading_screen_.show_progress(library_.startup_progress()); break;
        }
    }

    Options              options_;
    u64                  seed_; // the first game's world
    sim::FlightSettings  flight_settings_;
    world::WorldSettings world_settings_;
    // The world (C07) and what it is made of, before the game, which flies
    // over it.
    std::optional<platform::FileRequest> segments_request_;
    std::optional<platform::FileRequest> difficulty_request_;
    std::optional<world::SegmentLibrary> segments_;
    // The biome and its ambiances (C16), the one of this game.
    std::optional<platform::FileRequest> biome_request_;
    std::vector<std::string>             biome_names_;
    std::vector<world::Biome>            biomes_;
    std::vector<usize>                   ambiance_offsets_;
    std::vector<usize>                   ambiance_owners_;
    std::vector<std::string>             ambiance_names_; // to load: the biome's, or the forced one
    std::vector<world::Ambiance>         ambiances_;
    bool                                 ambiances_ready_ = false;
    std::optional<u64>                   dressed_seed_; // the game its ambiance was drawn for
    usize                                ambiance_index_ = 0;
    u32                                  page_color_     = 0xFFFFFFFFu; // none sent yet
    bool                                 data_failed_    = false;
    std::optional<view::CollisionShapes> shapes_;
    std::optional<world::World>          world_;
    std::optional<rules::Game>           game_; // once the catalog and the segments are in
    FixedStepClock                       clock_;
    sim::CommandClock                    command_clock_;
    // The screens and the controls (C13), the interface that shows them.
    app::GameFlow  flow_{{}};
    ui::FontLoader font_loader_{std::format("fonts/{}.json", view::kUiStyle.font)};
    app::Interface interface_; // its screens once the font is in
    InputLog       input_log_;
    // The debug tools (C19).
    input::MultiTap               multi_tap_;
    input::TouchTiming            touch_timing_;
    std::array<view::TextLine, 3> touch_lines_{};
    std::array<view::TextLine, 4> progress_lines_{}; // C09, C16 and C11, with --debug
    std::array<f64, 2>            page_worst_{};     // this window's and the previous one's
    Seconds                       page_window_start_ = 0.0;
    view::TextLine                sound_line_;
    std::array<SoundWorst, 2>     sound_worst_{}; // as page_worst_
    u64                           sound_late_         = 0;
    Seconds                       sound_window_start_ = 0.0;
    u64                           frames_     = 0; // drawn so far: a frozen screen shows a jump
    bool                          perf_shown_ = options_.perf;
    TimeControl                   time_;
    view::DebugLayers             layers_           = options_.draw; // the debug drawings on
    bool                          screenshot_taken_ = false;
    u32                           bump_game_        = 0; // --bump-at= (C10): the game, its next
    usize                         next_bump_        = 0;
    u32                           crash_game_       = 0;     // --crash-at= (C18): the game, and
    bool                          crash_ordered_    = false; // whether its crash was ordered
    u32                           moves_game_       = 0;     // --moves= (C18): the game, its
    usize                         next_move_        = 0;     // next move
    std::optional<Seconds>        last_frame_start_;
    // The performance report (C20 T2): the recording, with --perf only; the
    // last game's report, on screen until the next game; the loading time.
    std::optional<view::PerfRecording> perf_recording_;
    std::optional<view::PerfLines>     perf_report_;
    view::TextLine                     perf_status_;
    u32                                fingers_ = 0; // on the screen
    // The quality profile (C20 T3, C32): the launch option, the settings'
    // choice, or the device's with its drops.
    view::QualityPolicy    quality_{options_.device_quality, options_.quality};
    bool                   touched_ = false; // touch events this frame
    std::optional<Seconds> title_time_;

    // The device's storage (C30): the save's documents live there.
    std::unique_ptr<platform::Storage> storage_ = platform::open_storage(options_.storage);
    save::Saves                        saves_{*storage_, random_seed()};
    app::GameAccount                   account_{*storage_};
    // The player's progression (C14): games recorded, settings kept.
    app::GameProgress progress_{saves_};
    app::GameShop     shop_{saves_}; // the liveries (C15)
    // The missions and the daily challenge (C31), its day --day='s if given.
    app::GameMissions missions_{saves_, options_.day};

    platform::FileLoader    files_;
    assets::Library         library_{files_};
    platform::LoadingScreen loading_screen_;
    // Sound (C17, C20 T6): the bank hands its clips to the mixer, the game's
    // sound gives it its orders, the output's thread mixes. The mixer is
    // declared first: the output, destroyed before it, stops its thread
    // before the mixer goes.
    std::optional<audio::LiveMixer> mixer_;
    AssetId                         next_music_ = asset_id("music.race");
    AssetId                         race_music_ = asset_id("music.race");
    audio::Output                   audio_output_;
    std::optional<audio::SoundBank> sounds_;
    std::optional<app::GameSound>   sound_;
    bool                            catalog_logged_ = false;

    std::optional<Graphics> graphics_;
};

// The data the distribution builds carry inside (C36), in the log.
[[nodiscard]] std::string describe_embedded_data() {
    const platform::EmbeddedSize size      = platform::embedded_size(platform::embedded_files());
    constexpr f64                kMegabyte = 1024.0 * 1024.0;
    return size.files == 0 ? std::string("read from disk")
                           : std::format("inside the program, {} files, {:.1f} MB", size.files,
                                         static_cast<f64>(size.bytes) / kMegabyte);
}

// --version (C36): the version, then two of the game's files read as the
// game reads them (the catalog, the changelog beside assets/), without a
// window. 1 if one cannot be read: the program would not start.
[[nodiscard]] int print_version() {
    std::string text =
        std::format("Grégoire2Tours {}\ndata: {}\n",
                    kVersion.empty() ? "(no version tag)" : kVersion, describe_embedded_data());
    platform::FileLoader                      files;
    bool                                      read   = true;
    constexpr std::array<std::string_view, 2> kPaths = {"catalog.json", "../CHANGELOG.md"};
    for (const std::string_view path : kPaths) {
        const std::optional<platform::FileRequest> request = files.request(path);
        G2T_ASSERT(request.has_value(), "a new loader takes requests");
        files.update();
        const auto result = files.take(*request);
        if (result) {
            text += std::format("read: {} ({} bytes)\n", path, result->size());
        } else {
            text += std::format("read: {}\n", result.error().message());
            read = false;
        }
    }
    std::fwrite(text.data(), 1, text.size(), stdout);
    return read ? 0 : 1;
}

} // namespace

int g2t_main(int argc, char* argv[]) {
    Options options = parse_options({argv, static_cast<usize>(argc)});
    if (options.version) {
        return print_version();
    }
#ifdef G2T_DISTRIBUTION
    // Opened from the Finder, the Explorer or a desktop launcher, nobody sees
    // the log: it goes beside the save (C36).
    (void)platform::send_log_to_file_without_terminal(
        options.storage.folder.empty() ? platform::default_data_folder() : options.storage.folder);
#endif
    log::info("app: Grégoire2Tours {}", kVersion.empty() ? "(no version tag)" : kVersion);
    log::info("app: data {}", describe_embedded_data());
    const platform::DeviceReading device = platform::read_device();
    options.touch_primary                = device.touch_primary;
    options.device_quality =
        view::choose_quality({.cores = device.cores, .memory_gb = device.memory_gb});
    log::info("graphics: {} cores, {:.0f} GB of memory (0: unknown)", device.cores,
              device.memory_gb);
    // Static: in the browser and on Android this returns before the first frame.
    static App             app{options};
    platform::WindowConfig window;
    // The quality as the save and the options decide it (App::quality()).
    window.max_pixel_ratio = view::quality_profile(app.quality()).max_pixel_ratio;
    if (options.window) {
        window.width  = options.window->first;
        window.height = options.window->second;
    }
    return platform::run(window, app);
}

#ifndef __ANDROID__
int main(int argc, char* argv[]) {
    return g2t_main(argc, argv);
}
#endif

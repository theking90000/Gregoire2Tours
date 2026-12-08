// Entry point: assembles the modules and runs the frame loop. Nothing else.

#include <g2t/assets/library.hpp>
#include <g2t/core/fixed_step.hpp>
#include <g2t/core/log.hpp>
#include <g2t/gfx/device.hpp>
#include <g2t/input/event.hpp>
#include <g2t/platform/app.hpp>
#include <g2t/platform/display.hpp>
#include <g2t/platform/file.hpp>
#include <g2t/platform/loading_screen.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/sim/controls.hpp>
#include <g2t/sim/simulation.hpp>
#include <g2t/view/collision_shapes.hpp>
#include <g2t/view/scene_view.hpp>
#include <g2t/world/segment.hpp>
#include <g2t/world/world.hpp>

#include <algorithm>
#include <charconv>
#include <cstring>
#include <memory>
#include <optional>
#include <random>
#include <span>
#include <string>
#include <string_view>
#include <utility>

namespace {

using namespace g2t;

// The world's segments (C07), written by `just segments`.
constexpr std::string_view kSegmentsPath = "world/segments.json";

// Set to true to log every raw input event (hover moves aside, they would
// flood the log) and every command, natively and in the browser console:
// the way to check what a device really sends.
constexpr bool kLogInput = false;

// Launch options. Natively: `g2t --start-km=100 --invincible --seed=0x2a`
// (`just dev --start-km=100 --invincible --seed=0x2a`); in the browser,
// `?start_km=100&invincible&seed=0x2a` in the URL (web/src/main.ts passes
// them on).
struct Options {
    // Provisional (C01): where the flight starts, in kilometres, to see the
    // scene far from the world's origin (rendering precision, decision 7).
    f64 start_km = 0.0;
    // The plane goes through everything; contacts are logged (C06).
    bool invincible = false;
    // The first game's world (C07, decision 11): the same seed, the same
    // world. Without it, a random one, logged to play it again.
    std::optional<u64> seed;
};

// `argument`'s value after `prefix`, if it is a number in [low, high].
template <typename T>
[[nodiscard]] std::optional<T> parse_number(std::string_view argument, std::string_view prefix,
                                            T low, T high) noexcept {
    const std::string_view value = argument.substr(prefix.size());
    T                      number{};
    const char* const      last = std::to_address(value.end());
    const auto [end, error]     = std::from_chars(std::to_address(value.begin()), last, number);
    if (error != std::errc{} || end != last || !(number >= low) || number > high) {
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

[[nodiscard]] Options parse_options(std::span<char* const> arguments) noexcept {
    constexpr std::string_view kStartKm = "--start-km=";
    constexpr std::string_view kSeed    = "--seed=";
    constexpr f64              kMaxKm   = 100'000.0; // well past any real flight
    Options                    options;
    // The first argument is the program.
    for (const std::string_view argument :
         arguments.subspan(std::min<usize>(1, arguments.size()))) {
        if (argument == "--invincible") {
            options.invincible = true;
        } else if (argument.starts_with(kSeed)) {
            options.seed = parse_seed(argument, kSeed);
            if (!options.seed) {
                log::warning("options: ignored {} (a whole number, or hexadecimal: 0x…)", argument);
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
        if (options.invincible) {
            log::info("rules: invincible, contacts are only logged");
        }
        // Natively, G2T_NETWORK_LATENCY_MS / G2T_NETWORK_KBPS make files
        // arrive like slow downloads: the way to watch the loading.
        const platform::SimulatedNetwork network = platform::simulated_network_from_environment();
        if (network.is_active()) {
            log::info("files: simulated network, {:.0f} ms per file, {:.0f} KB/s",
                      network.latency * 1000.0, network.bytes_per_second / 1024.0);
            files_.simulate_network(network);
        }
    }

    void init() override { graphics_.emplace(); }

    void frame(Seconds frame_time, Seconds now, const input::EventQueue& events) override {
        input_log_.write(events);
        load_assets(now);
        load_segments();
        start_game();

        // Where the game virtually is before and after this frame: the
        // frame's input events are spread over that span. Before the game
        // exists (loading), they are dropped.
        const Seconds game_time = game_ ? game_->state().time : 0.0;
        const Seconds sim_begin = game_time + clock_.accumulated();
        const u32     steps     = clock_.advance(frame_time);
        const Seconds sim_end =
            game_time + static_cast<Seconds>(steps) * clock_.step() + clock_.accumulated();
        command_clock_.begin_frame(now, sim_begin, sim_end);

        for (const input::Event& event : events) {
            if (const auto command = controls_.feed(event); command && game_) {
                const Seconds time = command_clock_.to_sim_time(event.time);
                if constexpr (kLogInput) {
                    log::info("command {:.3f} {} (game {:.3f})", event.time, sim::name(*command),
                              time);
                }
                if (!game_->push({.command = *command, .time = time})) {
                    log::warning("input: too many pending commands, {} dropped",
                                 sim::name(*command));
                }
            }
        }

        if (game_) {
            for (u32 i = 0; i < steps; ++i) {
                game_->step(clock_.step());
            }
        }

        if (!graphics_) {
            return; // the platform never calls frame() before init()
        }
        auto& [device, scene] = *graphics_;
        scene.update(library_); // before the pass: models that arrived go to the GPU
        device.begin_frame(scene.clear_color());
        // The first screen waits for the essential assets.
        if (game_ && world_) {
            const rules::Game&     game = *game_;
            const anim::StateBlend blend{game.blend_alpha(clock_.alpha())};
            scene.render(game.simulation(), blend, *world_,
                         {
                             .aspect     = platform::aspect_ratio(),
                             .safe       = platform::safe_rect(),
                             .frame_time = frame_time,
                             .now        = now,
                             .crash      = crash_progress(game, anim::StateBlend{clock_.alpha()}),
                         });
        }
        device.end_frame();
    }

    void shutdown() override { graphics_.reset(); }

private:
    // The world's segments (C07): read once, at startup, like the catalog.
    // The game cannot be played without them.
    void load_segments() {
        if (segments_ || segments_failed_) {
            return;
        }
        if (!segments_request_) {
            segments_request_ = files_.request(kSegmentsPath);
            return;
        }
        if (files_.status(*segments_request_) == platform::FileStatus::Pending) {
            return;
        }
        auto data         = files_.take(*segments_request_);
        segments_request_ = std::nullopt;
        if (!data) {
            fail_segments(data.error().message());
            return;
        }
        std::string json(data->size(), '\0');
        std::memcpy(json.data(), data->data(), data->size());
        auto library = world::SegmentLibrary::parse(json, kSegmentsPath, flight_settings_);
        if (!library) {
            fail_segments(library.error().message);
            return;
        }
        log::info("world: {} segments", library->size());
        segments_.emplace(std::move(*library));
    }

    void fail_segments(std::string_view message) {
        segments_failed_ = true;
        log::error("world: {}", message);
        loading_screen_.show_error(message);
    }

    // The game starts once the catalog (the collisions need its shapes,
    // C06) and the world's segments are in.
    void start_game() {
        if (game_ || !segments_ || library_.startup_state() != assets::LoadState::Ready) {
            return;
        }
        const assets::Catalog* const catalog = library_.catalog();
        if (catalog == nullptr) {
            return;
        }
        shapes_ = view::collision_shapes(*catalog, view::kPlaneModel);
        if (!shapes_) {
            return; // logged; the game cannot be played without them
        }
        world_.emplace(*segments_, shapes_->table, flight_settings_);
        game_.emplace(seed_, flight_settings_, *world_,
                      sim::CollisionSettings{.plane_box = shapes_->plane_box},
                      rules::RulesSettings{.invincible = options_.invincible},
                      options_.start_km * 1000.0);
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
    void load_assets(Seconds now) {
        files_.update();
        library_.update(now);
        switch (library_.startup_state()) {
        case assets::LoadState::Ready:
            if (!catalog_logged_) {
                catalog_logged_ = true;
                library_.log_catalog();
            }
            if (!segments_failed_) {
                loading_screen_.hide();
            }
            break;
        case assets::LoadState::Failed: loading_screen_.show_error(library_.error().message); break;
        default: loading_screen_.show_progress(library_.startup_progress()); break;
        }
    }

    Options             options_;
    u64                 seed_; // the first game's world
    sim::FlightSettings flight_settings_;
    // The world (C07) and what it is made of, before the game, which flies
    // over it.
    std::optional<platform::FileRequest> segments_request_;
    std::optional<world::SegmentLibrary> segments_;
    bool                                 segments_failed_ = false;
    std::optional<view::CollisionShapes> shapes_;
    std::optional<world::World>          world_;
    std::optional<rules::Game>           game_; // once the catalog and the segments are in
    FixedStepClock                       clock_;
    sim::CommandClock                    command_clock_;
    sim::Controls                        controls_;
    InputLog                             input_log_;

    platform::FileLoader    files_;
    assets::Library         library_{files_};
    platform::LoadingScreen loading_screen_;
    bool                    catalog_logged_ = false;

    // Graphics objects need the window, which exists only from init() on.
    // Member order matters: the device outlives every GPU resource.
    struct Graphics {
        Graphics() : scene{device} {}

        gfx::Device     device;
        view::SceneView scene;
    };
    std::optional<Graphics> graphics_;
};

} // namespace

int main(int argc, char* argv[]) {
    const Options options = parse_options({argv, static_cast<usize>(argc)});
    // Static: in the browser main() returns before the first frame.
    static App app{options};
    return platform::run({}, app);
}

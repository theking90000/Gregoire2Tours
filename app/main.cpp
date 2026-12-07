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
#include <g2t/sim/controls.hpp>
#include <g2t/sim/demo_scenery.hpp>
#include <g2t/sim/simulation.hpp>
#include <g2t/view/scene_view.hpp>

#include <algorithm>
#include <charconv>
#include <memory>
#include <optional>
#include <span>
#include <string_view>

namespace {

using namespace g2t;

constexpr u64 kSeed = 0x6772'6567'3274'6f75; // "greg2tou"

// Set to true to log every raw input event (hover moves aside, they would
// flood the log) and every command, natively and in the browser console:
// the way to check what a device really sends.
constexpr bool kLogInput = false;

// Launch options. Natively: `g2t --start-km=100 --lanes=46`
// (`just dev --start-km=100 --lanes=46`); in the browser,
// `?start_km=100&lanes=46` in the URL (web/src/main.ts passes them on).
struct Options {
    // Provisional (C01): where the flight starts, in kilometres, to see the
    // scene far from the world's origin (rendering precision, decision 7).
    f64 start_km = 0.0;
    // Provisional (C05, decision 9): the distance between two lanes, in
    // metres, to try other widths in game before writing the chosen one in
    // lanes.mjs and lanes.hpp. The game's default is 46 (chosen at C05's
    // first pause), before lanes.hpp (56) follows in C05 T3.
    std::optional<f32> lane_spacing;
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

[[nodiscard]] Options parse_options(std::span<char* const> arguments) noexcept {
    constexpr std::string_view kStartKm = "--start-km=";
    constexpr f64              kMaxKm   = 100'000.0; // well past any real flight
    constexpr std::string_view kLanes   = "--lanes=";
    // Narrower, the wings (about 46 m) overlap the next lanes; wider, the
    // grid no longer fits a phone.
    constexpr f32 kMinLane = 30.0f;
    constexpr f32 kMaxLane = 80.0f;

    Options options;
    // The first argument is the program.
    for (const std::string_view argument :
         arguments.subspan(std::min<usize>(1, arguments.size()))) {
        if (argument.starts_with(kStartKm)) {
            if (const auto km = parse_number(argument, kStartKm, 0.0, kMaxKm)) {
                options.start_km = *km;
            } else {
                log::warning("options: ignored {} (kilometres, 0 to {:.0f})", argument, kMaxKm);
            }
        } else if (argument.starts_with(kLanes)) {
            if (const auto metres = parse_number(argument, kLanes, kMinLane, kMaxLane)) {
                options.lane_spacing = *metres;
            } else {
                log::warning("options: ignored {} (metres between lanes, {:.0f} to {:.0f})",
                             argument, kMinLane, kMaxLane);
            }
        } else {
            log::warning("options: unknown {}", argument);
        }
    }
    return options;
}

[[nodiscard]] sim::FlightSettings flight_settings(const Options& options) noexcept {
    sim::FlightSettings settings;
    if (options.lane_spacing) {
        settings.lanes.lane_spacing = *options.lane_spacing;
    }
    return settings;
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

class Game final : public platform::Application {
public:
    explicit Game(const Options& options)
        : simulation_{kSeed, flight_settings(options), options.start_km * 1000.0, ground_} {
        if (options.start_km > 0.0) {
            log::info("flight: starts at {:.3f} km", options.start_km);
        }
        if (options.lane_spacing) {
            log::info("flight: lanes {:.0f} m apart (default {:.0f})", *options.lane_spacing,
                      sim::FlightSettings{}.lanes.lane_spacing);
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

    void init() override { graphics_.emplace(simulation_.settings().lanes); }

    void frame(Seconds frame_time, Seconds now, const input::EventQueue& events) override {
        // Where the simulation virtually is before and after this frame: the
        // frame's input events are spread over that span.
        const Seconds sim_begin = simulation_.current().time + clock_.accumulated();
        const u32     steps     = clock_.advance(frame_time);
        const Seconds sim_end = simulation_.current().time +
                                static_cast<Seconds>(steps) * clock_.step() + clock_.accumulated();
        command_clock_.begin_frame(now, sim_begin, sim_end);

        input_log_.write(events);
        load_assets(now);
        for (const input::Event& event : events) {
            if (const auto command = controls_.feed(event)) {
                const Seconds time = command_clock_.to_sim_time(event.time);
                if constexpr (kLogInput) {
                    log::info("command {:.3f} {} (sim {:.3f})", event.time, sim::name(*command),
                              time);
                }
                if (!simulation_.push({.command = *command, .time = time})) {
                    log::warning("input: too many pending commands, {} dropped",
                                 sim::name(*command));
                }
            }
        }

        for (u32 i = 0; i < steps; ++i) {
            simulation_.step(clock_.step());
        }

        if (!graphics_) {
            return; // the platform never calls frame() before init()
        }
        auto& [device, scene] = *graphics_;
        scene.update(library_); // before the pass: models that arrived go to the GPU
        device.begin_frame(scene.clear_color());
        // The first screen waits for the essential assets.
        if (library_.startup_state() == assets::LoadState::Ready) {
            scene.render(simulation_, anim::StateBlend{clock_.alpha()},
                         {
                             .aspect     = platform::aspect_ratio(),
                             .safe       = platform::safe_rect(),
                             .frame_time = frame_time,
                             .now        = now,
                         });
        }
        device.end_frame();
    }

    void shutdown() override { graphics_.reset(); }

private:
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
            loading_screen_.hide();
            break;
        case assets::LoadState::Failed: loading_screen_.show_error(library_.error().message); break;
        default: loading_screen_.show_progress(library_.startup_progress()); break;
        }
    }

    // Provisional (C05): the street and the test ramps, until the world (C07).
    // Before the simulation, which rides on it.
    sim::DemoGround   ground_;
    sim::Simulation   simulation_;
    FixedStepClock    clock_;
    sim::CommandClock command_clock_;
    sim::Controls     controls_;
    InputLog          input_log_;

    platform::FileLoader    files_;
    assets::Library         library_{files_};
    platform::LoadingScreen loading_screen_;
    bool                    catalog_logged_ = false;

    // Graphics objects need the window, which exists only from init() on.
    // Member order matters: the device outlives every GPU resource.
    struct Graphics {
        explicit Graphics(const sim::Lanes& lanes) : scene{device, lanes} {}

        gfx::Device     device;
        view::SceneView scene;
    };
    std::optional<Graphics> graphics_;
};

} // namespace

int main(int argc, char* argv[]) {
    const Options options = parse_options({argv, static_cast<usize>(argc)});
    // Static: in the browser main() returns before the first frame.
    static Game game{options};
    return platform::run({}, game);
}

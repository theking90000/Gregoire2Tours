// Entry point: assembles the modules and runs the frame loop. Nothing else.

#include <g2t/core/fixed_step.hpp>
#include <g2t/core/log.hpp>
#include <g2t/gfx/device.hpp>
#include <g2t/input/event.hpp>
#include <g2t/platform/app.hpp>
#include <g2t/platform/display.hpp>
#include <g2t/platform/file.hpp>
#include <g2t/sim/controls.hpp>
#include <g2t/sim/simulation.hpp>
#include <g2t/view/animation_lab_view.hpp>

#include <array>
#include <optional>

namespace {

using namespace g2t;

constexpr u64        kSeed       = 0x6772'6567'3274'6f75; // "greg2tou"
constexpr gfx::Color kBackground = {0.07f, 0.08f, 0.11f, 1.0f};

// Set to true to log every raw input event (hover moves aside, they would
// flood the log) and every command, natively and in the browser console:
// the way to check what a device really sends.
constexpr bool kLogInput = false;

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

// Set to true to read a few files at startup and log the outcome, natively
// and in the browser console: the way to check file access on a device.
// Provisional: the real loading screen comes with the catalog (C02 T5).
constexpr bool kLogFiles = false;

class FileProbe {
public:
    void start() {
        if constexpr (!kLogFiles) {
            return;
        }
        log::info("files: reading from {}", loader_.root());
        for (usize i = 0; i < kPaths.size(); ++i) {
            requests_[i] = loader_.request(kPaths[i]);
        }
    }

    void update() noexcept {
        if constexpr (!kLogFiles) {
            return;
        }
        loader_.update();
        for (std::optional<platform::FileRequest>& request : requests_) {
            if (!request || loader_.status(*request) == platform::FileStatus::Pending) {
                continue;
            }
            const std::string path{loader_.path(*request)};
            const auto        result = loader_.take(*request);
            if (result) {
                log::info("files: {} read, {} bytes", path, result->size());
            } else {
                log::error("files: {}", result.error().message());
            }
            request.reset();
        }
    }

private:
    // One file that exists, one that does not.
    static constexpr std::array<std::string_view, 2> kPaths = {
        "models/plane.glb",
        "models/missing.glb",
    };

    platform::FileLoader                                            loader_;
    std::array<std::optional<platform::FileRequest>, kPaths.size()> requests_{};
};

class Game final : public platform::Application {
public:
    void init() override {
        graphics_.emplace();
        file_probe_.start();
    }

    void frame(Seconds frame_time, Seconds now, const input::EventQueue& events) override {
        // Where the simulation virtually is before and after this frame: the
        // frame's input events are spread over that span.
        const Seconds sim_begin = simulation_.current().time + clock_.accumulated();
        const u32     steps     = clock_.advance(frame_time);
        const Seconds sim_end = simulation_.current().time +
                                static_cast<Seconds>(steps) * clock_.step() + clock_.accumulated();
        command_clock_.begin_frame(now, sim_begin, sim_end);

        input_log_.write(events);
        file_probe_.update();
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
        auto& [device, view] = *graphics_;
        device.begin_frame(kBackground);
        view.render(simulation_, clock_.alpha(), platform::aspect_ratio(), platform::safe_rect(),
                    controls_.last_gesture(), now);
        device.end_frame();
    }

    void shutdown() override { graphics_.reset(); }

private:
    sim::Simulation   simulation_{kSeed};
    FixedStepClock    clock_;
    sim::CommandClock command_clock_;
    sim::Controls     controls_;
    InputLog          input_log_;
    FileProbe         file_probe_;

    // Graphics objects need the window, which exists only from init() on.
    // Member order matters: the device outlives every GPU resource.
    struct Graphics {
        gfx::Device            device;
        view::AnimationLabView view;
    };
    std::optional<Graphics> graphics_;
};

} // namespace

int main() {
    // Static: in the browser main() returns before the first frame.
    static Game game;
    return platform::run({}, game);
}

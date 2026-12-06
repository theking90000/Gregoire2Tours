// Entry point: assembles the modules and runs the frame loop. Nothing else.

#include <g2t/core/fixed_step.hpp>
#include <g2t/gfx/device.hpp>
#include <g2t/platform/app.hpp>
#include <g2t/sim/simulation.hpp>
#include <g2t/view/animation_lab_view.hpp>

#include <optional>

namespace {

using namespace g2t;

constexpr u64        kSeed       = 0x6772'6567'3274'6f75; // "greg2tou"
constexpr gfx::Color kBackground = {0.07f, 0.08f, 0.11f, 1.0f};

class Game final : public platform::Application {
public:
    void init() override { graphics_.emplace(); }

    void frame(Seconds frame_time) override {
        for (u32 steps = clock_.advance(frame_time); steps > 0; --steps) {
            simulation_.step(clock_.step());
        }

        if (!graphics_) {
            return; // the platform never calls frame() before init()
        }
        auto& [device, view] = *graphics_;
        device.begin_frame(kBackground);
        view.render(simulation_, clock_.alpha(), platform::aspect_ratio());
        device.end_frame();
    }

    void shutdown() override { graphics_.reset(); }

private:
    sim::Simulation simulation_{kSeed};
    FixedStepClock  clock_;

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

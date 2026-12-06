#include <g2t/core/assert.hpp>
#include <g2t/sim/simulation.hpp>

namespace g2t::sim {

Simulation::Simulation(u64 seed) : seed_(seed) {
    current_.lab = lab_.state();
    previous_    = current_;
}

void Simulation::step(Seconds dt) noexcept {
    G2T_ASSERT(dt > 0.0, "the simulation only moves forward");
    previous_ = current_;
    current_.tick += 1;
    current_.time += dt;
    lab_.step(static_cast<f32>(dt));
    current_.lab = lab_.state();
}

} // namespace g2t::sim

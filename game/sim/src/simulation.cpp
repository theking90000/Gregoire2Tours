#include <g2t/core/assert.hpp>
#include <g2t/sim/simulation.hpp>

namespace g2t::sim {

Simulation::Simulation(u64 seed) noexcept : seed_(seed) {
}

void Simulation::step(Seconds dt) noexcept {
    G2T_ASSERT(dt > 0.0, "the simulation only moves forward");
    previous_ = current_;
    current_.tick += 1;
    current_.time += dt;
}

} // namespace g2t::sim

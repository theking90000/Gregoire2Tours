#include <g2t/core/log.hpp>
#include <g2t/view/particles.hpp>

namespace g2t::view {

void Particles::finish() noexcept {
    if (stats_.dropped > worst_dropped_) {
        worst_dropped_ = stats_.dropped;
        log::warning("view: particle budget full ({} particles), {} not drawn", budget_,
                     stats_.dropped);
    }
}

} // namespace g2t::view

#pragma once

#include <g2t/core/types.hpp>

namespace g2t::testing {

// Heap allocations made so far by the whole test program. Compare it before
// and after a block of code to prove that the block does not allocate.
[[nodiscard]] usize allocation_count() noexcept;

} // namespace g2t::testing

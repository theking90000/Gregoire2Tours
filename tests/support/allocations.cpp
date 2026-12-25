#include <support/allocations.hpp>

#include <cstdlib>
#include <new>

// Replaces the global operator new to count allocations. Global and mutable
// state, which the engine forbids, but this hook is global by nature.
// NOLINTBEGIN(cppcoreguidelines-avoid-non-const-global-variables,cppcoreguidelines-no-malloc,cppcoreguidelines-owning-memory,readability-inconsistent-declaration-parameter-name)

namespace {
g2t::usize g_allocations = 0;
} // namespace

g2t::usize g2t::testing::allocation_count() noexcept {
    return g_allocations;
}

void* operator new(std::size_t size) {
    if (auto* memory = ::operator new(size, std::nothrow)) {
        return memory;
    }
    std::abort(); // no exceptions: out of memory is fatal
}

// libstdc++ uses the nothrow form for temporary buffers (stable_sort).
// Pair it with the same allocator as the ordinary delete below.
void* operator new(std::size_t size, const std::nothrow_t& /*tag*/) noexcept {
    ++g_allocations;
    return std::malloc(size > 0 ? size : 1);
}
void operator delete(void* memory, const std::nothrow_t& /*tag*/) noexcept {
    std::free(memory);
}

void operator delete(void* memory) noexcept {
    std::free(memory);
}
void operator delete(void* memory, std::size_t /*size*/) noexcept {
    std::free(memory);
}

// NOLINTEND(cppcoreguidelines-avoid-non-const-global-variables,cppcoreguidelines-no-malloc,cppcoreguidelines-owning-memory,readability-inconsistent-declaration-parameter-name)

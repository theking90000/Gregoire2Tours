#pragma once

#include <g2t/core/types.hpp>

namespace g2t {

// Deterministic randomness: the same seed gives the same numbers on every
// run and every platform (the world's generation, C07; each game's seed,
// C06). No global state: a seed goes in, numbers come out.

// A well-mixed 64-bit hash (splitmix64's finaliser): nearby inputs give
// unrelated outputs.
[[nodiscard]] constexpr u64 mix64(u64 x) noexcept {
    x += 0x9E37'79B9'7F4A'7C15ull;
    x = (x ^ (x >> 30u)) * 0xBF58'476D'1CE4'E5B9ull;
    x = (x ^ (x >> 27u)) * 0x94D0'49BB'1331'11EBull;
    return x ^ (x >> 31u);
}

// Two values mixed into one: a seed and a number (a block, a segment's
// rank, a purpose).
[[nodiscard]] constexpr u64 mix64(u64 seed, u64 value) noexcept {
    return mix64(seed ^ mix64(value));
}

// A small generator (splitmix64), for a sequence of choices from one seed.
//
//     Random random(mix64(seed, segment_rank));
//     const u32 pick = random.below(candidates);
//     const f32 jitter = random.unit();
class Random {
public:
    explicit constexpr Random(u64 seed) noexcept : state_(seed) {}

    [[nodiscard]] constexpr u64 next() noexcept {
        const u64 x = state_;
        state_ += 0x9E37'79B9'7F4A'7C15ull;
        return mix64(x);
    }

    // In [0, count); 0 when count is 0. The modulo's bias is negligible for
    // the small counts of a game.
    [[nodiscard]] constexpr u32 below(u32 count) noexcept {
        return count == 0 ? 0u : static_cast<u32>(next() % count);
    }

    // In [0, 1), with 24 bits: exact in f32.
    [[nodiscard]] constexpr f32 unit() noexcept {
        return static_cast<f32>(next() >> 40u) * (1.0f / 16'777'216.0f);
    }

private:
    u64 state_;
};

} // namespace g2t

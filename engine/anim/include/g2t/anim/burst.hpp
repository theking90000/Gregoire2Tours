#pragma once

#include <g2t/core/math.hpp>
#include <g2t/core/random.hpp>

#include <array>
#include <cmath>
#include <optional>

// A burst of sparks (C11's coin pop; later C18's crash, C25's power-ups):
// a few small pieces thrown out in a star from a point, slowing down and
// dying out. Nothing is simulated: where each spark is follows from the time
// since the burst and the burst's seed, so a burst needs no state but its
// instant, and the same burst looks the same at any frame rate.
//
//     const anim::BurstSettings sparks{.count = 8, .speed = 40.0f};
//     for (u32 i = 0; i < sparks.count; ++i) {
//         if (const auto spark = anim::burst_spark(sparks, seed, i, now - start)) {
//             draw(origin + spark->offset, spark->size);
//         }
//     }
//
// The sparks fly in the plane at right angles to `normal` (towards the
// camera, say: a flat star on screen), spread evenly with a little jitter.
namespace g2t::anim {

struct BurstSettings {
    u32  count    = 8;                  // sparks
    f32  speed    = 40.0f;              // m/s at the start
    f32  drag     = 9.0f;               // per second: how fast they slow down
    f32  lifetime = 0.35f;              // s, from the burst to the last one dying
    f32  size     = 1.0f;               // at the start; shrinks to nothing
    f32  jitter   = 0.35f;              // of the even angle step, and of the speed
    Vec3 normal   = {0.0f, 0.0f, 1.0f}; // the star's plane is at right angles
};

// A spark at an instant: where it is from the burst's origin, how big.
struct Spark {
    Vec3 offset;
    f32  size = 0.0f;
};

// How far a spark thrown at `speed` with `drag` has gone after `time`.
[[nodiscard]] inline f32 burst_distance(f32 speed, f32 drag, f32 time) noexcept {
    if (drag <= 0.0f) {
        return speed * time;
    }
    return speed * (1.0f - std::exp(-drag * time)) / drag;
}

// Spark `index` of a burst `since` seconds old; nullopt before the burst,
// past its life, or past the burst's count.
[[nodiscard]] inline std::optional<Spark> burst_spark(const BurstSettings& burst, u64 seed,
                                                      u32 index, f32 since) noexcept {
    if (index >= burst.count || since < 0.0f || since >= burst.lifetime) {
        return std::nullopt;
    }
    // Two numbers in [-1, 1) for this spark: its angle and its speed.
    const u64  hash = mix64(seed, index);
    const auto unit = [](u64 bits) { return (static_cast<f32>(bits & 0xFFFFu) / 32768.0f) - 1.0f; };
    const f32  step = kTau / static_cast<f32>(burst.count);
    const f32  angle = step * (static_cast<f32>(index) + 0.5f * burst.jitter * unit(hash));
    const f32  speed = burst.speed * (1.0f + 0.5f * burst.jitter * unit(hash >> 16u));
    // Two axes across the normal.
    const Vec3 normal = normalize(burst.normal);
    const Vec3 helper =
        std::fabs(normal.y) < 0.9f ? Vec3{0.0f, 1.0f, 0.0f} : Vec3{1.0f, 0.0f, 0.0f};
    const Vec3 across = normalize(cross(helper, normal));
    const Vec3 up     = cross(normal, across);
    const Vec3 way    = (across * std::cos(angle)) + (up * std::sin(angle));
    const f32  life   = since / burst.lifetime;
    return Spark{
        .offset = way * burst_distance(speed, burst.drag, since),
        .size   = burst.size * (1.0f - (life * life)),
    };
}

// The latest bursts, in fixed memory: a full ring forgets the oldest. For
// effects that have no instant of their own to read (a crash); the coins'
// pops read the rules' taken coins instead.
template <typename Where, usize Capacity>
class BurstRing {
public:
    struct Entry {
        Where   where{};
        Seconds start = 0.0;
        u64     seed  = 0;
    };

    void add(const Where& where, Seconds start, u64 seed) noexcept {
        entries_.at(next_ % Capacity) = {.where = where, .start = start, .seed = seed};
        ++next_;
    }

    void clear() noexcept { next_ = 0; }

    // The bursts still alive at `now` (younger than `lifetime`), oldest first.
    template <typename Visit>
    void for_each_alive(Seconds now, Seconds lifetime, const Visit& visit) const {
        const usize count = next_ < Capacity ? next_ : Capacity;
        for (usize i = next_ - count; i < next_; ++i) {
            const Entry& entry = entries_.at(i % Capacity);
            if (now >= entry.start && now - entry.start < lifetime) {
                visit(entry);
            }
        }
    }

    [[nodiscard]] usize size() const noexcept { return next_ < Capacity ? next_ : Capacity; }

private:
    std::array<Entry, Capacity> entries_{};
    usize                       next_ = 0; // ever added
};

} // namespace g2t::anim

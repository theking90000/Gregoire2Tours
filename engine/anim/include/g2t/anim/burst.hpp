#pragma once

#include <g2t/core/math.hpp>
#include <g2t/core/random.hpp>

#include <array>
#include <cmath>
#include <optional>

// A burst of particles (C11's coin pop, C18's crash, later C25's
// power-ups): a few small pieces thrown out from a point, slowing down,
// falling or rising, changing looks and dying out. Nothing is simulated:
// where each particle is follows from the time since the burst and the
// burst's seed, so a burst needs no state but its instant, and the same
// burst looks the same at any frame rate, paused or stepped frame by frame.
//
//     const anim::BurstSettings sparks{.count = 8, .speed = 40.0f};
//     for (u32 i = 0; i < sparks.count; ++i) {
//         if (const auto spark = anim::burst_spark(sparks, seed, i, now - start)) {
//             draw(meshes[spark->look], origin + spark->offset, spark->spin, spark->size);
//         }
//     }
//
// A Ring burst flies in the plane at right angles to `normal` (towards the
// camera, say: a flat star on screen), spread evenly with a little jitter; a
// Cone burst flies every way within `spread` of `normal` (pi: all around).
// Its pieces may be born one after the other (`emit`), live a little less
// long each (`life_jitter`), swell then shrink (`swell`, `birth`, `death`),
// tumble (`spin`), and change looks over their life (`stages`: one mesh
// each, as there is no colour per copy) or keep one drawn at random
// (`variants`); look = variant × stages + stage.
namespace g2t::anim {

enum class BurstShape : u8 {
    Ring, // a flat star across `normal`
    Cone, // every way within `spread` of `normal`
};

struct BurstSettings {
    u32  count    = 8;                  // particles
    f32  speed    = 40.0f;              // m/s at the start
    f32  drag     = 9.0f;               // per second: how fast they slow down
    f32  lifetime = 0.35f;              // s, of each particle
    f32  size     = 1.0f;               // at its biggest
    f32  jitter   = 0.35f;              // of the even angle step, and of the speed
    Vec3 normal   = {0.0f, 0.0f, 1.0f}; // the star's plane is at right angles; the cone's axis

    BurstShape shape  = BurstShape::Ring;
    f32        spread = kPi; // Cone: radians around `normal`
    // Pulls each particle (m/s², slowed by the drag like its speed):
    // downwards it falls, upwards it rises like smoke.
    Vec3 gravity{};
    f32  emit        = 0.0f; // s: born one after the other over this (0: all at once)
    f32  life_jitter = 0.0f; // of the lifetime: each lives up to this much less
    f32  start_out   = 0.0f; // m: each starts up to this far out along its way
    // Its size over its life, of `size`: `birth` at birth, growing to 1
    // over the first `swell` of its life, then to `death` (0: nothing).
    f32 swell = 0.0f;
    f32 birth = 1.0f;
    f32 death = 0.0f;
    f32 spin  = 0.0f; // turns per second at most, about an axis of its own

    u32 stages       = 1;    // looks over its life, in order
    f32 stage_jitter = 0.0f; // of a stage: when each particle changes looks
    u32 variants     = 1;    // looks drawn at random, one per particle
};

// A particle at an instant: where it is from the burst's origin, how big,
// how far through its life (0 to 1), its look and its tumble.
struct Spark {
    Vec3 offset;
    f32  size = 0.0f;
    f32  life = 0.0f;
    u32  look = 0;
    Quat spin{};
};

// The looks of a burst's particles: meshes to have (variants × stages).
[[nodiscard]] constexpr u32 burst_looks(const BurstSettings& burst) noexcept {
    return (burst.variants > 0 ? burst.variants : 1u) * (burst.stages > 0 ? burst.stages : 1u);
}

// How long a burst shows anything: its last particle's birth and life.
[[nodiscard]] constexpr f32 burst_duration(const BurstSettings& burst) noexcept {
    return burst.emit + burst.lifetime;
}

// How far a spark thrown at `speed` with `drag` has gone after `time`.
[[nodiscard]] inline f32 burst_distance(f32 speed, f32 drag, f32 time) noexcept {
    if (drag <= 0.0f) {
        return speed * time;
    }
    return speed * (1.0f - std::exp(-drag * time)) / drag;
}

// How far a steady pull of 1 m/s² has moved a particle with `drag` after
// `time`, from rest (towards the pull's terminal speed, 1 / drag).
[[nodiscard]] inline f32 burst_fall(f32 drag, f32 time) noexcept {
    if (drag <= 0.0f) {
        return 0.5f * time * time;
    }
    return (time - ((1.0f - std::exp(-drag * time)) / drag)) / drag;
}

namespace detail {

// 16 bits of a hash as a number in [-1, 1), or in [0, 1).
[[nodiscard]] constexpr f32 signed_unit(u64 bits) noexcept {
    return (static_cast<f32>(bits & 0xFFFFu) / 32768.0f) - 1.0f;
}
[[nodiscard]] constexpr f32 unit(u64 bits) noexcept {
    return static_cast<f32>(bits & 0xFFFFu) / 65536.0f;
}

// Two axes across `normal` (unit), at right angles to each other.
struct Across {
    Vec3 across;
    Vec3 up;
};
[[nodiscard]] inline Across across_of(Vec3 normal) noexcept {
    const Vec3 helper =
        std::fabs(normal.y) < 0.9f ? Vec3{0.0f, 1.0f, 0.0f} : Vec3{1.0f, 0.0f, 0.0f};
    const Vec3 across = normalize(cross(helper, normal));
    return {.across = across, .up = cross(normal, across)};
}

} // namespace detail

// Particle `index` of a burst `since` seconds old; nullopt before its
// birth, past its life, or past the burst's count.
[[nodiscard]] inline std::optional<Spark> burst_spark(const BurstSettings& burst, u64 seed,
                                                      u32 index, f32 since) noexcept {
    if (index >= burst.count || burst.lifetime <= 0.0f) {
        return std::nullopt;
    }
    // Numbers for this particle: `hash` its way and its speed (the first
    // two as they were in C11: the coins' sparks unchanged), `more` its
    // life, look and start.
    const u64 hash  = mix64(seed, index);
    const u64 more  = mix64(hash);
    const f32 born  = burst.emit * static_cast<f32>(index) / static_cast<f32>(burst.count);
    const f32 lives = burst.lifetime * (1.0f - burst.life_jitter * detail::unit(more));
    const f32 age   = since - born;
    if (age < 0.0f || age >= lives) {
        return std::nullopt;
    }
    const f32 speed = burst.speed * (1.0f + 0.5f * burst.jitter * detail::signed_unit(hash >> 16u));
    const Vec3           normal = normalize(burst.normal);
    const detail::Across axes   = detail::across_of(normal);
    Vec3                 way;
    if (burst.shape == BurstShape::Ring) {
        const f32 step = kTau / static_cast<f32>(burst.count);
        const f32 angle =
            step * (static_cast<f32>(index) + 0.5f * burst.jitter * detail::signed_unit(hash));
        way = (axes.across * std::cos(angle)) + (axes.up * std::sin(angle));
    } else {
        // Evenly over the cap of the sphere within `spread` of the normal.
        const f32 cos_spread = std::cos(burst.spread);
        const f32 cos_off    = 1.0f - (detail::unit(hash >> 32u) * (1.0f - cos_spread));
        const f32 sin_off    = std::sqrt(std::fmax(1.0f - (cos_off * cos_off), 0.0f));
        const f32 around     = kTau * detail::unit(hash >> 48u);
        way = (normal * cos_off) +
              (((axes.across * std::cos(around)) + (axes.up * std::sin(around))) * sin_off);
    }
    const f32 life = age / lives;

    // Its size: swelling from `birth`, then on to `death`.
    f32 scale = 1.0f;
    if (life < burst.swell) {
        const f32 t = life / burst.swell;
        scale       = lerp(burst.birth, 1.0f, t * (2.0f - t)); // quad out
    } else {
        const f32 t = burst.swell < 1.0f ? (life - burst.swell) / (1.0f - burst.swell) : 1.0f;
        scale       = lerp(1.0f, burst.death, t * t);
    }

    // Its look: a stage of its life, changed a little earlier or later
    // than the others' (no burst switching colours at once), and its own
    // variant.
    const u32 stages   = burst.stages > 0 ? burst.stages : 1u;
    const u32 variants = burst.variants > 0 ? burst.variants : 1u;
    const f32 at_stage = (life * static_cast<f32>(stages)) +
                         (burst.stage_jitter * detail::signed_unit(more >> 16u) * 0.5f);
    const u32 stage    = static_cast<u32>(clamp(at_stage, 0.0f, static_cast<f32>(stages - 1u)));
    const u32 variant  = static_cast<u32>((more >> 32u) % variants);

    Quat spin{};
    if (burst.spin > 0.0f) {
        const u64  tumble = mix64(more);
        const Vec3 axis   = normalize(Vec3{
                                          detail::signed_unit(tumble),
                                          detail::signed_unit(tumble >> 16u),
                                          detail::signed_unit(tumble >> 32u),
                                      } +
                                      Vec3{0.0f, 0.0f, 1e-3f});
        const f32  rate   = burst.spin * kTau * (0.5f + 0.5f * detail::unit(tumble >> 48u));
        spin              = Quat::from_axis_angle(axis, rate * age);
    }

    return Spark{
        .offset = (way * (burst.start_out * detail::unit(more >> 48u) +
                          burst_distance(speed, burst.drag, age))) +
                  (burst.gravity * burst_fall(burst.drag, age)),
        .size   = burst.size * scale,
        .life   = life,
        .look   = (variant * stages) + stage,
        .spin   = spin,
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

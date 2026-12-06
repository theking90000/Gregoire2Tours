#pragma once

#include <g2t/anim/ease.hpp>
#include <g2t/core/math.hpp>

#include <concepts>
#include <vector>

namespace g2t::anim {

namespace detail {

// Tracks store every kind of value in a Vec4, so that a single non-template
// Timeline can animate them all.
template <typename T>
struct TrackStorage;

template <>
struct TrackStorage<f32> {
    static constexpr bool kRotation = false;
    static constexpr Vec4 pack(f32 v) noexcept { return {v, 0.0f, 0.0f, 0.0f}; }
    static constexpr f32  unpack(Vec4 v) noexcept { return v.x; }
};

template <>
struct TrackStorage<Vec2> {
    static constexpr bool kRotation = false;
    static constexpr Vec4 pack(Vec2 v) noexcept { return {v.x, v.y, 0.0f, 0.0f}; }
    static constexpr Vec2 unpack(Vec4 v) noexcept { return {v.x, v.y}; }
};

template <>
struct TrackStorage<Vec3> {
    static constexpr bool kRotation = false;
    static constexpr Vec4 pack(Vec3 v) noexcept { return {v.x, v.y, v.z, 0.0f}; }
    static constexpr Vec3 unpack(Vec4 v) noexcept { return {v.x, v.y, v.z}; }
};

template <>
struct TrackStorage<Vec4> {
    static constexpr bool kRotation = false;
    static constexpr Vec4 pack(Vec4 v) noexcept { return v; }
    static constexpr Vec4 unpack(Vec4 v) noexcept { return v; }
};

template <>
struct TrackStorage<Quat> {
    static constexpr bool kRotation = true;
    static constexpr Vec4 pack(Quat q) noexcept { return {q.x, q.y, q.z, q.w}; }
    static constexpr Quat unpack(Vec4 v) noexcept { return {v.x, v.y, v.z, v.w}; }
};

struct TrackId {
    static constexpr u32 kNone = ~0u;

    u32 index      = kNone;
    u32 generation = 0;
};

} // namespace detail

// The kinds of values a track can animate.
template <typename T>
concept TrackValue = requires(T value, Vec4 packed) {
    { detail::TrackStorage<T>::pack(value) } -> std::same_as<Vec4>;
    { detail::TrackStorage<T>::unpack(packed) } -> std::same_as<T>;
};

// Handle to a track of a Timeline. Becomes stale when the track is removed:
// the Timeline then ignores it, and reading it gives T{}.
template <TrackValue T>
struct Track {
    detail::TrackId id;

    // False only for a track the Timeline could not create (it was full).
    [[nodiscard]] explicit operator bool() const noexcept {
        return id.index != detail::TrackId::kNone;
    }
};

struct TimelineCapacity {
    u32 tracks = 64;
    u32 steps  = 256; // queued tweens and waits, all tracks together
};

// Animates values through queues of tweens: menus that slide in one after the
// other, a score that swells then settles back.
//
// A track holds one value (f32, a vector or a rotation) and a queue of steps
// it plays in order: tweens towards a new value, and waits (delays). Tracks
// play in parallel; `wait_for` makes one start when another finishes.
// Each tween starts from wherever the value is when its turn comes, so
// queueing on a moving track continues smoothly from there.
//
//     Timeline timeline({.tracks = 32, .steps = 128});
//     const Track<f32> scale = timeline.add(1.0f);
//     timeline.tween(scale, 1.3f, 0.12f, Ease::BackOut);
//     timeline.tween(scale, 1.0f, 0.25f, Ease::QuadInOut);
//     ...
//     timeline.update(dt);
//     draw_score(timeline.value(scale));
//
// Storage is allocated once, in the constructor: nothing allocates afterwards.
// When it runs out, `add` returns an invalid track and `tween` / `wait`
// return false, with a warning in the log; the game carries on.
class Timeline {
public:
    explicit Timeline(TimelineCapacity capacity = {});

    // A new track, at rest on `value`.
    template <TrackValue T>
    [[nodiscard]] Track<T> add(T value) noexcept {
        using Storage = detail::TrackStorage<T>;
        return Track<T>{add_track(Storage::pack(value), Storage::kRotation)};
    }

    // Frees the track; its handle becomes stale.
    template <TrackValue T>
    void remove(Track<T> track) noexcept {
        remove_track(track.id);
    }

    // Queues a tween from the value the track will have by then to `to`.
    template <TrackValue T>
    bool tween(Track<T> track, T to, f32 duration, Ease ease = Ease::Linear) noexcept {
        return push_step(track.id, Step::tween(detail::TrackStorage<T>::pack(to), duration, ease));
    }

    // Queues a pause of `duration` seconds.
    template <TrackValue T>
    bool wait(Track<T> track, f32 duration) noexcept {
        return push_step(track.id, Step::pause(duration));
    }

    // Queues a pause on `follower` until `leader` has played all its steps,
    // as they stand now: what follows starts right after the leader's end.
    template <TrackValue T, TrackValue U>
    bool wait_for(Track<T> follower, Track<U> leader) noexcept {
        const f32 gap = remaining(leader) - remaining(follower);
        return gap <= 0.0f || wait(follower, gap);
    }

    // Drops the queued steps: the value stops where it is.
    template <TrackValue T>
    void cancel(Track<T> track) noexcept {
        clear_steps(track.id);
    }

    // Cancels, then jumps to `value`.
    template <TrackValue T>
    void set(Track<T> track, T value) noexcept {
        set_value(track.id, detail::TrackStorage<T>::pack(value));
    }

    void update(f32 dt) noexcept;

    template <TrackValue T>
    [[nodiscard]] T value(Track<T> track) const noexcept {
        return detail::TrackStorage<T>::unpack(packed_value(track.id));
    }

    // Seconds until the track has played its whole queue.
    template <TrackValue T>
    [[nodiscard]] f32 remaining(Track<T> track) const noexcept {
        return remaining_time(track.id);
    }

    template <TrackValue T>
    [[nodiscard]] bool is_playing(Track<T> track) const noexcept {
        return remaining(track) > 0.0f;
    }

    template <TrackValue T>
    [[nodiscard]] bool contains(Track<T> track) const noexcept {
        return find(track.id) != nullptr;
    }

private:
    static constexpr u32 kNone = detail::TrackId::kNone;

    struct Step {
        Vec4 to{};
        f32  duration = 0.0f;
        Ease ease     = Ease::Linear;
        bool moves    = false; // a tween, or else a wait
        u32  next     = kNone; // next step of the same track, or next free step

        static Step tween(Vec4 to, f32 duration, Ease ease) noexcept {
            return {.to = to, .duration = duration, .ease = ease, .moves = true};
        }
        static Step pause(f32 duration) noexcept { return {.duration = duration}; }
    };

    struct Slot {
        Vec4 value{};
        Vec4 from{};            // value when the current step started
        f32  elapsed    = 0.0f; // in the current step
        u32  first      = kNone;
        u32  last       = kNone;
        u32  generation = 0;
        u32  next_free  = kNone;
        bool alive      = false;
        bool rotation   = false; // blend by slerp
    };

    [[nodiscard]] detail::TrackId add_track(Vec4 value, bool rotation) noexcept;
    void                          remove_track(detail::TrackId id) noexcept;
    bool                          push_step(detail::TrackId id, const Step& step) noexcept;
    void                          clear_steps(detail::TrackId id) noexcept;
    void                          set_value(detail::TrackId id, Vec4 value) noexcept;
    [[nodiscard]] Vec4            packed_value(detail::TrackId id) const noexcept;
    [[nodiscard]] f32             remaining_time(detail::TrackId id) const noexcept;

    // The live slot a handle designates, or null if the handle is stale.
    template <typename Self>
    [[nodiscard]] auto* find(this Self& self, detail::TrackId id) noexcept {
        auto* slot = id.index < self.slots_.size() ? &self.slots_[id.index] : nullptr;
        return slot != nullptr && slot->alive && slot->generation == id.generation ? slot : nullptr;
    }

    void advance(Slot& slot, f32 dt) noexcept;
    void pop_step(Slot& slot) noexcept;

    std::vector<Slot> slots_;
    std::vector<Step> steps_;
    u32               free_slot_ = kNone;
    u32               free_step_ = kNone;
};

} // namespace g2t::anim

#include <g2t/anim/timeline.hpp>
#include <g2t/core/assert.hpp>
#include <g2t/core/log.hpp>

namespace g2t::anim {

namespace {

// Threads every element of a freshly allocated pool onto its free list.
template <typename Element, typename Link>
u32 chain_free_list(std::vector<Element>& pool, Link link) {
    const auto count = static_cast<u32>(pool.size());
    for (u32 i = 0; i < count; ++i) {
        pool[i].*link = i + 1 < count ? i + 1 : detail::TrackId::kNone;
    }
    return count > 0 ? 0 : detail::TrackId::kNone;
}

Vec4 blend(Vec4 from, Vec4 to, f32 t, bool rotation) noexcept {
    if (!rotation) {
        return lerp(from, to, t);
    }
    using Storage = detail::TrackStorage<Quat>;
    return Storage::pack(slerp(Storage::unpack(from), Storage::unpack(to), t));
}

} // namespace

Timeline::Timeline(TimelineCapacity capacity)
    : slots_(capacity.tracks), steps_(capacity.steps),
      free_slot_(chain_free_list(slots_, &Slot::next_free)),
      free_step_(chain_free_list(steps_, &Step::next)) {
}

// ---------------------------------------------------------------- tracks

detail::TrackId Timeline::add_track(Vec4 value, bool rotation) noexcept {
    if (free_slot_ == kNone) {
        log::warning("anim::Timeline: all {} tracks are in use", slots_.size());
        return {};
    }
    const u32 index = free_slot_;
    Slot&     slot  = slots_[index];
    free_slot_      = slot.next_free;

    const u32 generation = slot.generation;
    slot                 = {.value = value, .from = value, .rotation = rotation};
    slot.generation      = generation;
    slot.alive           = true;
    return {index, generation};
}

void Timeline::remove_track(detail::TrackId id) noexcept {
    Slot* slot = find(id);
    if (slot == nullptr) {
        return;
    }
    clear_steps(id);
    slot->alive = false;
    ++slot->generation; // outstanding handles go stale
    slot->next_free = free_slot_;
    free_slot_      = id.index;
}

// ---------------------------------------------------------------- steps

bool Timeline::push_step(detail::TrackId id, const Step& step) noexcept {
    G2T_ASSERT(step.duration >= 0.0f);
    Slot* slot = find(id);
    if (slot == nullptr) {
        return false;
    }
    if (free_step_ == kNone) {
        log::warning("anim::Timeline: all {} steps are in use", steps_.size());
        return false;
    }
    const u32 index = free_step_;
    free_step_      = steps_[index].next;
    steps_[index]   = step;

    if (slot->first == kNone) {
        // An idle track starts the step now, from where it rests.
        slot->first   = index;
        slot->from    = slot->value;
        slot->elapsed = 0.0f;
    } else {
        steps_[slot->last].next = index;
    }
    slot->last = index;
    return true;
}

void Timeline::pop_step(Slot& slot) noexcept {
    const u32 index = slot.first;
    slot.first      = steps_[index].next;
    if (slot.first == kNone) {
        slot.last = kNone;
    }
    steps_[index].next = free_step_;
    free_step_         = index;

    slot.from    = slot.value;
    slot.elapsed = 0.0f;
}

void Timeline::clear_steps(detail::TrackId id) noexcept {
    Slot* slot = find(id);
    if (slot == nullptr) {
        return;
    }
    while (slot->first != kNone) {
        pop_step(*slot);
    }
}

void Timeline::set_value(detail::TrackId id, Vec4 value) noexcept {
    Slot* slot = find(id);
    if (slot == nullptr) {
        return;
    }
    clear_steps(id);
    slot->value = value;
    slot->from  = value;
}

// ---------------------------------------------------------------- playback

void Timeline::update(f32 dt) noexcept {
    for (Slot& slot : slots_) {
        if (slot.alive && slot.first != kNone) {
            advance(slot, dt);
        }
    }
}

// Time left over when a step ends flows into the next one, so a queue plays
// the same whatever the frame rate.
void Timeline::advance(Slot& slot, f32 dt) noexcept {
    while (slot.first != kNone) {
        const Step& step = steps_[slot.first];
        const f32   left = step.duration - slot.elapsed;

        if (dt < left) {
            slot.elapsed += dt;
            if (step.moves) {
                const f32 t = ease(step.ease, slot.elapsed / step.duration);
                slot.value  = blend(slot.from, step.to, t, slot.rotation);
            }
            return;
        }

        dt -= left;
        if (step.moves) {
            slot.value = step.to; // land exactly, whatever the easing
        }
        pop_step(slot);
    }
}

// ---------------------------------------------------------------- queries

Vec4 Timeline::packed_value(detail::TrackId id) const noexcept {
    const Slot* slot = find(id);
    return slot != nullptr ? slot->value : Vec4{};
}

f32 Timeline::remaining_time(detail::TrackId id) const noexcept {
    const Slot* slot = find(id);
    if (slot == nullptr) {
        return 0.0f;
    }
    f32 total = -slot->elapsed;
    for (u32 index = slot->first; index != kNone; index = steps_[index].next) {
        total += steps_[index].duration;
    }
    return slot->first != kNone ? total : 0.0f;
}

} // namespace g2t::anim

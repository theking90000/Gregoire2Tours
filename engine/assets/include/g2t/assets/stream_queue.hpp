#pragma once

#include <g2t/core/types.hpp>

#include <optional>
#include <vector>

namespace g2t::assets {

// Higher goes first. Requests of equal priority go in the order they were made.
using Priority = i32;

inline constexpr Priority kBackgroundPriority = 0;

// The order in which models are downloaded in the background: by priority,
// then first come first served, with at most `max_in_flight` downloads at
// once. Models are numbered 0..capacity-1 by the owner (the Library).
//
// Pure bookkeeping, no files: storage is allocated once by the constructor,
// nothing allocates afterwards.
class StreamQueue {
public:
    StreamQueue(usize capacity, usize max_in_flight);

    // Queues `model`, or changes its priority if it is queued already. A model
    // being downloaded or done is left alone: returns false.
    bool push(u32 model, Priority priority) noexcept;

    // The next model to download, if a download slot is free: it leaves the
    // queue and takes the slot until finish().
    [[nodiscard]] std::optional<u32> next() noexcept;

    // A download ended (success or failure): its slot is free again.
    void finish(u32 model) noexcept;
    // Cancels a queued entry or permits a completed model to load again.
    void forget(u32 model) noexcept {
        if (!is_in_flight(model)) {
            items_.at(model) = {};
        }
    }

    [[nodiscard]] bool  is_queued(u32 model) const noexcept;
    [[nodiscard]] bool  is_in_flight(u32 model) const noexcept;
    [[nodiscard]] usize queued_count() const noexcept;
    [[nodiscard]] usize in_flight_count() const noexcept { return in_flight_; }
    [[nodiscard]] usize max_in_flight() const noexcept { return max_in_flight_; }

private:
    enum class Stage : u8 { Idle, Queued, InFlight, Done };

    struct Item {
        Stage    stage    = Stage::Idle;
        Priority priority = 0;
        u64      order    = 0; // when it was queued, for ties
    };

    std::vector<Item> items_; // by model
    usize             max_in_flight_ = 1;
    usize             in_flight_     = 0;
    u64               next_order_    = 0;
};

} // namespace g2t::assets

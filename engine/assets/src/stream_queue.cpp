#include <g2t/assets/stream_queue.hpp>
#include <g2t/core/assert.hpp>

namespace g2t::assets {

StreamQueue::StreamQueue(usize capacity, usize max_in_flight)
    : items_(capacity), max_in_flight_(max_in_flight > 0 ? max_in_flight : 1) {
}

bool StreamQueue::push(u32 model, Priority priority) noexcept {
    G2T_ASSERT(model < items_.size(), "not a model of this queue");
    Item& item = items_[model];
    if (item.stage == Stage::Idle) {
        item.stage = Stage::Queued;
        item.order = next_order_++;
    } else if (item.stage != Stage::Queued) {
        return false;
    }
    item.priority = priority;
    return true;
}

std::optional<u32> StreamQueue::next() noexcept {
    if (in_flight_ >= max_in_flight_) {
        return std::nullopt;
    }
    // A linear scan: a few hundred models at most, and only when a slot is free.
    std::optional<u32> best;
    for (u32 model = 0; model < items_.size(); ++model) {
        const Item& item = items_[model];
        if (item.stage != Stage::Queued) {
            continue;
        }
        if (!best || item.priority > items_[*best].priority ||
            (item.priority == items_[*best].priority && item.order < items_[*best].order)) {
            best = model;
        }
    }
    if (best) {
        items_[*best].stage = Stage::InFlight;
        ++in_flight_;
    }
    return best;
}

void StreamQueue::finish(u32 model) noexcept {
    G2T_ASSERT(model < items_.size() && items_[model].stage == Stage::InFlight,
               "finishing a model that is not being downloaded");
    items_[model].stage = Stage::Done;
    --in_flight_;
}

bool StreamQueue::is_queued(u32 model) const noexcept {
    return model < items_.size() && items_[model].stage == Stage::Queued;
}

bool StreamQueue::is_in_flight(u32 model) const noexcept {
    return model < items_.size() && items_[model].stage == Stage::InFlight;
}

usize StreamQueue::queued_count() const noexcept {
    usize count = 0;
    for (const Item& item : items_) {
        count += item.stage == Stage::Queued ? 1 : 0;
    }
    return count;
}

} // namespace g2t::assets

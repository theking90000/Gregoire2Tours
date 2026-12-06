#pragma once

#include <g2t/core/assert.hpp>
#include <g2t/core/types.hpp>

#include <array>

namespace g2t {

// First-in, first-out queue of at most `Capacity` elements, stored inline: it
// never allocates, so it can be filled and drained inside a frame. `push`
// refuses an element when the queue is full; the caller decides whether that
// is worth a warning.
//
//     FixedQueue<Event, 256> events;
//     events.push(event);
//     for (const Event& e : events) { ... }   // oldest first
//     events.clear();
template <typename T, usize Capacity>
class FixedQueue {
    static_assert(Capacity > 0);

public:
    class Iterator;

    [[nodiscard]] static constexpr usize capacity() noexcept { return Capacity; }

    [[nodiscard]] constexpr usize size() const noexcept { return size_; }
    [[nodiscard]] constexpr bool  empty() const noexcept { return size_ == 0; }
    [[nodiscard]] constexpr bool  full() const noexcept { return size_ == Capacity; }

    // Appends at the back. Returns false, and leaves the queue unchanged, when full.
    [[nodiscard]] constexpr bool push(const T& value) noexcept {
        if (full()) {
            return false;
        }
        items_[slot(size_)] = value;
        ++size_;
        return true;
    }

    [[nodiscard]] constexpr const T& front() const noexcept {
        G2T_ASSERT(!empty());
        return items_[head_];
    }

    constexpr void pop() noexcept {
        G2T_ASSERT(!empty());
        head_ = slot(1);
        --size_;
    }

    constexpr void clear() noexcept {
        head_ = 0;
        size_ = 0;
    }

    // `index` counts from the front: 0 is the oldest element.
    [[nodiscard]] constexpr const T& operator[](usize index) const noexcept {
        G2T_ASSERT(index < size_);
        return items_[slot(index)];
    }

    [[nodiscard]] constexpr Iterator begin() const noexcept { return {this, 0}; }
    [[nodiscard]] constexpr Iterator end() const noexcept { return {this, size_}; }

    class Iterator {
    public:
        using value_type      = T;
        using difference_type = std::ptrdiff_t;

        constexpr Iterator() noexcept = default;
        constexpr Iterator(const FixedQueue* queue, usize index) noexcept
            : queue_(queue), index_(index) {}

        [[nodiscard]] constexpr const T& operator*() const noexcept { return (*queue_)[index_]; }
        [[nodiscard]] constexpr const T* operator->() const noexcept { return &**this; }

        constexpr Iterator& operator++() noexcept {
            ++index_;
            return *this;
        }
        constexpr Iterator operator++(int) noexcept {
            Iterator before = *this;
            ++index_;
            return before;
        }

        friend constexpr bool operator==(const Iterator&, const Iterator&) noexcept = default;

    private:
        const FixedQueue* queue_ = nullptr;
        usize             index_ = 0;
    };

private:
    [[nodiscard]] constexpr usize slot(usize offset) const noexcept {
        return (head_ + offset) % Capacity;
    }

    std::array<T, Capacity> items_{};
    usize                   head_ = 0;
    usize                   size_ = 0;
};

} // namespace g2t

#pragma once

#include <g2t/core/types.hpp>

#include <array>
#include <atomic>
#include <span>
#include <type_traits>

namespace g2t {

// First-in, first-out queue between two threads: one producer, one consumer
// (C20 T6: the game posts its sound orders, the audio device's thread reads
// them). Lock-free and wait-free on both sides, stored inline: it never
// allocates, never blocks, so the consumer may be a real-time callback.
//
// Each side keeps to its own calls; neither ever waits for the other: a
// full queue refuses (push returns false, the producer decides what to do),
// an empty one has nothing to pop. Elements are copied in and out, so they
// must be trivially copyable (no destructor runs in the consumer).
//
//     SpscQueue<Order, 512> queue;
//     queue.push(order);                       // producer thread
//     Order o; while (queue.pop(o)) { ... }    // consumer thread
//
// Single-threaded (the browser), the atomics cost nothing.
template <typename T, usize Capacity>
class SpscQueue {
    static_assert(Capacity > 1 && (Capacity & (Capacity - 1)) == 0, "a power of two");
    static_assert(std::is_trivially_copyable_v<T>);

public:
    [[nodiscard]] static constexpr usize capacity() noexcept { return Capacity; }

    // --- Producer --------------------------------------------------------

    // Appends at the back; false, and nothing written, when full.
    [[nodiscard]] bool push(const T& value) noexcept { return push_all(std::span(&value, 1)); }

    // Appends all of `values`, or none (false) if they do not all fit: the
    // consumer sees them together, never a part of them.
    [[nodiscard]] bool push_all(std::span<const T> values) noexcept {
        const usize tail = tail_.load(std::memory_order_relaxed);
        const usize head = head_.load(std::memory_order_acquire);
        if (Capacity - (tail - head) < values.size()) {
            return false;
        }
        for (usize i = 0; i < values.size(); ++i) {
            items_[(tail + i) & kMask] = values[i];
        }
        tail_.store(tail + values.size(), std::memory_order_release);
        return true;
    }

    // Room left, as the producer sees it (the consumer may free more meanwhile).
    [[nodiscard]] usize room() const noexcept {
        return Capacity -
               (tail_.load(std::memory_order_relaxed) - head_.load(std::memory_order_acquire));
    }

    // --- Consumer --------------------------------------------------------

    // Takes the oldest element; false when there is none.
    [[nodiscard]] bool pop(T& value) noexcept {
        const usize head = head_.load(std::memory_order_relaxed);
        if (head == tail_.load(std::memory_order_acquire)) {
            return false;
        }
        value = items_[head & kMask];
        head_.store(head + 1, std::memory_order_release);
        return true;
    }

    // Elements waiting, as the consumer sees it.
    [[nodiscard]] usize size() const noexcept {
        return tail_.load(std::memory_order_acquire) - head_.load(std::memory_order_relaxed);
    }

private:
    static constexpr usize kMask = Capacity - 1;
    // Apart, so that each side writes its own cache line.
    static constexpr usize kLine = 64;

    // Running counts: they wrap around (32 bits in Wasm), their difference
    // stays right.
    alignas(kLine) std::atomic<usize> head_{0}; // written by the consumer
    alignas(kLine) std::atomic<usize> tail_{0}; // written by the producer
    alignas(kLine) std::array<T, Capacity> items_{};
};

} // namespace g2t

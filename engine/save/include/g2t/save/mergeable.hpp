#pragma once

#include <g2t/core/types.hpp>

#include <functional>
#include <map>
#include <set>
#include <string>
#include <string_view>

namespace g2t::save {

// The four ways a field of the profile is kept (C30, decision 9), so that
// two copies of the profile that went their own ways (two devices, later:
// C28) merge without losing anything: each type's merge() is commutative,
// associative and idempotent. No CRDT library: a game, not a distributed
// system.

// The highest value wins: records (best score, longest flight).
struct Highest {
    i64 value = 0;

    void offer(i64 candidate) noexcept { value = candidate > value ? candidate : value; }

    friend bool operator==(const Highest&, const Highest&) = default;
};

[[nodiscard]] Highest merge(const Highest& a, const Highest& b) noexcept;

// Ids only ever added: unlocked planes and liveries, finished missions,
// obstacles already introduced.
struct IdSet {
    std::set<std::string, std::less<>> ids;

    void               add(std::string_view id);
    [[nodiscard]] bool contains(std::string_view id) const noexcept;
    friend bool        operator==(const IdSet&, const IdSet&) = default;
};

[[nodiscard]] IdSet merge(const IdSet& a, const IdSet& b);

// A count that only grows, kept per device: each device adds to its own
// line, the total is their sum, and a merge keeps each device's highest
// line (so nothing is counted twice). Statistics, coins earned, coins spent
// (the balance is earned minus spent; spending twice offline is C28's).
// Lines and total stop at the largest u64, never wrap.
struct DeviceCounter {
    std::map<std::string, u64, std::less<>> per_device;

    void              add(std::string_view device, u64 amount);
    [[nodiscard]] u64 total() const noexcept;
    friend bool       operator==(const DeviceCounter&, const DeviceCounter&) = default;
};

[[nodiscard]] DeviceCounter merge(const DeviceCounter& a, const DeviceCounter& b);

// The latest choice wins: the plane picked, the livery worn. `at` is the
// wall clock (Unix seconds); on a tie the larger device id wins, so that
// every device picks the same.
struct Latest {
    std::string value;
    i64         at = 0;
    std::string device;

    // Replaces the value when (at, device) is not older than the current one.
    void set(std::string_view new_value, i64 when, std::string_view by);

    friend bool operator==(const Latest&, const Latest&) = default;
};

[[nodiscard]] Latest merge(const Latest& a, const Latest& b);

} // namespace g2t::save

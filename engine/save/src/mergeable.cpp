#include <g2t/save/mergeable.hpp>

#include <algorithm>
#include <limits>

namespace g2t::save {

Highest merge(const Highest& a, const Highest& b) noexcept {
    return {.value = std::max(a.value, b.value)};
}

namespace {

// A count never wraps round to a small number (a profile edited by hand, a
// sum of devices): it stops at the largest.
[[nodiscard]] u64 added(u64 a, u64 b) noexcept {
    constexpr u64 kMost = std::numeric_limits<u64>::max();
    return a > kMost - b ? kMost : a + b;
}

} // namespace

void IdSet::add(std::string_view id) {
    ids.emplace(id);
}

bool IdSet::contains(std::string_view id) const noexcept {
    return ids.contains(id);
}

IdSet merge(const IdSet& a, const IdSet& b) {
    IdSet both = a;
    both.ids.insert(b.ids.begin(), b.ids.end());
    return both;
}

void DeviceCounter::add(std::string_view device, u64 amount) {
    const auto found = per_device.find(device);
    if (found == per_device.end()) {
        per_device.emplace(device, amount);
    } else {
        found->second = added(found->second, amount);
    }
}

u64 DeviceCounter::total() const noexcept {
    u64 sum = 0;
    for (const auto& [device, count] : per_device) {
        sum = added(sum, count);
    }
    return sum;
}

DeviceCounter merge(const DeviceCounter& a, const DeviceCounter& b) {
    // Each device's line only grows: the larger one has seen everything the
    // smaller one has.
    DeviceCounter both = a;
    for (const auto& [device, count] : b.per_device) {
        u64& line = both.per_device[device];
        line      = std::max(line, count);
    }
    return both;
}

namespace {

[[nodiscard]] bool not_older(i64 at, std::string_view device, const Latest& than) noexcept {
    if (at != than.at) {
        return at > than.at;
    }
    return device >= std::string_view(than.device);
}

} // namespace

void Latest::set(std::string_view new_value, i64 when, std::string_view by) {
    if (!not_older(when, by, *this)) {
        return;
    }
    value  = new_value;
    at     = when;
    device = by;
}

Latest merge(const Latest& a, const Latest& b) {
    if (a.at != b.at || a.device != b.device) {
        return not_older(a.at, a.device, b) ? a : b;
    }
    // The same moment and device but two values (a profile edited by hand):
    // any fixed rule keeps the merge commutative.
    return a.value >= b.value ? a : b;
}

} // namespace g2t::save

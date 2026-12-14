#pragma once

#include <g2t/save/documents.hpp>

#include <string>
#include <string_view>

namespace g2t::testing {

// The documents of tests/data/save/: settings.v1.json and profile.v1.json
// are these, as the game writes them.
inline constexpr std::string_view kSampleDevice = "3f9a0c7e12b45d68";
inline constexpr i64              kSampleTime   = 1'797'271'407; // 2026-12-14T18:03:27Z

[[nodiscard]] save::DocumentInfo sample_info();
[[nodiscard]] save::Settings     sample_settings();
[[nodiscard]] save::Profile      sample_profile();

// A file of tests/data/, as text (empty when missing).
[[nodiscard]] std::string test_data(std::string_view path);

} // namespace g2t::testing

#include "support/save_data.hpp"

#include <fstream>
#include <iterator>

namespace g2t::testing {

save::DocumentInfo sample_info() {
    return {
        .version  = 1,
        .device   = std::string(kSampleDevice),
        .revision = 12,
        .saved_at = kSampleTime,
    };
}

save::Settings sample_settings() {
    save::Settings settings;
    settings.set("music", true);
    settings.set("effects", false);
    settings.set("quality", std::string("high"));
    return settings;
}

save::Profile sample_profile() {
    save::Profile profile;
    profile.best["best_score"].offer(18'250);
    profile.best["best_distance"].offer(5'320);
    profile.sets["planes"].add("plane.airliner");
    profile.sets["planes"].add("plane.jet");
    profile.sets["missions"].add("mission.first-flight");
    profile.counters["coins_earned"].add(kSampleDevice, 1'200);
    profile.counters["coins_earned"].add("a07c55e1d2b3f490", 300);
    profile.counters["coins_spent"].add(kSampleDevice, 800);
    profile.latest["plane"].set("plane.jet", kSampleTime - 3'600, kSampleDevice);
    return profile;
}

std::string test_data(std::string_view path) {
    std::ifstream file(std::string(G2T_TEST_DATA_DIR) + std::string(path), std::ios::binary);
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

} // namespace g2t::testing

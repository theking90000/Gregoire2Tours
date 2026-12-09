#include <g2t/gfx/render_target.hpp>

#include <doctest/doctest.h>

#include <array>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

using namespace g2t;

TEST_CASE("write_png writes a PNG file, and says why it cannot") {
    const gfx::Screenshot image{
        .width  = 2,
        .height = 1,
        .rgb    = {255, 0, 0, 0, 0, 255}, // red, blue
    };
    const std::string path =
        (std::filesystem::temp_directory_path() / "g2t-screenshot-test.png").string();
    REQUIRE(gfx::write_png(path, image).has_value());

    std::ifstream               file(path, std::ios::binary);
    const std::vector<char>     bytes{std::istreambuf_iterator<char>(file), {}};
    constexpr std::array<u8, 8> kSignature{0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
    REQUIRE(bytes.size() > kSignature.size());
    for (usize i = 0; i < kSignature.size(); ++i) {
        CHECK(static_cast<u8>(bytes.at(i)) == kSignature.at(i));
    }
    std::filesystem::remove(path);

    const auto failed = gfx::write_png("/no/such/directory/shot.png", image);
    REQUIRE_FALSE(failed.has_value());
    CHECK(failed.error().find("/no/such/directory/shot.png") != std::string::npos);
}

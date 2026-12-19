#include <g2t/platform/embedded_files.hpp>
#include <g2t/platform/file.hpp>

#include <doctest/doctest.h>

#include <algorithm>
#include <cstring>
#include <string>
#include <string_view>

namespace g2t::test {
// Generated from tests/data/embedded/ (tests/CMakeLists.txt), like the
// game's data in the distribution builds.
[[nodiscard]] std::span<const platform::EmbeddedFile> embedded_test_files() noexcept;
} // namespace g2t::test

using namespace g2t;
using platform::EmbeddedFile;

namespace {

// The file as the disk has it.
[[nodiscard]] std::string disk_text(std::string_view path) {
    platform::FileLoader                       loader{G2T_TEST_DATA_DIR};
    const std::optional<platform::FileRequest> request = loader.request(path);
    REQUIRE(request.has_value());
    loader.update();
    const auto data = loader.take(request.value_or(platform::FileRequest{}));
    REQUIRE(data.has_value());
    std::string text(data->size(), '\0');
    std::memcpy(text.data(), data->data(), data->size());
    return text;
}

} // namespace

TEST_CASE("embedded files: every file, sorted, named from the base, hidden ones left out") {
    const std::span<const EmbeddedFile> files = test::embedded_test_files();
    REQUIRE(files.size() == 2);
    CHECK(files[0].path == "embedded/bytes.bin");
    CHECK(files[1].path == "embedded/sub/note.txt");
    CHECK(std::ranges::is_sorted(files, {}, &EmbeddedFile::path));
}

TEST_CASE("embedded files: the bytes are the file's, every value and the quotes kept") {
    const std::span<const EmbeddedFile> files = test::embedded_test_files();
    REQUIRE(files.size() == 2);
    const std::string_view bytes = files[0].bytes;
    REQUIRE(bytes.size() == 256);
    for (usize i = 0; i < bytes.size(); ++i) {
        CHECK(static_cast<unsigned char>(bytes[i]) == i);
    }
    CHECK(files[0].bytes == disk_text("embedded/bytes.bin"));
    CHECK(files[1].bytes == disk_text("embedded/sub/note.txt"));
    CHECK(files[1].bytes == "A note, \"quoted\" \\ and ?\?= kept.\n");
}

TEST_CASE("embedded files: found by their path, dots resolved") {
    const std::span<const EmbeddedFile> files = test::embedded_test_files();
    const EmbeddedFile* bytes = platform::find_embedded_file(files, "embedded/bytes.bin");
    REQUIRE(bytes != nullptr);
    CHECK(bytes->path == "embedded/bytes.bin");
    CHECK(platform::find_embedded_file(files, "embedded/sub/../bytes.bin") == bytes);
    CHECK(platform::find_embedded_file(files, "./embedded/sub/note.txt") == &files[1]);
    CHECK(platform::find_embedded_file(files, "embedded/missing.bin") == nullptr);
    CHECK(platform::find_embedded_file(files, "embedded/sub/.hidden") == nullptr);
    CHECK(platform::find_embedded_file(files, "embedded") == nullptr);
    CHECK(platform::find_embedded_file({}, "embedded/bytes.bin") == nullptr);
}

TEST_CASE("embedded files: their count and size") {
    const platform::EmbeddedSize size = platform::embedded_size(test::embedded_test_files());
    CHECK(size.files == 2);
    CHECK(size.bytes == 256 + disk_text("embedded/sub/note.txt").size());
}

TEST_CASE("embedded files: none in the development builds, which read the disk") {
    CHECK(platform::embedded_files().empty());
    CHECK(platform::default_asset_root().ends_with("/assets/"));
}

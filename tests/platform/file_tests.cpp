#include <g2t/platform/file.hpp>

#include <doctest/doctest.h>

#include <cstring>
#include <string>
#include <string_view>
#include <vector>

using namespace g2t;
using platform::FileErrorKind;
using platform::FileLoader;
using platform::FileProgress;
using platform::FileRequest;
using platform::FileStatus;

namespace {

[[nodiscard]] std::string as_text(const platform::FileData& data) {
    std::string text(data.size(), '\0');
    std::memcpy(text.data(), data.data(), data.size());
    return text;
}

// A request that must be accepted.
[[nodiscard]] FileRequest must_request(FileLoader& loader, std::string_view path) {
    const std::optional<FileRequest> request = loader.request(path);
    REQUIRE(request.has_value());
    return request.value_or(FileRequest{});
}

} // namespace

static_assert(FileProgress{.loaded = 0, .total = 0}.fraction() == 0.0f, "unknown size");
static_assert(FileProgress{.loaded = 25, .total = 100}.fraction() == 0.25f);

TEST_CASE("file loader: a file is read on the next update") {
    FileLoader        loader{G2T_TEST_DATA_DIR};
    const FileRequest request = must_request(loader, "hello.txt");
    CHECK(loader.status(request) == FileStatus::Pending);
    CHECK(loader.path(request) == "hello.txt");

    loader.update();
    REQUIRE(loader.status(request) == FileStatus::Ready);
    CHECK(loader.progress(request) == FileProgress{.loaded = 20, .total = 20});
    CHECK(loader.progress(request).fraction() == 1.0f);

    const auto result = loader.take(request);
    REQUIRE(result);
    CHECK(as_text(*result) == "Hello, file loader!\n");
    CHECK(loader.active_count() == 0);
}

TEST_CASE("file loader: a missing file fails with a clear message") {
    FileLoader        loader{G2T_TEST_DATA_DIR};
    const FileRequest request = must_request(loader, "missing/nothing.bin");
    loader.update();
    REQUIRE(loader.status(request) == FileStatus::Failed);

    const auto result = loader.take(request);
    REQUIRE_FALSE(result);
    CHECK(result.error().kind == FileErrorKind::NotFound);
    CHECK(result.error().message() ==
          std::string(G2T_TEST_DATA_DIR) + "missing/nothing.bin: not found");
}

TEST_CASE("file loader: a directory cannot be read") {
    FileLoader        loader{G2T_TEST_DATA_DIR};
    const FileRequest request = must_request(loader, ".");
    loader.update();
    const auto result = loader.take(request);
    REQUIRE_FALSE(result);
    CHECK(result.error().kind == FileErrorKind::ReadFailed);
}

TEST_CASE("file loader: the root gets a trailing slash") {
    const FileLoader loader{std::string(G2T_TEST_DATA_DIR) + "."};
    CHECK(loader.root().ends_with("data/./"));
    const FileLoader in_working_directory{""};
    CHECK(in_working_directory.root().empty());
}

TEST_CASE("file loader: the default root holds the game's assets") {
    CHECK(platform::default_asset_root().ends_with("assets/"));
    FileLoader        loader;
    const FileRequest request = must_request(loader, "models/plane.glb");
    loader.update();
    CHECK(loader.status(request) == FileStatus::Ready);
}

TEST_CASE("file loader: requests are limited, and freed slots are reused") {
    FileLoader                         loader{G2T_TEST_DATA_DIR};
    std::vector<platform::FileRequest> requests;
    for (usize i = 0; i < FileLoader::kMaxRequests; ++i) {
        const FileRequest request = must_request(loader, "hello.txt");
        requests.push_back(request);
    }
    CHECK(loader.active_count() == FileLoader::kMaxRequests);
    CHECK_FALSE(loader.request("hello.txt"));

    loader.cancel(requests.front()); // still pending: never read
    const FileRequest again = must_request(loader, "hello.txt");
    CHECK(again.slot == requests.front().slot);
    CHECK(again.generation != requests.front().generation);

    loader.update();
    CHECK(loader.status(again) == FileStatus::Ready);
    CHECK(loader.status(requests.back()) == FileStatus::Ready);
}

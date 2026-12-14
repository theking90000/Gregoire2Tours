#include <g2t/platform/file.hpp>

#include <doctest/doctest.h>

#include <chrono>
#include <cstring>
#include <string>
#include <string_view>
#include <thread>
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

TEST_CASE("file loader: a simulated network delays files, then delivers them in pieces") {
    // Real time, in a test run beside many others (ctest -j): every window
    // is wide enough for a late update. The latency (0.1 s) must not be over
    // before the first update; the 20 bytes take 0.5 s after it, so the
    // update after 0.2 s finds them in pieces even 0.35 s late (with 0.05 s
    // and 0.2 s, a load of 130 ms failed the test once, C17).
    FileLoader loader{G2T_TEST_DATA_DIR};
    loader.simulate_network({.latency = 0.1, .bytes_per_second = 40.0});
    const FileRequest file    = must_request(loader, "hello.txt");
    const FileRequest missing = must_request(loader, "nothing.bin");

    loader.update();
    CHECK(loader.status(file) == FileStatus::Pending);
    CHECK(loader.status(missing) == FileStatus::Pending); // errors wait for the latency too
    CHECK(loader.progress(file).total == 0);              // size unknown before the "headers"

    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    loader.update();
    CHECK(loader.status(missing) == FileStatus::Failed);
    REQUIRE(loader.status(file) == FileStatus::Pending);
    CHECK(loader.progress(file).total == 20);
    CHECK(loader.progress(file).loaded > 0);
    CHECK(loader.progress(file).loaded < 20);

    for (int i = 0; i < 300 && loader.status(file) == FileStatus::Pending; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        loader.update();
    }
    const auto result = loader.take(file);
    REQUIRE(result);
    CHECK(as_text(*result) == "Hello, file loader!\n");
}

TEST_CASE("file loader: no simulated network unless the environment asks") {
    CHECK_FALSE(platform::SimulatedNetwork{}.is_active());
    CHECK(platform::SimulatedNetwork{.latency = 0.5, .bytes_per_second = 0.0}.is_active());
}

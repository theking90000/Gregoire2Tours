#pragma once
#include <g2t/platform/storage.hpp>

#include <doctest/doctest.h>

#include <cstring>
#include <memory>
#include <span>
#include <string>
#include <string_view>

namespace g2t::testing {

// The memory storage, with writes that can be refused and counted.
class TestStorage final : public platform::Storage {
public:
    [[nodiscard]] std::expected<platform::StorageData, platform::StorageError>
    read(std::string_view name) const override {
        if (name == unreadable) {
            return std::unexpected(platform::StorageError{
                .kind   = platform::StorageErrorKind::ReadFailed,
                .detail = "unreadable",
            });
        }
        return memory_->read(name);
    }
    [[nodiscard]] std::expected<void, platform::StorageError>
    write(std::string_view name, std::span<const std::byte> bytes) override {
        if (refuse_writes || name == refused) {
            return std::unexpected(platform::StorageError{
                .kind   = platform::StorageErrorKind::WriteFailed,
                .detail = "refused",
            });
        }
        ++writes;
        return memory_->write(name, bytes);
    }
    [[nodiscard]] std::expected<void, platform::StorageError>
    remove(std::string_view name) override {
        return memory_->remove(name);
    }
    [[nodiscard]] platform::StorageKind kind() const noexcept override {
        return platform::StorageKind::Memory;
    }
    [[nodiscard]] std::string location(std::string_view name) const override {
        return memory_->location(name);
    }

    void put(std::string_view name, std::string_view text) {
        REQUIRE(memory_->write(name, std::as_bytes(std::span(text))));
    }
    [[nodiscard]] std::string text(std::string_view name) const {
        const auto bytes = memory_->read(name);
        if (!bytes) {
            return {};
        }
        std::string text(bytes->size(), '\0');
        std::memcpy(text.data(), bytes->data(), bytes->size());
        return text;
    }
    [[nodiscard]] bool has(std::string_view name) const { return memory_->read(name).has_value(); }

    bool             refuse_writes = false;
    std::string_view refused;    // writes of this name only are refused
    std::string_view unreadable; // this name is there, but cannot be read
    int              writes = 0;

private:
    std::unique_ptr<platform::Storage> memory_ = platform::make_memory_storage();
};

} // namespace g2t::testing

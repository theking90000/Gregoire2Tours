#pragma once

#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace g2t::platform {

class Storage;

struct SignedReply {
    int         status = 0; // HTTP status, zero for transport, identity or protocol failure
    std::string body;
    std::string public_key;
};

// One operation at a time, including a fresh challenge. No implicit retries:
// a lost response does not imply a failed write. No I/O until start().
class SignedClient {
public:
    explicit SignedClient(const Storage& storage);
    ~SignedClient();
    SignedClient(const SignedClient&)            = delete;
    SignedClient& operator=(const SignedClient&) = delete;

    SignedClient(SignedClient&&)            = delete;
    SignedClient& operator=(SignedClient&&) = delete;

    // Public reads still work when persistent device storage is unavailable.
    [[nodiscard]] bool configured() const noexcept { return configured_; }
    [[nodiscard]] bool available() const noexcept { return !location_.empty(); }
    [[nodiscard]] bool busy() const noexcept { return pending_ != nullptr; }
    // A name for storing non-secret local account metadata for this service.
    [[nodiscard]] static std::string_view account_slot() noexcept;

    [[nodiscard]] bool get_public(std::string path);
    [[nodiscard]] bool start(std::string method, std::string path, std::string body = {});
    [[nodiscard]] std::optional<SignedReply> poll();

private:
    [[nodiscard]] bool begin(std::string location, std::string method, std::string path,
                             std::string body);
    bool               configured_ = false;
    struct Pending;
    std::unique_ptr<Pending> pending_;
    std::string              location_;
};

} // namespace g2t::platform

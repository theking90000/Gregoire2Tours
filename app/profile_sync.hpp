#pragma once

#include <g2t/core/types.hpp>

#include <optional>
#include <string>
#include <string_view>

namespace g2t::save {
class Saves;
}
namespace g2t::app {

// One exchange at a time. Each retry starts with a read: even an unanswered
// write may have reached the server. Keeps no copy of an earlier local profile.
class ProfileSync {
public:
    struct Request {
        std::string method;
        std::string body;
    };

    // Called at the menus, after the account has been verified. A request
    // must be answered exactly once (status 0 for a transport failure).
    [[nodiscard]] std::optional<Request> next(save::Saves& saves, Seconds now);
    // True when the local content changed and the menus need refreshing.
    [[nodiscard]] bool receive(save::Saves& saves, int status, std::string_view body, Seconds now);
    [[nodiscard]] bool pending() const noexcept { return pending_; }
    [[nodiscard]] std::string_view message() const noexcept { return message_; }

private:
    bool merge_remote(save::Saves& saves, std::string_view body);
    void retry(Seconds when, std::string_view message) noexcept;

    bool               pending_  = false;
    bool               stopped_  = false;
    Seconds            retry_at_ = 0;
    std::optional<u64> current_;  // local revision confirmed by the server
    std::optional<u64> writing_;  // remote revision to replace conditionally
    u64                sent_ = 0; // the local revision carried by the PUT
    std::string_view   message_;
};

// Debug runs saved in an explicit directory must stay local even after a restart.
inline constexpr std::string_view kTrialProfile = "trial_profile";
} // namespace g2t::app

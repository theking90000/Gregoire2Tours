#pragma once

#include <g2t/core/types.hpp>
#include <g2t/view/account_screen.hpp>

#include <optional>
#include <string>
#include <string_view>

namespace g2t::platform {
class Storage;
}
namespace g2t::progress {
struct FinishedGame;
}

namespace g2t::app {

// The server keeps a maximum, so only the best unsent result matters.
// An in-flight POST may finish after a better flight has been queued.
class ScoreQueue {
public:
    // An empty name selects this service's guest record, never sent by next().
    void identify(platform::Storage& storage, std::string_view name);
    // Retry a failed local write before changing identity.
    [[nodiscard]] bool flush(platform::Storage& storage);
    // Only after verified creation and local binding. False means retry later.
    [[nodiscard]] bool take_guest(platform::Storage& storage);
    void               discard_guest(platform::Storage& storage);
    void record(platform::Storage& storage, const progress::FinishedGame& flight, Seconds play_time,
                f32 base);
    [[nodiscard]] std::optional<std::string> next(Seconds now);
    void                           receive(platform::Storage& storage, int status, Seconds now);
    [[nodiscard]] bool             pending() const noexcept { return sent_ != 0; }
    [[nodiscard]] u64              guest_score() const noexcept { return guest_ ? best_ : 0; }
    [[nodiscard]] std::string_view message() const noexcept { return message_; }

private:
    std::string      slot_;
    std::string      body_;
    bool             guest_    = false;
    bool             dirty_    = false;
    u64              best_     = 0;
    u64              sent_     = 0;
    Seconds          retry_at_ = 0;
    std::string_view message_;
};

// Accept only the ordered top ten and the current account's own entry.
[[nodiscard]] std::optional<view::Ranking> read_ranking(std::string_view body,
                                                        std::string_view name);

} // namespace g2t::app

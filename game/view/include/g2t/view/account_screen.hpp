#pragma once

#include <g2t/core/fixed_queue.hpp>
#include <g2t/ui/buttons.hpp>
#include <g2t/ui/layout.hpp>
#include <g2t/view/ui_bricks.hpp>

#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace g2t::view {

inline constexpr usize            kLinkCodeDigits       = 6;
inline constexpr usize            kRecoveryDigits       = 8;
inline constexpr usize            kLegacyRecoveryLength = 32;
inline constexpr usize            kUsernameMax          = 16;
inline constexpr std::string_view kUsernameChars =
    "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-";
[[nodiscard]] constexpr bool valid_username(std::string_view text) noexcept {
    return text.size() >= 3 && text.size() <= kUsernameMax &&
           text.find_first_not_of(kUsernameChars) == std::string_view::npos;
}

enum class AccountPage : u8 {
    Home,
    Username,
    Security,
    Create,
    Link,
    Approve,
    RecoveryName,
    Recover,
    LegacyRecover,
    ConfirmRecovery,
    Merge,
    Backup,
    Devices,
    Remove,
    Renew,
    Erase
};

struct RankedScore {
    u64         rank = 0;
    std::string name;
    u64         score = 0;
    std::string username;

    [[nodiscard]] std::string_view label() const noexcept {
        return username.empty() ? name : username;
    }

    friend bool operator==(const RankedScore&, const RankedScore&) = default;
};

struct Ranking {
    RankedScore              me;
    std::vector<RankedScore> top;
};

struct AccountFrame {
    std::optional<Ranking>   ranking;
    std::string_view         ranking_status;
    std::string_view         score_status;
    u64                      guest_score = 0;
    AccountPage              page        = AccountPage::Home;
    bool                     busy        = false;
    std::string_view         message;
    std::string_view         sync;
    std::string              name;
    std::string              username;
    bool                     can_manage = false;
    bool                     uppercase  = false;
    bool                     numbers    = false;
    std::string              self;
    std::vector<std::string> devices;
    usize                    selected = 0;
    std::string              recovery_name;
    std::string              code; // temporary, only on the relevant page
};

enum class AccountAction : u8 {
    Back,
    Refresh,
    Ranking,
    Username,
    Shift,
    Numbers,
    Security,
    Create,
    Link,
    Approve,
    Recover,
    LegacyRecover,
    Devices,
    Previous,
    Next,
    Remove,
    Renew,
    Erase,
    Digit,
    Undo,
    Confirm
};

struct AccountInput {
    AccountAction action;
    char          digit = 0;
};

class AccountScreen {
public:
    explicit AccountScreen(ui::Font font) : font_(std::move(font)) {}
    [[nodiscard]] ScreenInput                 feed(const input::Event& event) noexcept;
    [[nodiscard]] std::optional<AccountInput> take() noexcept;
    void build(ui::Batch& batch, const ui::Screen& screen, const AccountFrame* frame,
               bool ranking = false) noexcept;

private:
    void build_ranking(ui::Batch& batch, const ui::Screen& screen,
                       const AccountFrame& frame) noexcept;

    ui::Font                     font_;
    ui::Buttons                  buttons_;
    std::array<ui::Buttons, 2>   keypad_;
    FixedQueue<AccountInput, 32> input_;
    std::string_view             keys_;
    bool                         editing_ = false;
    bool                         active_  = false;
    bool                         home_    = false;
};

} // namespace g2t::view

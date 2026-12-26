#pragma once

#include <g2t/ui/buttons.hpp>
#include <g2t/ui/layout.hpp>
#include <g2t/view/ui_bricks.hpp>

#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace g2t::view {

enum class AccountPage : u8 {
    Home,
    Ranking,
    Security,
    Create,
    Link,
    Approve,
    Recover,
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
    AccountPage              page = AccountPage::Home;
    bool                     busy = false;
    std::string_view         message;
    std::string_view         sync;
    std::string              name;
    std::string              self;
    std::vector<std::string> devices;
    usize                    selected = 0;
    std::string              code; // temporary, only on the relevant page
};

enum class AccountAction : u8 {
    Back,
    Refresh,
    Ranking,
    Security,
    Create,
    Link,
    Approve,
    Recover,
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
    [[nodiscard]] std::optional<AccountInput> take() noexcept { return std::exchange(input_, {}); }
    void build(ui::Batch& batch, const ui::Screen& screen, const AccountFrame* frame) noexcept;

private:
    ui::Font                    font_;
    ui::Buttons                 buttons_;
    ui::Buttons                 keypad_;
    std::optional<AccountInput> input_;
    bool                        active_ = false;
    bool                        home_   = false;
};

} // namespace g2t::view

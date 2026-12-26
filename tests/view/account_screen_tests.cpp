#include <g2t/view/account_screen.hpp>

#include <doctest/doctest.h>
#include <support/ui_data.hpp>

#include <memory>

using namespace g2t;

TEST_CASE(
    "account: all recovery keys respond inside a small safe area, submit waits for 32 digits") {
    const auto          batch = std::make_unique<ui::Batch>();
    view::AccountScreen menu(testing::game_font().font);
    view::AccountFrame  frame;
    frame.page = view::AccountPage::Recover;

    for (const Vec2 size : {Vec2{320, 568}, Vec2{568, 320}}) {
        const auto screen =
            ui::Screen::of(size, 1, {{0.05f, 0.07f}, {0.95f, 0.93f}}, view::kUiStyle.scale);
        const auto touch = [&](Vec2 at) {
            for (auto type : {input::EventType::PointerDown, input::EventType::PointerUp}) {
                static_cast<void>(menu.feed({.type     = type,
                                             .kind     = input::PointerKind::Touch,
                                             .pointer  = 1,
                                             .position = at,
                                             .screen   = size}));
            }
            return menu.take();
        };
        batch->clear();
        frame.code.clear();
        menu.build(*batch, screen, &frame);
        CHECK(batch->dropped() == 0);

        // Hit the drawn buttons, without repeating the layout algorithm.
        std::string digits;
        Vec2        submit;
        for (const auto& quad : batch->quads()) {
            if (quad.sheen <= 0) {
                continue;
            }
            const auto center = quad.rect.center();
            CHECK(screen.safe.contains(center));
            submit           = screen.normalized(quad.rect).center();
            const auto input = touch(submit);
            if (input && input->action == view::AccountAction::Digit) {
                digits.push_back(input->digit);
            }
        }
        CHECK(digits == "0123456789abcdef");
        CHECK_FALSE(touch(submit));
        frame.code = digits + digits;
        batch->clear();
        menu.build(*batch, screen, &frame);
        const auto pressed = touch(submit);
        CHECK((pressed && pressed->action == view::AccountAction::Confirm));
    }
}

TEST_CASE("ranking: the top ten, personal rank, refresh and back fit a small safe area") {
    const auto          batch = std::make_unique<ui::Batch>();
    view::AccountScreen menu(testing::game_font().font);
    view::AccountFrame  frame;
    frame.name = "ab1234cd";
    frame.ranking.emplace();
    frame.ranking->me = {107245, frame.name, 105100};
    for (u64 rank = 1; rank <= 10; ++rank) {
        frame.ranking->top.push_back({rank, "88888888", 1234567890 - rank});
    }
    for (const Vec2 size : {Vec2{280, 540}, Vec2{568, 280}}) {
        const auto screen =
            ui::Screen::of(size, 1, {{0.05f, 0.07f}, {0.95f, 0.93f}}, view::kUiStyle.scale);
        const auto press = [&](usize position) {
            batch->clear();
            menu.build(*batch, screen, &frame);
            CHECK(batch->dropped() == 0);
            usize index = 0;
            for (const auto& quad : batch->quads()) {
                if (quad.sheen <= 0 || index++ != position) {
                    continue;
                }
                CHECK(screen.safe.contains(quad.rect.center()));
                for (auto type : {input::EventType::PointerDown, input::EventType::PointerUp}) {
                    static_cast<void>(menu.feed({.type     = type,
                                                 .kind     = input::PointerKind::Touch,
                                                 .pointer  = 1,
                                                 .position = screen.normalized(quad.rect).center(),
                                                 .screen   = size}));
                }
            }
            return menu.take();
        };
        frame.page      = view::AccountPage::Home;
        const auto open = press(0);
        CHECK((open && open->action == view::AccountAction::Ranking));
        frame.page        = view::AccountPage::Ranking;
        const auto update = press(1);
        CHECK((update && update->action == view::AccountAction::Ranking));
        const auto back = press(0);
        CHECK((back && back->action == view::AccountAction::Back));
    }
}

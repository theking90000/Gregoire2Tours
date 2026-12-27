#include <g2t/view/account_screen.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/ui_data.hpp>

#include <algorithm>
#include <memory>

using namespace g2t;

TEST_CASE("account: keypads fit a small safe area and submit only complete codes") {
    const auto          batch = std::make_unique<ui::Batch>();
    view::AccountScreen menu(testing::game_font().font);
    view::AccountFrame  frame;
    std::string         keys;
    std::string         code;
    SUBCASE("six decimal digits for device linking") {
        frame.page = view::AccountPage::Approve;
        keys       = "0123456789";
        code       = "001234";
    }
    SUBCASE("eight decimal digits for recovery with a username") {
        frame.page          = view::AccountPage::Recover;
        frame.recovery_name = "WWWWWWWWWWWWWWWW";
        keys                = "0123456789";
        code                = "00123456";
    }
    SUBCASE("32 hexadecimal digits for legacy recovery") {
        frame.page = view::AccountPage::LegacyRecover;
        keys       = "0123456789abcdef";
        code       = keys + keys;
    }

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
        CHECK(digits == keys);
        CHECK_FALSE(touch(submit));
        const auto can_submit = [&](const std::string& value) {
            frame.code = value;
            batch->clear();
            menu.build(*batch, screen, &frame);
            const auto pressed = touch(submit);
            return pressed && pressed->action == view::AccountAction::Confirm;
        };
        CHECK_FALSE(can_submit(code.substr(1)));
        CHECK(can_submit(code));
        CHECK_FALSE(can_submit(code + "56"));
    }
}

TEST_CASE("ranking: the top ten, personal rank, refresh and back fit a small safe area") {
    const auto          batch = std::make_unique<ui::Batch>();
    view::AccountScreen menu(testing::game_font().font);
    view::AccountFrame  frame;
    frame.ranking.emplace();
    SUBCASE("a full board with the widest legal names, ten-digit scores and a network message") {
        frame.name           = "ab1234cd";
        frame.ranking->me    = {107245, frame.name, 1051009782, "Le-Pilote_123456"};
        frame.ranking_status = "Classement indisponible.";
        for (u64 rank = 1; rank <= 10; ++rank) {
            frame.ranking->top.push_back({rank, "88888888", 1234567890 - rank, "WWWWWWWWWWWWWWWW"});
        }
    }
    SUBCASE("a guest looking at a podium and one more score") {
        for (u64 rank = 1; rank <= 4; ++rank) {
            frame.ranking->top.push_back({rank, "88888888", 112233 - rank, "Pilote"});
        }
    }
    SUBCASE("a guest before the first score") {
    }
    SUBCASE("a guest with a complete ten-digit flight to submit at signup") {
        frame.can_manage  = true;
        frame.guest_score = 1234567890;
    }
    SUBCASE("the first submission is waiting for the network") {
        frame.name        = "ab1234cd";
        frame.ranking->me = {0, frame.name, 0, "WWWWWWWWWWWWWWWW"};
        frame.ranking->top.push_back({1, "88888888", 12000, "Pilote"});
        frame.score_status = "Hors ligne. Score en attente.";
    }
    for (const Vec2 size : {Vec2{280, 540}, Vec2{568, 280}}) {
        const auto screen =
            ui::Screen::of(size, 1, {{0.05f, 0.07f}, {0.95f, 0.93f}}, view::kUiStyle.scale);
        batch->clear();
        const auto allocations = testing::allocation_count();
        menu.build(*batch, screen, &frame, true);
        CHECK(testing::allocation_count() == allocations);
        CHECK(batch->dropped() == 0);
        // Text, medals and buttons stay inside the inset safe area.
        CHECK(std::ranges::all_of(batch->quads(), [&](const ui::Quad& quad) {
            return screen.safe.contains(quad.rect.center());
        }));
        CHECK(menu.feed({.type = input::EventType::KeyDown, .key = input::Key::Escape}).intent ==
              view::FlowIntent::Back);
        const auto press = [&](usize position) {
            batch->clear();
            menu.build(*batch, screen, &frame, true);
            CHECK(batch->dropped() == 0);
            usize index = 0;
            for (const auto& quad : batch->quads()) {
                if (quad.sheen <= 0 || index++ != position) {
                    continue;
                }
                CHECK(screen.safe.contains(quad.rect.center()));
                for (auto type : {input::EventType::PointerDown, input::EventType::PointerUp}) {
                    const auto response =
                        menu.feed({.type     = type,
                                   .kind     = input::PointerKind::Touch,
                                   .pointer  = 1,
                                   .position = screen.normalized(quad.rect).center(),
                                   .screen   = size});
                    if (index == 1 && type == input::EventType::PointerUp) {
                        CHECK(response.intent == view::FlowIntent::Back);
                    }
                }
            }
            return menu.take();
        };
        const auto update = press(1);
        CHECK((update && update->action == view::AccountAction::Ranking));
        const auto back = press(0);
        CHECK_FALSE(back);
    }
}

TEST_CASE("account: a username fits the small safe area and accepts typed characters in order") {
    const auto          batch = std::make_unique<ui::Batch>();
    view::AccountScreen menu(testing::game_font().font);
    view::AccountFrame  frame;
    frame.page = view::AccountPage::Username;
    for (const Vec2 size : {Vec2{280, 540}, Vec2{568, 280}}) {
        const auto screen =
            ui::Screen::of(size, 1, {{0.05f, 0.07f}, {0.95f, 0.93f}}, view::kUiStyle.scale);
        bool       can_submit = false;
        const auto keys       = [&] {
            can_submit = false;
            batch->clear();
            menu.build(*batch, screen, &frame);
            CHECK(batch->dropped() == 0);
            std::string digits;
            for (const auto& quad : batch->quads()) {
                if (quad.sheen <= 0) {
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
                if (const auto input = menu.take();
                    input && input->action == view::AccountAction::Digit) {
                    digits.push_back(input->digit);
                } else if (input && input->action == view::AccountAction::Confirm) {
                    can_submit = true;
                }
            }
            return digits;
        };
        frame.code.clear();
        frame.numbers   = false;
        frame.uppercase = false;
        CHECK(keys() == "azertyuiopqsdfghjklmwxcvbn_-");
        CHECK_FALSE(can_submit);
        frame.code      = "Az";
        frame.uppercase = true;
        CHECK(keys() == "AZERTYUIOPQSDFGHJKLMWXCVBN_-");
        CHECK_FALSE(can_submit);
        frame.code    = "Az0";
        frame.numbers = true;
        CHECK(keys() == "1234567890_-");
        CHECK(can_submit);
        frame.code = "Pilote_123456789";
        CHECK(keys().empty());
        CHECK(can_submit);
        for (auto c : std::string_view("Az0_-")) {
            CHECK(menu.feed({.type = input::EventType::Character, .character = static_cast<u32>(c)})
                      .claimed);
        }
        for (auto c : std::string_view("Az0_-")) {
            const auto next = menu.take();
            CHECK((next && next->action == view::AccountAction::Digit && next->digit == c));
        }
        CHECK(menu.feed({.type = input::EventType::KeyDown, .key = input::Key::Backspace}).claimed);
        const auto undo = menu.take();
        CHECK((undo && undo->action == view::AccountAction::Undo));
        CHECK(menu.feed({.type = input::EventType::KeyDown, .key = input::Key::Enter}).claimed);
        const auto submit = menu.take();
        CHECK((submit && submit->action == view::AccountAction::Confirm));
    }
}

TEST_CASE("account: queued keyboard input cannot accept the registration notice") {
    const auto          batch = std::make_unique<ui::Batch>();
    view::AccountScreen menu(testing::game_font().font);
    view::AccountFrame  frame;
    frame.page = view::AccountPage::Username;
    frame.code = "WWWWWWWWWWWWWWWW";
    const auto screen =
        ui::Screen::of({280, 540}, 1, {{0.05f, 0.07f}, {0.95f, 0.93f}}, view::kUiStyle.scale);
    menu.build(*batch, screen, &frame);
    const input::Event enter{.type = input::EventType::KeyDown, .key = input::Key::Enter};
    CHECK(menu.feed(enter).claimed);
    CHECK(menu.feed(enter).claimed);
    const auto next = menu.take();
    REQUIRE((next && next->action == view::AccountAction::Confirm));
    frame.page = view::AccountPage::Create;
    batch->clear();
    menu.build(*batch, screen, &frame);
    CHECK_FALSE(menu.take());
    CHECK(batch->dropped() == 0);
    CHECK(std::ranges::all_of(batch->quads(), [&](const ui::Quad& quad) {
        return screen.safe.contains(quad.rect.center());
    }));
    CHECK(menu.feed({.type = input::EventType::KeyDown, .key = input::Key::Escape}).claimed);
    const auto back = menu.take();
    CHECK((back && back->action == view::AccountAction::Back));
}

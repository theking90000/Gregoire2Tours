#include <g2t/view/menu_style.hpp>
#include <g2t/view/ui_style.hpp>

#include <doctest/doctest.h>

using namespace g2t;
using view::kMenuStyle;

// The values themselves are checked against MENU_STYLE by
// tools/ui/tests/style-cpp.test.mjs; these are the rules they must keep.

TEST_CASE("menu style: 3, 2, 1 and « Go ! » take about 1.5 s (C13, decision 7)") {
    CHECK(4.0f * kMenuStyle.countdown.step == doctest::Approx(1.5f));
    CHECK(kMenuStyle.countdown.pop.duration < kMenuStyle.countdown.step);
    CHECK(kMenuStyle.countdown.pop.ease == anim::Ease::BackOut);
}

TEST_CASE("menu style: buttons are big enough to touch, text never too small (guide)") {
    CHECK(kMenuStyle.button.size >= 44.0f);
    CHECK(kMenuStyle.top_bar.height >= 44.0f);
    CHECK(kMenuStyle.label.size >= 18.0f);
    CHECK(kMenuStyle.body.size >= 18.0f);
    // The title's outline stays within the atlas's margin (0.16 em, C12).
    CHECK(kMenuStyle.title.outline.width < 0.16f);
}

TEST_CASE("menu style: the blue button is the pause button's (C12)") {
    CHECK(kMenuStyle.button.colors.blue.top == view::kUiStyle.pause.top);
    CHECK(kMenuStyle.button.colors.blue.bottom == view::kUiStyle.pause.bottom);
    CHECK(kMenuStyle.button.colors.blue.border == view::kUiStyle.pause.border.color);
}

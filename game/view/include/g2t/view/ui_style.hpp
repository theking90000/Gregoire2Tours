#pragma once

#include <g2t/core/math/vec.hpp>
#include <g2t/core/types.hpp>
#include <g2t/ui/layout.hpp>

#include <string_view>

namespace g2t::view {

// The interface's charter (C12, decision 1), as the game reads it. Its
// source is UI_STYLE in tools/ui/style.mjs, where the gallery's mock-up
// draws it: this is a copy, member for member in snake_case, colours as
// 0xRRGGBB (sRGB, decision 12) and opacities in [0, 1]. Lengths are points
// at the layout scale 1 (×Screen::scale); text outlines and shadows are em.
// tools/ui/tests/style-cpp.test.mjs fails as soon as the two differ: change
// style.mjs first, then this.
struct UiStyle {
    struct Outline {
        u32 color = 0;
        f32 width = 0.0f;
    };
    struct FadedOutline {
        u32 color   = 0;
        f32 opacity = 1.0f;
        f32 width   = 0.0f;
    };
    struct Tint {
        u32 color   = 0;
        f32 opacity = 1.0f;
    };
    struct DropShadow {
        u32 color   = 0;
        f32 opacity = 1.0f;
        f32 offset  = 0.0f; // down
        f32 blur    = 0.0f;
    };
    // A brief swelling: ×(1 + amount) at its height, over `duration`.
    struct Bump {
        f32 amount   = 0.0f;
        f32 duration = 0.0f; // s
    };

    struct TextShadow {
        u32  color   = 0;
        f32  opacity = 1.0f;
        Vec2 offset{};
        f32  softness = 0.0f;
    };
    struct Text {
        u32        color = 0;
        Outline    outline{};
        TextShadow shadow{};
    };
    struct Pill {
        u32          top     = 0;
        u32          bottom  = 0;
        f32          opacity = 1.0f;
        FadedOutline border{};
        DropShadow   shadow{};
    };
    struct Multiplier {
        f32  size  = 0.0f;
        u32  color = 0;
        f32  gap   = 0.0f;
        Bump bump{};
    };
    struct Star {
        f32     size   = 0.0f;
        f32     inner  = 0.5f;
        u32     top    = 0;
        u32     bottom = 0;
        Outline outline{};
        f32     gap = 0.0f;
    };
    struct Score {
        f32        height         = 0.0f;
        f32        padding        = 0.0f;
        f32        min_width      = 0.0f;
        f32        size           = 0.0f;
        bool       tabular_digits = true;
        Multiplier multiplier{};
        Star       star{};
    };
    struct CoinIcon {
        f32     size   = 0.0f;
        u32     rim    = 0;
        u32     disc   = 0;
        u32     groove = 0;
        u32     star   = 0;
        Outline outline{};
        f32     offset = 0.0f; // along x, from the padding
    };
    struct Coins {
        f32      height    = 0.0f;
        f32      padding   = 0.0f;
        f32      min_width = 0.0f;
        f32      size      = 0.0f;
        f32      gap       = 0.0f;
        Bump     bump{};
        CoinIcon icon{};
    };
    struct Bars {
        f32          width  = 0.0f;
        f32          height = 0.0f;
        f32          gap    = 0.0f;
        f32          radius = 0.0f;
        u32          color  = 0;
        FadedOutline outline{};
    };
    struct PauseButton {
        f32        size   = 0.0f;
        f32        radius = 0.0f;
        u32        top    = 0;
        u32        bottom = 0;
        Outline    border{};
        Tint       sheen{};
        Outline    outline{};
        DropShadow shadow{};
        Bars       bars{};
    };
    struct Gradient {
        u32 top    = 0;
        u32 bottom = 0;
    };
    struct PowerUpFace {
        Outline    border{};
        Outline    outline{};
        DropShadow shadow{};
        Tint       spent{};
    };
    struct Symbol {
        f32     size  = 0.0f;
        u32     color = 0;
        Outline outline{};
    };
    struct Blink {
        f32 last   = 0.0f; // s
        f32 period = 1.0f; // s
        f32 low    = 0.0f;
    };
    // By power-up, in world::PowerUp's order.
    struct PowerUpKinds {
        Gradient afterburner{};
        Gradient magnet{};
        Gradient times_two{};
        Gradient super_jump{};
        Gradient shield{};
    };
    struct PowerUps {
        u32          slots = 0;
        f32          size  = 0.0f;
        f32          gap   = 0.0f;
        FadedOutline outline{};
        PowerUpFace  face{};
        Symbol       symbol{};
        Blink        blink{};
        PowerUpKinds kinds{};
    };
    struct Pulse {
        f32 amount = 0.0f;
        f32 period = 1.0f; // s
    };
    struct Tutorial {
        u32 ivory      = 0;
        u32 ink        = 0;
        u32 sun        = 0;
        u32 amber      = 0;
        f32 portrait   = 0.0f;
        f32 landscape  = 0.0f;
        f32 size       = 0.0f;
        f32 input_size = 0.0f;
        f32 leading    = 0.0f;
        f32 gap        = 0.0f;
        f32 arrow      = 0.0f;
        f32 stroke     = 0.0f;
        f32 relief     = 0.0f;
        f32 travel     = 0.0f;
        f32 finger     = 0.0f;
        f32 enter      = 0.0f;
        f32 period     = 0.0f;
    };
    struct Resume {
        Tint             dim{};
        std::string_view text;
        f32              size = 0.0f;
        Pulse            pulse{};
    };

    std::string_view font;
    ui::ScaleRule    scale{};
    f32              margin = 0.0f;
    f32              gap    = 0.0f;
    Text             text{};
    Pill             pill{};
    Score            score{};
    Coins            coins{};
    PauseButton      pause{};
    PowerUps         power_ups{};
    Tutorial         tutorial{};
    Resume           resume{};
};

// clang-format off
inline constexpr UiStyle kUiStyle{
    .font = "titan-one",
    .scale = {.reference = 390.0f, .min = 0.85f, .max = 1.6f},
    .margin = 12.0f,
    .gap = 8.0f,
    .text = {
        .color = 0xFFFFFF,
        .outline = {.color = 0x0E1A36, .width = 0.1f},
        .shadow = {.color = 0x06102A, .opacity = 0.45f, .offset = {0.0f, 0.06f}, .softness = 0.04f},
    },
    .pill = {
        .top = 0x243F78,
        .bottom = 0x0E1B3A,
        .opacity = 0.72f,
        .border = {.color = 0x0A1530, .opacity = 0.6f, .width = 1.5f},
        .shadow = {.color = 0x000000, .opacity = 0.18f, .offset = 2.0f, .blur = 4.0f},
    },
    .score = {
        .height = 52.0f,
        .padding = 16.0f,
        .min_width = 156.0f,
        .size = 36.0f,
        .tabular_digits = true,
        .multiplier = {.size = 24.0f, .color = 0xFFD43B, .gap = 10.0f,
                       .bump = {.amount = 0.25f, .duration = 0.3f},},
        .star = {
            .size = 24.0f,
            .inner = 0.5f,
            .top = 0xFFE45C,
            .bottom = 0xF5A40E,
            .outline = {.color = 0x7A3F00, .width = 2.0f},
            .gap = 4.0f,
        },
    },
    .coins = {
        .height = 42.0f,
        .padding = 12.0f,
        .min_width = 104.0f,
        .size = 28.0f,
        .gap = 8.0f,
        .bump = {.amount = 0.3f, .duration = 0.25f},
        .icon = {
            .size = 30.0f,
            .rim = 0xFFDC2E,
            .disc = 0xF2A51C,
            .groove = 0xC85A12,
            .star = 0xFFF6A8,
            .outline = {.color = 0x6E3A05, .width = 2.0f},
            .offset = -2.0f,
        },
    },
    .pause = {
        .size = 52.0f,
        .radius = 14.0f,
        .top = 0x47AEFF,
        .bottom = 0x1F6FE5,
        .border = {.color = 0xE3F3FF, .width = 3.0f},
        .sheen = {.color = 0xFFFFFF, .opacity = 0.28f},
        .outline = {.color = 0x0E1A36, .width = 1.5f},
        .shadow = {.color = 0x000000, .opacity = 0.22f, .offset = 3.0f, .blur = 4.0f},
        .bars = {
            .width = 7.0f,
            .height = 22.0f,
            .gap = 7.0f,
            .radius = 2.5f,
            .color = 0xFFFFFF,
            .outline = {.color = 0x0E1A36, .opacity = 0.5f, .width = 1.0f},
        },
    },
    .power_ups = {
        .slots = 5,
        .size = 44.0f,
        .gap = 8.0f,
        .outline = {.color = 0xFFFFFF, .opacity = 0.25f, .width = 1.5f},
        .face = {
            .border = {.color = 0xFFFFFF, .width = 2.5f},
            .outline = {.color = 0x0E1A36, .width = 1.5f},
            .shadow = {.color = 0x000000, .opacity = 0.22f, .offset = 2.0f, .blur = 3.0f},
            .spent = {.color = 0x0E1A36, .opacity = 0.55f},
        },
        .symbol = {.size = 22.0f, .color = 0xFFFFFF, .outline = {.color = 0x0E1A36, .width = 1.5f}},
        .blink = {.last = 2.0f, .period = 0.3f, .low = 0.3f},
        .kinds = {
            .afterburner = {.top = 0xFFB14D, .bottom = 0xFF7A1A},
            .magnet = {.top = 0xFF6B6E, .bottom = 0xF0263A},
            .times_two = {.top = 0xB87DFF, .bottom = 0x8C3BF0},
            .super_jump = {.top = 0x8EF56B, .bottom = 0x2FCC4A},
            .shield = {.top = 0x71B2FF, .bottom = 0x2C74F0},
        },
    },
    .tutorial = {
        .ivory = 0xFFF7DC, .ink = 0x340E25, .sun = 0xFFE565, .amber = 0xFFB336,
        .portrait = 0.34f, .landscape = 0.38f, .size = 32.0f, .input_size = 21.0f, .leading = 32.0f,
        .gap = 14.0f, .arrow = 68.0f, .stroke = 3.5f, .relief = 2.5f,
        .travel = 18.0f, .finger = 38.0f, .enter = 0.18f, .period = 1.35f,
    },
    .resume = {
        .dim = {.color = 0x081226, .opacity = 0.45f},
        .text = "Touchez pour reprendre",
        .size = 30.0f,
        .pulse = {.amount = 0.05f, .period = 1.2f},
    },
};
// clang-format on

// The shader's sheen lightens towards white (ui::BoxStyle::sheen): its
// colour is not a parameter.
static_assert(kUiStyle.pause.sheen.color == 0xFFFFFF, "the sheen of ui.glsl is white");

} // namespace g2t::view

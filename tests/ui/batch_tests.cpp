#include <g2t/ui/batch.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/approx.hpp>
#include <support/ui_data.hpp>

#include <memory>

using namespace g2t;
using testing::game_font;
using testing::near;

namespace {

constexpr ui::Rgba kWhite = ui::rgba(0xFFFFFF);
constexpr ui::Rgba kInk   = ui::rgba(0x0E1A36);

[[nodiscard]] ui::QuadKind kind_of(const ui::Quad& quad) {
    return static_cast<ui::QuadKind>(static_cast<u8>(quad.kind));
}

} // namespace

TEST_CASE("ui colours: a #RRGGBB code and an opacity, as the screen shows them") {
    CHECK(ui::rgba(0x243F78) == ui::Rgba{0x24, 0x3F, 0x78, 255});
    CHECK(ui::rgba(0x243F78, 0.72f).a == 184);
    CHECK(ui::rgba(0xFFFFFF, 0.0f).a == 0);
    CHECK(ui::rgba(0xFFFFFF, 2.0f).a == 255); // clamped
    static_assert(ui::rgba(0x0A1530, 0.6f) == ui::Rgba{0x0A, 0x15, 0x30, 153});
}

TEST_CASE("batch: a box's quad reaches its outline and its shadow") {
    ui::Batch batch;
    batch.box({.min = {10.0f, 20.0f}, .max = {110.0f, 72.0f}},
              {
                  .top     = ui::rgba(0x47AEFF),
                  .bottom  = ui::rgba(0x1F6FE5),
                  .radius  = 14.0f,
                  .border  = {.width = 3.0f, .color = kWhite},
                  .outline = {.width = 1.5f, .color = kInk},
                  .shadow  = {.offset = 3.0f, .blur = 4.0f, .color = ui::rgba(0, 0.22f)},
                  .sheen   = 0.28f,
              });
    REQUIRE(batch.quads().size() == 1);
    const ui::Quad& quad = batch.quads()[0];
    CHECK(kind_of(quad) == ui::QuadKind::Box);
    CHECK(near(quad.half, Vec2{50.0f, 26.0f}));
    // The shadow reaches furthest (3 + 4), plus the anti-aliased edge.
    const f32 grow = 3.0f + 4.0f + 2.0f;
    CHECK(near(quad.rect.min, Vec2{10.0f - grow, 20.0f - grow}));
    CHECK(near(quad.rect.max, Vec2{110.0f + grow, 72.0f + grow}));
    CHECK(near(quad.local.min, Vec2{-50.0f - grow, -26.0f - grow}));
    CHECK(quad.params == Vec4{14.0f, 3.0f, 3.0f, 4.0f});
    CHECK(quad.outline == 1.5f);
    CHECK(quad.sheen == doctest::Approx(0.28f));
    CHECK(quad.colors[0] == ui::rgba(0x47AEFF));
    CHECK(quad.colors[2] == kWhite);
    CHECK(quad.colors[4] == kInk);
}

TEST_CASE("batch: a pie is a square quad, its share kept between 0 and 1") {
    ui::Batch batch;
    batch.pie({40.0f, 30.0f}, 20.0f, 0.25f,
              {
                  .top     = kWhite,
                  .bottom  = kWhite,
                  .spent   = kInk,
                  .border  = {2.0f, kWhite},
                  .outline = {1.0f, kInk},
              });
    batch.pie({40.0f, 30.0f}, 20.0f, 3.0f, {});
    REQUIRE(batch.quads().size() == 2);
    const ui::Quad& pie = batch.quads()[0];
    CHECK(kind_of(pie) == ui::QuadKind::Pie);
    CHECK(near(pie.half, Vec2{10.0f, 10.0f}));
    CHECK(near(pie.rect.center(), Vec2{40.0f, 30.0f}));
    CHECK(pie.params.x == 0.25f);
    CHECK(pie.params.y == 2.0f);
    CHECK(pie.outline == 1.0f);
    CHECK(pie.colors[2] == kInk);
    CHECK(batch.quads()[1].params.x == 1.0f);
}

TEST_CASE("batch: stars and coins are square quads around their centre") {
    ui::Batch batch;
    batch.star({50.0f, 40.0f}, 24.0f,
               {.top = kWhite, .bottom = kInk, .inner = 0.5f, .outline = {2.0f, kInk}});
    batch.coin(
        {80.0f, 40.0f}, 30.0f,
        {.rim = kWhite, .disc = kWhite, .groove = kInk, .star = kWhite, .outline = {2.0f, kInk}});
    REQUIRE(batch.quads().size() == 2);
    const ui::Quad& star = batch.quads()[0];
    CHECK(kind_of(star) == ui::QuadKind::Star);
    CHECK(near(star.half, Vec2{12.0f, 12.0f}));
    CHECK(near(star.rect.center(), Vec2{50.0f, 40.0f}));
    CHECK(star.params.x == 0.5f);
    CHECK(star.colors[2] == kInk);
    const ui::Quad& coin = batch.quads()[1];
    CHECK(kind_of(coin) == ui::QuadKind::Coin);
    CHECK(near(coin.rect.size(), Vec2{34.0f, 34.0f}));
    CHECK(coin.outline == 2.0f);
}

TEST_CASE("batch: text in two passes, outlines and shadows first, then fills") {
    const ui::Font&     font = game_font().font;
    ui::Batch           batch;
    const ui::TextStyle style{
        .size    = 36.0f,
        .color   = kWhite,
        .outline = {.width = 0.1f, .color = kInk},
        .shadow  = {.offset = {0.0f, 0.06f}, .softness = 0.04f, .color = ui::rgba(0x06102A, 0.45f)},
    };
    const f32 width = batch.text(font, "A A", {100.0f, 200.0f}, style);
    CHECK(width == doctest::Approx(ui::measure(font, "A A", 36.0f)));
    // The space has no ink: two glyphs, twice.
    REQUIRE(batch.quads().size() == 4);
    for (usize i = 0; i < 4; ++i) {
        CHECK(kind_of(batch.quads()[i]) == ui::QuadKind::Glyph);
    }
    CHECK(batch.quads()[0].colors[0] == ui::kClear); // behind: no fill
    CHECK(batch.quads()[1].colors[1] == kInk);
    CHECK(batch.quads()[2].colors[0] == kWhite); // in front: the fill only
    CHECK(batch.quads()[3].colors[1] == ui::kClear);

    // Outline and shadow in the atlas's texels (48 an em).
    const ui::Quad& first = batch.quads()[0];
    CHECK(first.outline == doctest::Approx(0.1f * 48.0f));
    CHECK(near(Vec2{first.params.x, first.params.y}, Vec2{0.0f, 0.06f * 48.0f}));
    CHECK(first.params.z == doctest::Approx(0.04f * 48.0f));

    // The glyph's quad, from the pen on the baseline (y down on screen).
    const ui::Glyph& a = font.glyph('A');
    CHECK(near(first.rect.min,
               Vec2{100.0f + (a.bounds.left * 36.0f), 200.0f - (a.bounds.top * 36.0f)}, 1e-3f));
    CHECK(near(first.rect.max,
               Vec2{100.0f + (a.bounds.right * 36.0f), 200.0f - (a.bounds.bottom * 36.0f)}, 1e-3f));
    CHECK(first.local == a.uv);
    CHECK(batch.quads()[1].rect.min.x ==
          doctest::Approx(first.rect.min.x + ui::measure(font, "A ", 36.0f)));
}

TEST_CASE("batch: text without outline nor shadow is a single pass") {
    const ui::Font& font = game_font().font;
    ui::Batch       batch;
    static_cast<void>(batch.text(font, "123", {0.0f, 50.0f}, {.size = 20.0f, .color = kWhite}));
    CHECK(batch.quads().size() == 3);
    batch.clear();
    const f32 width =
        batch.text(font, "123", {0.0f, 50.0f}, {.size = 20.0f, .digits = ui::Digits::Tabular});
    CHECK(batch.quads().empty()); // nothing to see, still measured
    CHECK(width == doctest::Approx(3.0f * font.digit_advance() * 20.0f));
}

TEST_CASE("batch: an icon is a quad around its centre, its outline and edge included") {
    ui::Batch batch;
    batch.icon(ui::Icon::Gear, {60.0f, 30.0f}, {28.0f, 28.0f},
               {.top = kWhite, .bottom = kWhite, .outline = {.width = 1.5f, .color = kInk}});
    batch.icon(ui::Icon::Ribbon, {100.0f, 80.0f}, {160.0f, 30.0f},
               {.top = ui::rgba(0x47AEFF), .bottom = ui::rgba(0x1F6FE5)});
    REQUIRE(batch.quads().size() == 2);
    const ui::Quad& gear = batch.quads()[0];
    CHECK(kind_of(gear) == ui::QuadKind::Icon);
    CHECK(gear.params.x == static_cast<f32>(ui::Icon::Gear));
    CHECK(near(gear.half, Vec2{14.0f, 14.0f}));
    CHECK(near(gear.rect.size(), Vec2{28.0f + 7.0f, 28.0f + 7.0f})); // 1.5 + 2 each side
    CHECK(near(gear.local.min, Vec2{-17.5f, -17.5f}));
    CHECK(gear.outline == 1.5f);
    CHECK(gear.colors[2] == kInk);
    // The ribbon keeps its proportions.
    const ui::Quad& ribbon = batch.quads()[1];
    CHECK(ribbon.params.x == static_cast<f32>(ui::Icon::Ribbon));
    CHECK(near(ribbon.half, Vec2{80.0f, 15.0f}));
    CHECK(near(ribbon.rect.center(), Vec2{100.0f, 80.0f}));
}

TEST_CASE("batch: a gradient fill runs down the capitals, from `color` to `bottom`") {
    const ui::Font& font = game_font().font;
    ui::Batch       batch;
    const ui::Rgba  yellow = ui::rgba(0xFFE45C);
    const ui::Rgba  orange = ui::rgba(0xFF8A1F);
    static_cast<void>(
        batch.text(font, "H", {0.0f, 100.0f}, {.size = 50.0f, .color = yellow, .bottom = orange}));
    REQUIRE(batch.quads().size() == 1); // a fill, nothing behind
    const ui::Quad&  quad = batch.quads()[0];
    const ui::Glyph& h    = font.glyph('H');
    const f32        cap  = font.metrics().cap_height;
    CHECK(quad.colors[0] == yellow);
    CHECK(quad.colors[3] == orange);
    // 0 at the capitals' top, 1 on the baseline: the quad, with its margin,
    // reaches a little beyond both.
    CHECK(quad.half.x == doctest::Approx((cap - h.bounds.top) / cap));
    CHECK(quad.half.y == doctest::Approx((cap - h.bounds.bottom) / cap));
    CHECK(quad.half.x < 0.0f);
    CHECK(quad.half.y > 1.0f);

    // Without a bottom colour, a flat fill: nothing in colors[3].
    batch.clear();
    static_cast<void>(batch.text(font, "H", {0.0f, 100.0f}, {.size = 50.0f, .color = yellow}));
    CHECK(batch.quads()[0].colors[3] == ui::kClear);
}

TEST_CASE("batch: what is drawn in rotated() turns about its pivot, and only that") {
    ui::Batch          batch;
    const ui::BoxStyle style{.top = kWhite};
    const Rect         rect{.min = {0.0f, 0.0f}, .max = {10.0f, 10.0f}};
    batch.box(rect, style);
    batch.rotated(0.1f, {50.0f, 60.0f}, [&] {
        batch.box(rect, style);
        batch.rotated(0.0f, {}, [&] { batch.box(rect, style); }); // 0: the turn stays
        batch.rotated(-0.2f, {5.0f, 5.0f}, [&] { batch.box(rect, style); });
        batch.box(rect, style); // back to the first turn
    });
    batch.box(rect, style);
    REQUIRE(batch.quads().size() == 6);
    const auto quads = batch.quads();
    CHECK(quads[0].angle == 0.0f);
    CHECK(quads[1].angle == 0.1f);
    CHECK(near(quads[1].pivot, Vec2{50.0f, 60.0f}));
    CHECK(quads[2].angle == 0.1f);
    CHECK(quads[3].angle == -0.2f);
    CHECK(near(quads[3].pivot, Vec2{5.0f, 5.0f}));
    CHECK(quads[4].angle == 0.1f);
    CHECK(quads[5].angle == 0.0f);
    // The quad itself is laid out as if straight: the shader turns its corners.
    CHECK(quads[1].rect == quads[0].rect);
}

TEST_CASE("batch: quads past its capacity are dropped and counted, until cleared") {
    const auto         batch = std::make_unique<ui::Batch>();
    const ui::BoxStyle style{.top = kWhite};
    for (usize i = 0; i < ui::Batch::kCapacity + 3; ++i) {
        batch->box({.min = {0.0f, 0.0f}, .max = {1.0f, 1.0f}}, style);
    }
    CHECK(batch->quads().size() == ui::Batch::kCapacity);
    CHECK(batch->dropped() == 3);
    batch->clear();
    CHECK(batch->quads().empty());
    CHECK(batch->dropped() == 0);
}

TEST_CASE("batch: a frame's interface never allocates") {
    const ui::Font& font   = game_font().font;
    const auto      batch  = std::make_unique<ui::Batch>();
    const usize     before = testing::allocation_count();
    batch->clear();
    batch->box({.min = {0.0f, 0.0f}, .max = {150.0f, 52.0f}}, {.top = kWhite, .radius = 26.0f});
    batch->star({20.0f, 26.0f}, 24.0f, {.top = kWhite, .bottom = kWhite});
    static_cast<void>(batch->text(font, "×3  48210", {40.0f, 40.0f},
                                  {.size = 36.0f, .color = kWhite, .outline = {0.1f, kInk}}));
    batch->icon(ui::Icon::Trophy, {20.0f, 80.0f}, {28.0f, 28.0f}, {.top = kWhite});
    batch->rotated(0.07f, {100.0f, 100.0f}, [&] {
        static_cast<void>(batch->text(font, "Pause", {60.0f, 120.0f},
                                      {.size = 56.0f, .color = kWhite, .bottom = kInk}));
    });
    CHECK(testing::allocation_count() == before);
    CHECK(batch->quads().size() > 2);
}

TEST_CASE("batch: another batch appended after its quads, turns kept, the overflow counted") {
    const auto hud   = std::make_unique<ui::Batch>();
    const auto title = std::make_unique<ui::Batch>();
    hud->box({.min = {0.0f, 0.0f}, .max = {10.0f, 10.0f}}, {.top = kWhite, .bottom = kWhite});
    title->rotated(0.5f, {5.0f, 5.0f}, [&] {
        title->box({.min = {1.0f, 1.0f}, .max = {4.0f, 4.0f}}, {.top = kInk, .bottom = kInk});
    });
    hud->append(*title);
    REQUIRE(hud->quads().size() == 2);
    CHECK(hud->quads()[1].angle == doctest::Approx(0.5f));
    CHECK(hud->quads()[0].angle == 0.0f);

    const auto full = std::make_unique<ui::Batch>();
    for (usize i = 0; i < ui::Batch::kCapacity; ++i) {
        full->box({.min = {}, .max = {1.0f, 1.0f}}, {.top = kWhite});
    }
    full->append(*title);
    CHECK(full->quads().size() == ui::Batch::kCapacity);
    CHECK(full->dropped() == 1);
}

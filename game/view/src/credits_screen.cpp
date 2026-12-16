#include <g2t/core/math/scalar.hpp>
#include <g2t/ui/color.hpp>
#include <g2t/ui/text.hpp>
#include <g2t/view/credits_screen.hpp>

#include <algorithm>
#include <array>
#include <utility>

namespace g2t::view {
namespace {

constexpr const MenuStyle& kStyle = kMenuStyle;

constexpr ui::ButtonId kBack = 0;
constexpr SquareButton kBackButton{
    .face  = kStyle.button.colors.blue,
    .icon  = ui::Icon::Back,
    .label = "Retour",
};
constexpr std::string_view kTitle = "Crédits";

// The credits (the mock-up's CREDITS, tools/gallery/menus.js): the font's
// credit as the guide writes it, the model's as web/index.html's, the
// music's provenance as assets-src/audio/README.md gives it, the effects
// made by tools/audio, the libraries the game links.
enum class Line : u8 { Body, Label, Heading };
struct Credit {
    Line             kind = Line::Body;
    std::string_view text;
};
constexpr std::array kCredits{
    Credit{Line::Heading, "Police"},
    Credit{Line::Body, "Titan One"},
    Credit{Line::Label, "Rodrigo Fuenzalida"},
    Credit{Line::Label, "SIL Open Font License 1.1"},
    Credit{Line::Body, "Fixel (écran de chargement web)"},
    Credit{Line::Label, "MacPaw · SIL Open Font License 1.1"},
    Credit{Line::Heading, "Modèles 3D"},
    Credit{Line::Body, "« boeing 767 » par 1883"},
    Credit{Line::Label, "CC-BY 4.0 (modifié)"},
    Credit{Line::Heading, "Musiques"},
    Credit{Line::Body, "Menu · Backbeat · Jet-Chase"},
    Credit{Line::Label, "Mashups d'extraits de musiques"},
    Credit{Line::Label, "de Bad Piggies (Rovio)"},
    Credit{Line::Label, "et de Subway Surfers (SYBO)"},
    Credit{Line::Heading, "Effets sonores"},
    Credit{Line::Body, "Fabriqués pour le jeu"},
    Credit{Line::Heading, "Bibliothèques"},
    Credit{Line::Body, "sokol"},
    Credit{Line::Label, "Andre Weissflog · zlib"},
    Credit{Line::Body, "cgltf"},
    Credit{Line::Label, "Johannes Kuhlmann · MIT"},
    Credit{Line::Body, "meshoptimizer"},
    Credit{Line::Label, "Arseny Kapoulkine · MIT"},
    Credit{Line::Body, "stb"},
    Credit{Line::Label, "Sean Barrett · domaine public"},
    Credit{Line::Body, "yyjson"},
    Credit{Line::Label, "YaoYuan · MIT"},
};
// Before them: the game's name, its version.
constexpr std::string_view kGame = "Grégoire2Tours";

[[nodiscard]] constexpr f32 size_of(Line kind) noexcept {
    switch (kind) {
    case Line::Heading: return kStyle.heading.size;
    case Line::Label: return kStyle.label.size;
    case Line::Body: return kStyle.body.size;
    }
    return kStyle.body.size;
}

[[nodiscard]] constexpr u32 color_of(Line kind) noexcept {
    switch (kind) {
    case Line::Heading: return kStyle.heading.color;
    case Line::Label: return kStyle.label.color;
    case Line::Body: return kUiStyle.text.color;
    }
    return kUiStyle.text.color;
}

// A line's room at scale 1: its height, a gap above a heading.
[[nodiscard]] constexpr f32 height_of(Line kind, bool first) noexcept {
    return (size_of(kind) * kStyle.body.line_height) +
           (kind == Line::Heading && !first ? kStyle.heading.gap : 0.0f);
}

// The list's height at scale 1, with or without the version's line.
[[nodiscard]] constexpr f32 credits_height(bool version) noexcept {
    f32 total = height_of(Line::Body, true);
    if (version) {
        total += height_of(Line::Label, false);
    }
    for (const Credit& credit : kCredits) {
        total += height_of(credit.kind, false);
    }
    return total;
}

[[nodiscard]] std::string version_line(std::string_view version) {
    if (version.empty()) {
        return {};
    }
    std::string line = "Version ";
    line.append(version);
    return line;
}

} // namespace

CreditsScreen::CreditsScreen(ui::Font font, std::string_view version, const CreditsTuning& tuning)
    : font_{std::move(font)}, version_{version_line(version)}, tuning_{tuning},
      total_{credits_height(!version.empty())}, scroll_{tuning.scroll} {
}

ScreenInput CreditsScreen::feed(const input::Event& event) noexcept {
    const ui::ButtonResult result = buttons_.feed(event);
    if (result.claimed || clock_.screen != GameScreen::Credits) {
        return {
            .claimed = result.claimed,
            .intent  = result.pressed == kBack ? std::optional{FlowIntent::Back} : std::nullopt,
        };
    }
    return {
        .claimed = scroll_.feed(event, layout_.panel, size_, layout_.scale),
        .intent  = std::nullopt,
    };
}

void CreditsScreen::update(GameScreen screen, GameScreen previous, f32 dt) noexcept {
    clock_.update(screen, previous, dt);
    if (screen == GameScreen::Credits && clock_.time == 0.0f) {
        scroll_.reset(); // each visit starts from the top
    }
    if (screen != GameScreen::Credits) {
        scroll_.release();
    }
    scroll_.update(dt);
}

CreditsLayout CreditsScreen::layout_on(const ui::Screen& screen) const noexcept {
    const f32  scale  = screen.scale;
    const Rect area   = screen.safe;
    const f32  margin = kUiStyle.margin * scale;
    const bool wide   = screen.size.x > screen.size.y;
    const f32  cx =
        wide ? area.min.x + (area.size().x * tuning_.landscape_column_x) : area.center().x;

    CreditsLayout layout{
        .scale      = scale,
        .title_size = kStyle.title.size * scale,
    };
    layout.title = {cx, area.min.y + margin + (layout.title_size * tuning_.title_line)};

    const f32 width =
        std::min(kStyle.panel.width * scale * (wide ? tuning_.wide_width : tuning_.width),
                 area.size().x - (2.0f * margin));
    const f32 pad    = kStyle.panel.padding * scale;
    const f32 size   = square_size(false, scale);
    const f32 hang   = label_hang(font_, false, scale);
    const f32 top    = layout.title.y + (layout.title_size * tuning_.panel_below);
    const f32 bottom = wide ? area.max.y - margin
                            : area.max.y - margin - hang - size - (tuning_.button_below * scale);
    const f32 room   = std::min(bottom - top - (2.0f * pad), tuning_.max_list * scale);
    const f32 list   = std::max(0.0f, std::min(total_ * scale, room));
    layout.panel     = {
        .min = {cx - (width * 0.5f), top},
        .max = {cx + (width * 0.5f), top + list + (2.0f * pad)},
    };
    layout.list = {
        .min = layout.panel.min + Vec2{pad, pad},
        .max = layout.panel.max - Vec2{pad, pad},
    };

    // On a wide screen beside the panel's bottom, upright under it.
    const Vec2 beside{
        layout.panel.max.x + (kStyle.button.gap * scale),
        layout.panel.max.y - size - hang,
    };
    const Vec2 under{cx - (size * 0.5f), layout.panel.max.y + (tuning_.button_below * scale)};
    const Vec2 back_min = wide ? beside : under;
    layout.back         = {.min = back_min, .max = back_min + Vec2{size, size}};
    layout.back_touch   = inflated(layout.back, tuning_.touch_slop * scale);
    return layout;
}

void CreditsScreen::build(const ui::Screen& screen) noexcept {
    batch_.clear();
    buttons_.clear();
    size_   = screen.size;
    layout_ = layout_on(screen);
    scroll_.set_range(std::max(0.0f, (total_ * screen.scale) - layout_.list.size().y));

    const f32 t     = clock_.time;
    const f32 slide = kStyle.transition.slide * screen.scale;
    switch (clock_.screen) {
    case GameScreen::Credits:
        draw(presence(t, tuning_.enter, 1e9f, {.slide = slide}), true);
        buttons_.add(kBack, screen.normalized(layout_.back_touch));
        return;
    case GameScreen::Settings:
        if (clock_.previous == GameScreen::Credits && t < kStyle.transition.leave.duration) {
            draw(presence(t, -1.0f, 0.0f, {.slide = slide}), false);
        }
        return;
    default: return;
    }
}

void CreditsScreen::draw(const Presence& look, bool touchable) noexcept {
    if (look.alpha <= 0.0f) {
        return;
    }
    const f32 scale = layout_.scale;
    centred_title(batch_, font_, kTitle, layout_.title + Vec2{0.0f, look.dy}, layout_.title_size,
                  look.alpha);
    batch_.box(moved(layout_.panel, look.dy), ui::faded(panel(scale), look.alpha));
    draw_list(look.dy, look.alpha);
    square_button(batch_, font_, moved(layout_.back, look.dy), kBackButton,
                  touchable && buttons_.held(kBack), look.alpha, scale);
}

void CreditsScreen::draw_list(f32 dy, f32 alpha) noexcept {
    const f32  scale  = layout_.scale;
    const Rect list   = moved(layout_.list, dy);
    const f32  fade   = kStyle.credits.fade * scale;
    const f32  cap    = font_.metrics().cap_height;
    const f32  shown  = scroll_.shown();
    const f32  top    = std::max(std::min(fade, shown), 1e-3f);
    const f32  bottom = std::max(std::min(fade, scroll_.range() - shown), 1e-3f);
    f32        y      = list.min.y - shown;
    bool       first  = true;
    // One line: centred, shrunk to the panel, faded at an edge with more
    // beyond; flat on the dark panel (one quad a letter, as the news).
    const auto line = [&](Line kind, std::string_view text) {
        const f32 height = height_of(kind, first) * scale;
        const f32 size   = size_of(kind) * scale;
        const f32 cy     = y + height - (size * kStyle.body.line_height * 0.5f);
        y += height;
        first = false;
        if (cy < list.min.y || cy > list.max.y) {
            return; // only the lines in sight
        }
        const f32 seen =
            alpha * saturate((cy - list.min.y) / top) * saturate((list.max.y - cy) / bottom);
        if (seen <= 0.0f) {
            return;
        }
        const f32 fit = fitted_size(font_, text, size, list.size().x);
        const f32 x   = list.center().x - (ui::measure(font_, text, fit) * 0.5f);
        static_cast<void>(batch_.text(
            font_, text, {x, cy + (cap * fit * 0.5f)},
            ui::faded(ui::TextStyle{.size = fit, .color = ui::rgba(color_of(kind))}, seen)));
    };
    line(Line::Body, kGame);
    if (!version_.empty()) {
        line(Line::Label, version_);
    }
    for (const Credit& credit : kCredits) {
        line(credit.kind, credit.text);
    }
}

} // namespace g2t::view

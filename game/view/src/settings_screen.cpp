#include <g2t/anim/ease.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/ui/color.hpp>
#include <g2t/ui/text.hpp>
#include <g2t/view/settings_screen.hpp>

#include <algorithm>
#include <utility>

namespace g2t::view {
namespace {

constexpr const MenuStyle& kStyle = kMenuStyle;

constexpr ui::ButtonId kMusic   = 0;
constexpr ui::ButtonId kEffects = 1;
constexpr ui::ButtonId kBack    = 2;
constexpr SquareButton kBackButton{
    .face  = kStyle.button.colors.blue,
    .icon  = ui::Icon::Back,
    .label = "Retour",
};
constexpr std::string_view                             kTitle = "Réglages";
constexpr std::array<std::string_view, kSoundSwitches> kLabels{"Musique", "Effets"};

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

// A colour between two #RRGGBB codes, channel by channel in sRGB (the
// mock-up's mixColor).
[[nodiscard]] u32 mixed(u32 from, u32 to, f32 t) noexcept {
    u32 out = 0;
    for (const u32 shift : {16u, 8u, 0u}) {
        const f32 a = static_cast<f32>((from >> shift) & 0xFFu);
        const f32 b = static_cast<f32>((to >> shift) & 0xFFu);
        out |= static_cast<u32>(std::lround(lerp(a, b, saturate(t)))) << shift;
    }
    return out;
}

// The credits' height at scale 1, with or without the version's line.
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

// `size` shrunk so that `text` fits `width` (the mock-up's kit.fit).
[[nodiscard]] f32 fitted(const ui::Font& font, std::string_view text, f32 size,
                         f32 width) noexcept {
    const f32 wide = ui::measure(font, text, size);
    return wide > width && wide > 0.0f ? size * width / wide : size;
}

} // namespace

SettingsScreen::SettingsScreen(ui::Font font, std::string_view version,
                               const SettingsTuning& tuning)
    : font_{std::move(font)}, version_{version_line(version)}, tuning_{tuning},
      total_{credits_height(!version.empty())}, scroll_{tuning.scroll} {
    set_switches(switches_);
}

void SettingsScreen::set_switches(const SoundSwitches& switches) noexcept {
    // At rest: the knobs where their switches are.
    switches_ = switches;
    from_     = {switches.music ? 1.0f : 0.0f, switches.effects ? 1.0f : 0.0f};
    slid_.fill(kStyle.settings.toggle.slide.duration);
}

f32 SettingsScreen::knob(SoundSwitch which) const noexcept {
    const auto& slide = kStyle.settings.toggle.slide;
    const auto  at    = static_cast<usize>(which);
    const bool  on    = which == SoundSwitch::Music ? switches_.music : switches_.effects;
    const f32   u     = anim::ease(slide.ease, saturate(slid_.at(at) / slide.duration));
    return lerp(from_.at(at), on ? 1.0f : 0.0f, u);
}

SettingsInput SettingsScreen::feed(const input::Event& event) noexcept {
    const ui::ButtonResult result = buttons_.feed(event);
    if (result.claimed || clock_.screen != GameScreen::Settings) {
        SettingsInput input{
            .claimed = result.claimed,
            .intent  = std::nullopt,
            .flipped = std::nullopt,
        };
        if (result.pressed == kBack) {
            input.intent = FlowIntent::Back;
        } else if (result.pressed == kMusic || result.pressed == kEffects) {
            const SoundSwitch which =
                result.pressed == kMusic ? SoundSwitch::Music : SoundSwitch::Effects;
            // The knob slides on from where it is (a flip mid-slide turns back).
            const auto at = static_cast<usize>(which);
            from_.at(at)  = knob(which);
            slid_.at(at)  = 0.0f;
            bool& on      = which == SoundSwitch::Music ? switches_.music : switches_.effects;
            on            = !on;
            input.flipped = which;
        }
        return input;
    }
    return {
        .claimed = scroll_.feed(event, layout_.credits, size_, layout_.scale),
        .intent  = std::nullopt,
        .flipped = std::nullopt,
    };
}

void SettingsScreen::update(GameScreen screen, GameScreen previous, f32 dt) noexcept {
    clock_.update(screen, previous, dt);
    if (screen == GameScreen::Settings && clock_.time == 0.0f) {
        scroll_.reset(); // each visit starts from the top
    }
    if (screen != GameScreen::Settings) {
        scroll_.release();
    }
    for (f32& slid : slid_) {
        slid = std::min(slid + dt, kStyle.settings.toggle.slide.duration);
    }
    scroll_.update(dt);
}

SettingsLayout SettingsScreen::layout_on(const ui::Screen& screen) const noexcept {
    const MenuStyle::Settings& look   = kStyle.settings;
    const f32                  scale  = screen.scale;
    const Rect                 area   = screen.safe;
    const f32                  margin = kUiStyle.margin * scale;
    const bool                 wide   = screen.size.x > screen.size.y;
    const f32                  cx =
        wide ? area.min.x + (area.size().x * tuning_.landscape_column_x) : area.center().x;

    SettingsLayout layout{
        .scale      = scale,
        .title_size = kStyle.title.size * scale * (wide ? look.wide_title : 1.0f),
    };
    layout.title = {cx, area.min.y + margin + (layout.title_size * tuning_.title_line)};

    // The switches: a row each, the switch at its right end.
    const f32 width =
        std::min(kStyle.panel.width * scale * (wide ? tuning_.wide_width : tuning_.width),
                 area.size().x - (2.0f * margin));
    const f32 pad   = kStyle.panel.padding * scale;
    const f32 row   = (wide ? look.row.wide_height : look.row.height) * scale;
    const f32 top   = layout.title.y + (layout.title_size * tuning_.panel_below);
    layout.switches = {
        .min = {cx - (width * 0.5f), top},
        .max = {cx + (width * 0.5f), top + (2.0f * pad) + (row * kSoundSwitches)},
    };
    const Vec2 track{look.toggle.width * scale, look.toggle.height * scale};
    for (usize i = 0; i < kSoundSwitches; ++i) {
        const f32 y       = top + pad + (row * static_cast<f32>(i));
        layout.rows.at(i) = {
            .min = {layout.switches.min.x, y},
            .max = {layout.switches.max.x, y + row},
        };
        layout.tracks.at(i) = {
            .min = {layout.switches.max.x - pad - track.x, y + ((row - track.y) * 0.5f)},
            .max = {layout.switches.max.x - pad, y + ((row + track.y) * 0.5f)},
        };
    }

    // The credits, in what room is left.
    const f32 size   = square_size(false, scale);
    const f32 hang   = label_hang(font_, false, scale);
    const f32 below  = layout.switches.max.y + (look.gap * scale);
    const f32 bottom = wide ? area.max.y - margin
                            : area.max.y - margin - hang - size - (tuning_.button_below * scale);
    const f32 room   = std::min(bottom - below - (2.0f * pad), tuning_.max_list * scale);
    const f32 list   = std::max(0.0f, std::min(total_ * scale, room));
    layout.credits   = {
        .min = {cx - (width * 0.5f), below},
        .max = {cx + (width * 0.5f), below + list + (2.0f * pad)},
    };
    layout.list = {
        .min = layout.credits.min + Vec2{pad, pad},
        .max = layout.credits.max - Vec2{pad, pad},
    };

    // On a wide screen beside the credits' bottom, upright under them.
    const Vec2 beside{
        layout.credits.max.x + (kStyle.button.gap * scale),
        layout.credits.max.y - size - hang,
    };
    const Vec2 under{cx - (size * 0.5f), layout.credits.max.y + (tuning_.button_below * scale)};
    const Vec2 back_min = wide ? beside : under;
    layout.back         = {.min = back_min, .max = back_min + Vec2{size, size}};
    layout.back_touch   = inflated(layout.back, tuning_.touch_slop * scale);
    return layout;
}

void SettingsScreen::build(const ui::Screen& screen) noexcept {
    batch_.clear();
    buttons_.clear();
    size_   = screen.size;
    layout_ = layout_on(screen);
    scroll_.set_range(std::max(0.0f, (total_ * screen.scale) - layout_.list.size().y));

    const f32 t     = clock_.time;
    const f32 slide = kStyle.transition.slide * screen.scale;
    switch (clock_.screen) {
    case GameScreen::Settings:
        draw(presence(t, tuning_.enter, 1e9f, {.slide = slide}), true);
        // « Retour » first: it may overlap a row's slop, never the reverse.
        buttons_.add(kBack, screen.normalized(layout_.back_touch));
        buttons_.add(kMusic, screen.normalized(layout_.rows[0]));
        buttons_.add(kEffects, screen.normalized(layout_.rows[1]));
        return;
    case GameScreen::Title:
        if (clock_.previous == GameScreen::Settings && t < kStyle.transition.leave.duration) {
            draw(presence(t, -1.0f, 0.0f, {.slide = slide}), false);
        }
        return;
    default: return;
    }
}

void SettingsScreen::draw(const Presence& look, bool touchable) noexcept {
    if (look.alpha <= 0.0f) {
        return;
    }
    const f32 scale = layout_.scale;
    centred_title(batch_, font_, kTitle, layout_.title + Vec2{0.0f, look.dy}, layout_.title_size,
                  look.alpha);

    // The switches' panel, a label and a switch a row.
    batch_.box(moved(layout_.switches, look.dy), ui::faded(panel(scale), look.alpha));
    const f32 pad   = kStyle.panel.padding * scale;
    const f32 track = kStyle.settings.toggle.width * scale;
    const f32 cap   = font_.metrics().cap_height;
    for (usize i = 0; i < kSoundSwitches; ++i) {
        const Rect          row   = moved(layout_.rows.at(i), look.dy);
        const f32           size  = fitted(font_, kLabels.at(i), kStyle.settings.row.size * scale,
                                           row.size().x - (3.0f * pad) - track);
        const ui::TextStyle style = ui::faded(text_style(size), look.alpha);
        static_cast<void>(batch_.text(
            font_, kLabels.at(i), {row.min.x + pad, row.center().y + (cap * size * 0.5f)}, style));
        const ui::ButtonId id   = i == 0 ? kMusic : kEffects;
        const bool         held = touchable && buttons_.held(id);
        draw_switch(moved(layout_.tracks.at(i), look.dy), knob(static_cast<SoundSwitch>(i)), held,
                    look.alpha);
    }

    batch_.box(moved(layout_.credits, look.dy), ui::faded(panel(scale), look.alpha));
    draw_credits(look.dy, look.alpha);
    square_button(batch_, font_, moved(layout_.back, look.dy), kBackButton,
                  touchable && buttons_.held(kBack), look.alpha, scale);
}

void SettingsScreen::draw_switch(const Rect& track, f32 knob, bool held, f32 alpha) noexcept {
    const MenuStyle::Toggle& look  = kStyle.settings.toggle;
    const MenuStyle::Face&   on    = kStyle.button.colors.green;
    const f32                scale = layout_.scale;
    const MenuStyle::Face    face{
        .top    = mixed(look.off.top, on.top, knob),
        .bottom = mixed(look.off.bottom, on.bottom, knob),
        .border = mixed(look.off.border, on.border, knob),
    };
    const Rect lit = moved(track, button_sink(held, kStyle.button.held.sink, scale));
    batch_.box(lit, ui::faded(button(menu_face(face), lit.size().y * 0.5f, held, scale), alpha));

    const f32  inset = look.inset * scale;
    const f32  d     = lit.size().y - (2.0f * inset);
    const Vec2 at{lit.min.x + inset + (knob * (lit.size().x - lit.size().y)), lit.min.y + inset};
    batch_.box({.min = at, .max = at + Vec2{d, d}},
               ui::faded(
                   ui::BoxStyle{
                       .top    = ui::rgba(look.knob.top),
                       .bottom = ui::rgba(look.knob.bottom),
                       .radius = d * 0.5f,
                       .outline =
                           {
                               .width = kUiStyle.pause.outline.width * scale,
                               .color = ui::rgba(look.knob.outline),
                           },
                       .shadow =
                           {
                               .offset = look.knob.shadow.offset * scale,
                               .blur   = look.knob.shadow.blur * scale,
                               .color  = ui::rgba(0x000000, look.knob.shadow.opacity),
                           },
                   },
                   alpha));
}

void SettingsScreen::draw_credits(f32 dy, f32 alpha) noexcept {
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
        const f32 fit = fitted(font_, text, size, list.size().x);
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

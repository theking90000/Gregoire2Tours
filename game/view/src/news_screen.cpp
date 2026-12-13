#include <g2t/anim/smooth.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/ui/color.hpp>
#include <g2t/ui/text.hpp>
#include <g2t/view/news_screen.hpp>

#include <algorithm>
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
constexpr std::string_view kTitle = "Nouveautés";

// Released this long after its last move, a drag does not fling.
constexpr Seconds kStill = 0.1;

[[nodiscard]] std::string version_line(std::string_view version) {
    if (version.empty()) {
        return {};
    }
    std::string line = "Version ";
    line.append(version);
    return line;
}

} // namespace

NewsScreen::NewsScreen(ui::Font font, std::string_view version, const NewsTuning& tuning)
    : font_{std::move(font)}, version_{version_line(version)}, tuning_{tuning} {
}

void NewsScreen::set_changelog(Changelog changelog) {
    // Every wrapped line holds a word at least; a version adds its date's.
    const usize lines = changelog.lines().size();
    rows_.clear();
    rows_.reserve(changelog.words() + (2 * lines) + 1);
    scratch_.assign(changelog.words() + 1, {});
    changelog_.emplace(std::move(changelog));
    wrapped_width_ = -1.0f; // wrapped again at the next build
}

f32 NewsScreen::points_y(const input::Event& event) const noexcept {
    return event.position.y * size_.y;
}

ScreenInput NewsScreen::feed(const input::Event& event) noexcept {
    const ui::ButtonResult result = buttons_.feed(event);
    if (result.claimed || clock_.screen != GameScreen::News) {
        return {
            .claimed = result.claimed,
            .intent  = result.pressed == kBack ? std::optional(FlowIntent::Back) : std::nullopt,
        };
    }
    const f32 scale = layout_.scale;
    switch (event.type) {
    case input::EventType::Scroll:
        target_ -= event.scroll.y * tuning_.wheel * scale;
        return {.claimed = true, .intent = std::nullopt};
    case input::EventType::PointerDown: {
        const Vec2 at = event.position * size_;
        if (drag_ || !layout_.panel.contains(at)) {
            return {};
        }
        drag_ = Drag{.kind = event.kind, .pointer = event.pointer, .y = at.y, .time = event.time};
        return {.claimed = true, .intent = std::nullopt};
    }
    case input::EventType::PointerMove:
    case input::EventType::PointerUp:
    case input::EventType::PointerCancel: {
        if (!drag_ || drag_->kind != event.kind || drag_->pointer != event.pointer) {
            return {};
        }
        Drag&     drag = *drag_;
        const f32 y    = points_y(event);
        const f32 dt   = static_cast<f32>(event.time - drag.time);
        if (event.type == input::EventType::PointerMove) {
            target_ -= y - drag.y;
            if (dt > 0.0f) {
                drag.speed = anim::damp(drag.speed, (drag.y - y) / dt, tuning_.speed_half_life, dt);
            }
            drag.y    = y;
            drag.time = event.time;
        } else {
            // Let go while moving: the list glides on, slowing down.
            const bool moving =
                event.type == input::EventType::PointerUp && event.time - drag.time < kStill;
            if (moving) {
                target_ += drag.speed * tuning_.fling;
            }
            drag_.reset();
        }
        return {.claimed = true, .intent = std::nullopt};
    }
    default: return {};
    }
}

void NewsScreen::update(GameScreen screen, GameScreen previous, f32 dt) noexcept {
    clock_.update(screen, previous, dt);
    if (screen == GameScreen::News && clock_.time == 0.0f) {
        target_ = 0.0f; // each visit starts from the newest
        shown_  = 0.0f;
        drag_.reset();
    }
    if (screen != GameScreen::News) {
        drag_.reset();
    }
    target_ = clamp(target_, 0.0f, range_);
    shown_  = drag_ ? target_ : anim::damp(shown_, target_, tuning_.scroll_half_life, dt);
}

void NewsScreen::add_rows(std::string_view text, f32 size, u32 color, f32 indent, f32 gap,
                          bool bullet, f32 width) noexcept {
    const usize count = ui::wrap(font_, text, size, width - indent, scratch_);
    for (usize i = 0; i < count && rows_.size() < rows_.capacity(); ++i) {
        const Row row{
            .text   = scratch_.at(i),
            .size   = size,
            .color  = color,
            .indent = indent,
            .height = (size * kStyle.news.text.line_height) + (i == 0 ? gap : 0.0f),
            .bullet = bullet && i == 0,
        };
        rows_.push_back(row);
        total_ += row.height;
    }
}

void NewsScreen::wrap(f32 width, f32 scale) noexcept {
    if (width == wrapped_width_ && scale == wrapped_scale_) {
        return;
    }
    wrapped_width_ = width;
    wrapped_scale_ = scale;
    rows_.clear();
    total_ = 0.0f;
    if (!changelog_) {
        return;
    }
    const MenuStyle::News& news    = kStyle.news;
    const f32              heading = news.text.heading * scale;
    const f32              label   = news.text.date * scale;
    const f32              body    = news.text.body * scale;
    const f32              above   = news.text.heading_gap * scale;
    const f32              item    = news.item_gap * scale;
    const f32              indent  = (news.bullet.size + news.bullet.gap) * scale;
    bool                   first   = true;
    for (const ChangelogLine& line : changelog_->lines()) {
        const f32 gap = first ? 0.0f : above;
        switch (line.kind) {
        case ChangelogKind::Section:
            add_rows(line.text, heading, line.upcoming ? news.upcoming : kStyle.heading.color, 0.0f,
                     gap, false, width);
            break;
        case ChangelogKind::Version:
            add_rows(line.text, heading, kStyle.heading.color, 0.0f, gap, false, width);
            add_rows(line.date, label, kStyle.label.color, 0.0f, 0.0f, false, width);
            break;
        case ChangelogKind::Item:
            add_rows(line.text, body, line.upcoming ? kStyle.label.color : kUiStyle.text.color,
                     indent, item, true, width);
            break;
        case ChangelogKind::Text:
            add_rows(line.text, body, kUiStyle.text.color, 0.0f, item, false, width);
            break;
        }
        first = false;
    }
}

NewsLayout NewsScreen::layout_on(const ui::Screen& screen) const noexcept {
    const f32  scale  = screen.scale;
    const Rect area   = screen.safe;
    const f32  margin = kUiStyle.margin * scale;
    const bool wide   = screen.size.x > screen.size.y;
    const f32  cx =
        wide ? area.min.x + (area.size().x * tuning_.landscape_column_x) : area.center().x;

    NewsLayout layout{.scale = scale, .title_size = kStyle.title.size * scale};
    layout.title    = {cx, area.min.y + margin + (layout.title_size * tuning_.title_line)};
    const f32 label = kStyle.label.size * scale;
    f32       top   = layout.title.y + (layout.title_size * tuning_.panel_below);
    layout.version  = {cx, top + (label * kStyle.body.line_height * 0.5f)};
    if (!version_.empty()) {
        top += label * kStyle.body.line_height;
    }

    const f32 width  = std::min(kStyle.news.width * scale, area.size().x - (2.0f * margin));
    const f32 size   = square_size(false, scale);
    const f32 hang   = label_hang(font_, false, scale);
    const f32 bottom = wide ? area.max.y - margin
                            : area.max.y - margin - hang - size - (tuning_.button_below * scale);
    const f32 pad    = kStyle.panel.padding * scale;
    const f32 room   = std::min(bottom - top - (2.0f * pad), tuning_.max_list * scale);
    const f32 list   = std::max(0.0f, std::min(total_, room));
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

void NewsScreen::build(const ui::Screen& screen) noexcept {
    batch_.clear();
    buttons_.clear();
    size_ = screen.size;
    // The lines wrap to the panel's width (it changes with a rotation).
    const f32 margin = kUiStyle.margin * screen.scale;
    const f32 width =
        std::min(kStyle.news.width * screen.scale, screen.safe.size().x - (2.0f * margin));
    wrap(width - (2.0f * kStyle.panel.padding * screen.scale), screen.scale);
    layout_ = layout_on(screen);
    range_  = std::max(0.0f, total_ - layout_.list.size().y);
    target_ = clamp(target_, 0.0f, range_);
    shown_  = clamp(shown_, 0.0f, range_);

    const f32 t     = clock_.time;
    const f32 slide = kStyle.transition.slide * screen.scale;
    switch (clock_.screen) {
    case GameScreen::News:
        draw(presence(t, tuning_.enter, 1e9f, {.slide = slide}), true);
        buttons_.add(kBack, screen.normalized(layout_.back_touch));
        return;
    case GameScreen::Title:
        if (clock_.previous == GameScreen::News && t < kStyle.transition.leave.duration) {
            draw(presence(t, -1.0f, 0.0f, {.slide = slide}), false);
        }
        return;
    default: return;
    }
}

void NewsScreen::draw(const Presence& look, bool touchable) noexcept {
    if (look.alpha <= 0.0f) {
        return;
    }
    const f32 scale = layout_.scale;
    centred_title(batch_, font_, kTitle, layout_.title + Vec2{0.0f, look.dy}, layout_.title_size,
                  look.alpha);
    if (!version_.empty()) {
        centred_text(
            batch_, font_, version_, layout_.version + Vec2{0.0f, look.dy},
            ui::faded(text_style(kStyle.label.size * scale, kStyle.label.color), look.alpha));
    }
    batch_.box(moved(layout_.panel, look.dy), ui::faded(panel(scale), look.alpha));
    draw_list(look.dy, look.alpha);
    square_button(batch_, font_, moved(layout_.back, look.dy), kBackButton,
                  touchable && buttons_.held(kBack), look.alpha, scale);
}

void NewsScreen::draw_list(f32 dy, f32 alpha) noexcept {
    const MenuStyle::Bullet& bullet = kStyle.news.bullet;
    const f32                scale  = layout_.scale;
    const Rect               list   = moved(layout_.list, dy);
    const f32                fade   = kStyle.credits.fade * scale;
    const f32                cap    = font_.metrics().cap_height;
    const f32                dot    = bullet.size * scale;
    // Faded at an edge with more lines beyond it (none at the very top or end).
    const f32 fade_top    = std::max(std::min(fade, shown_), 1e-3f);
    const f32 fade_bottom = std::max(std::min(fade, range_ - shown_), 1e-3f);

    f32 y = list.min.y - shown_;
    for (const Row& row : rows_) {
        const f32 line = row.size * kStyle.news.text.line_height;
        const f32 cy   = y + row.height - (line * 0.5f);
        y += row.height;
        if (cy < list.min.y) {
            continue;
        }
        if (cy > list.max.y) {
            break; // only the lines in sight
        }
        const f32 shown = alpha * saturate((cy - list.min.y) / fade_top) *
                          saturate((list.max.y - cy) / fade_bottom);
        if (shown <= 0.0f) {
            continue;
        }
        if (row.bullet) {
            const Vec2 center{list.min.x + (dot * 0.5f), cy};
            batch_.box(centred(center, {dot, dot}), ui::faded(
                                                        ui::BoxStyle{
                                                            .top    = ui::rgba(bullet.color),
                                                            .bottom = ui::rgba(bullet.color),
                                                            .radius = dot * 0.5f,
                                                        },
                                                        shown));
        }
        // Flat, without outline nor shadow, on the dark panel: one quad a
        // letter (kMenuStyle.news).
        const ui::TextStyle style{.size = row.size, .color = ui::rgba(row.color)};
        static_cast<void>(batch_.text(font_, row.text,
                                      {list.min.x + row.indent, cy + (cap * row.size * 0.5f)},
                                      ui::faded(style, shown)));
    }
}

} // namespace g2t::view

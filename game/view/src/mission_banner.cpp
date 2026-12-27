#include <g2t/ui/color.hpp>
#include <g2t/ui/text.hpp>
#include <g2t/view/mission_banner.hpp>
#include <g2t/view/ui_bricks.hpp>
#include <g2t/view/ui_style.hpp>

#include <algorithm>
#include <utility>

namespace g2t::view {
namespace {

constexpr const MenuStyle::MissionBanner&     kStyle  = kMenuStyle.missions.banner;
constexpr const MenuStyle::CelebrationFlight& kCheers = kMenuStyle.celebration.flight;
constexpr u64                                 kSeed   = 61; // the sparks' (the gallery's)

} // namespace

MissionBanner::MissionBanner(ui::Font font, const MissionBannerTuning& tuning)
    : font_{std::move(font)}, tuning_{tuning} {
}

void MissionBanner::push(std::string_view text, bool challenge) noexcept {
    if (count_ == queue_.size()) {
        return;
    }
    queue_.at((first_ + count_) % queue_.size()) = {
        .text      = MissionText::of(text),
        .challenge = challenge,
    };
    ++count_;
}

bool MissionBanner::challenge() const noexcept {
    return count_ > 0 && queue_.at(first_).challenge;
}

f32 MissionBanner::lasts() const noexcept {
    return kStyle.show + kMenuStyle.transition.leave.duration + tuning_.between;
}

std::string_view MissionBanner::text() const noexcept {
    return count_ > 0 ? queue_.at(first_).text.view() : std::string_view{};
}

void MissionBanner::update(GameScreen screen, f32 dt) noexcept {
    screen_ = screen;
    cues_.clear();
    switch (screen) {
    case GameScreen::Flying: break;
    case GameScreen::Pause:
    case GameScreen::Countdown: return; // held
    default:
        // The game is over (or not under way): the end recalls them.
        count_ = 0;
        time_  = 0.0f;
        return;
    }
    if (count_ == 0) {
        return;
    }
    // The star lands (C37): its sound, once.
    const f32 before = time_;
    time_ += dt;
    if (before < kCheers.star.delay && time_ >= kCheers.star.delay) {
        cues_.add(Cheer::Mission);
    }
    if (time_ >= lasts()) {
        first_ = (first_ + 1) % queue_.size();
        --count_;
        time_ = 0.0f;
    }
}

void MissionBanner::build(const ui::Screen& screen, Vec2 clear) noexcept {
    batch_.clear();
    sparks_.begin();
    layout_ = {.scale = screen.scale};
    if (count_ == 0 || screen_ != GameScreen::Flying) {
        return;
    }
    const f32  s      = screen.scale;
    Rect       area   = screen.safe;
    const f32  margin = kUiStyle.margin * s;
    const bool wide   = screen.size.x > screen.size.y;
    if (!wide) {
        area.min.x = std::max(area.min.x, clear.x);
    }
    // A long slide would cross the timer on the way in and out.
    const f32      slide = !wide && clear.y > 0.0f ? margin : kStyle.slide * s;
    const Presence look  = presence(time_, 0.0f, kStyle.show, {.side = -1.0f, .slide = slide});
    if (look.alpha <= 0.001f) {
        return;
    }
    const BannerItem&      item    = queue_.at(first_);
    const std::string_view text    = item.text.view();
    const std::string_view title   = item.challenge ? kCheers.challenge.title : kStyle.title;
    const f32              pad     = kStyle.padding * s;
    const f32              star    = kStyle.star * s;
    const f32              heading = kStyle.heading * s;
    const f32              height  = kStyle.height * s;
    const f32              before  = star + (pad * tuning_.star_gap);
    const f32 most  = wide ? area.size().x * kStyle.wide : area.size().x - (2.0f * margin);
    const f32 size  = fitted_size(font_, text, kStyle.size * s, most - (2.0f * pad) - before);
    const f32 width = std::min(
        most, (2.0f * pad) + before +
                  std::max(ui::measure(font_, text, size), ui::measure(font_, title, heading)));
    // Upright: centred under the score's and the coins' pills; wide: after
    // the pause button, left of the score.
    const UiStyle& hud = kUiStyle;
    const f32      below =
        (hud.score.height + hud.gap + hud.coins.height + (hud.gap * tuning_.below_gap)) * s;
    const Vec2 at{
        wide ? area.min.x + margin + ((hud.pause.size + (hud.gap * 2.0f)) * s)
             : area.center().x - (width * 0.5f),
        (wide ? area.min.y : std::max(area.min.y + below, clear.y)) + margin,
    };
    layout_.pill      = {.min = at, .max = at + Vec2{width, height}};
    layout_.text_size = size;

    const Rect shown = moved(layout_.pill, look.dy);
    batch_.box(shown, ui::faded(pill(shown, s), look.alpha));
    // The star (the challenge: our coin) lands from small once the banner is
    // down (C37); dim before.
    const Vec2 centre{shown.min.x + pad + (star * 0.5f), shown.center().y};
    const f32  lit = time_ - kCheers.star.delay;
    if (item.challenge) {
        const f32 pop = pop_of(kCheers.star.pop, lit);
        if (pop > 0.0f) {
            batch_.coin(centre, star * pop, ui::faded(coin_style(s), look.alpha));
        }
    } else if (lit < 0.0f) {
        mission_star(batch_, centre, star, false, look.alpha, s);
    } else {
        mission_star(batch_, centre, star * pop_of(kCheers.star.pop, lit), true, look.alpha, s);
    }
    const f32 left = shown.min.x + pad + before;
    static_cast<void>(
        left_text(batch_, font_, title, {left, shown.min.y + (height * tuning_.title_line)},
                  ui::faded(text_style(heading, item.challenge ? kCheers.challenge.color
                                                               : kMenuStyle.heading.color),
                            look.alpha)));
    static_cast<void>(left_text(batch_, font_, text,
                                {left, shown.min.y + (height * tuning_.text_line)},
                                ui::faded(text_style(size), look.alpha)));
    sparks_.draw(batch_, s, kMenuStyle.celebration.sparks.star, kSeed, centre, lit, look.alpha);
}

} // namespace g2t::view

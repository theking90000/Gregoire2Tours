#pragma once

#include <g2t/anim/ease.hpp>
#include <g2t/core/types.hpp>
#include <g2t/view/ui_style.hpp>

#include <array>
#include <string_view>

namespace g2t::view {

// The menus' charter (C13, T1), as the game reads it: what the screens of
// C13 add to the HUD's charter (kUiStyle) — the top bar, the logo, the big
// square buttons, the titles, panels, the countdown, the end of the game,
// the credits, the settings, the transitions; the record on the end of
// the game's card (C14); the shop (C15); the missions (C31); the
// celebrations (C37). Its source is MENU_STYLE in
// tools/ui/menu-style.mjs, where the gallery's mock-ups draw it: this is a
// copy, member for member in snake_case, like kUiStyle (ui_style.hpp):
// colours 0xRRGGBB (sRGB), lengths in points at the layout scale 1, text
// outlines in em, times in seconds, angles in degrees, curves as
// anim::Ease (the data files' names: "back-out" is Ease::BackOut).
// tools/ui/tests/style-cpp.test.mjs fails as soon as the two differ:
// change menu-style.mjs first, then this.
struct MenuStyle {
    using Outline = UiStyle::Outline; // the same, so that the bricks take both
    struct Timing {
        f32        duration = 0.0f; // s
        anim::Ease ease     = anim::Ease::Linear;
    };

    struct Title {
        u32     top    = 0;
        u32     bottom = 0;
        Outline outline{};     // em
        f32     relief = 0.0f; // em, the dark copy's drop
        f32     tilt   = 0.0f; // degrees, negative: the right side higher
        f32     size   = 0.0f;
    };
    struct Accent {
        std::string_view text;
        f32              scale  = 1.0f;
        u32              top    = 0;
        u32              bottom = 0;
    };
    struct Ribbon {
        f32     height  = 0.0f;
        f32     padding = 0.0f;
        f32     size    = 0.0f;
        u32     top     = 0;
        u32     bottom  = 0;
        Outline outline{}; // points
    };
    struct Logo {
        std::array<std::string_view, 2> lines{};
        f32                             size           = 0.0f;
        f32                             landscape_size = 0.0f;
        f32                             shift          = 0.0f; // em
        f32                             line_gap       = 0.0f; // em
        Accent                          accent{};
        Ribbon                          ribbon{};
    };
    struct Trophy {
        u32     top    = 0;
        u32     bottom = 0;
        Outline outline{};
    };
    struct Plus {
        f32 size   = 0.0f;
        f32 radius = 0.0f;
    };
    struct TopBar {
        f32    height  = 0.0f;
        f32    padding = 0.0f;
        f32    gap     = 0.0f;
        f32    size    = 0.0f;
        f32    icon    = 0.0f;
        Trophy trophy{};
        Plus   plus{};
    };
    struct ButtonIcon {
        f32 size    = 0.0f; // × the button's size
        u32 color   = 0;
        f32 opacity = 1.0f;
    };
    struct ButtonLabel {
        f32 size     = 0.0f;
        f32 big_size = 0.0f;
        u32 color    = 0;
    };
    struct Held {
        f32 sink = 0.0f; // share of the shadow's offset
    };
    struct Face {
        u32 top    = 0;
        u32 bottom = 0;
        u32 border = 0;
    };
    struct Faces {
        Face green{};
        Face violet{};
        Face blue{};
    };
    struct Button {
        f32         size     = 0.0f;
        f32         big_size = 0.0f;
        f32         radius   = 0.0f; // × the size
        f32         border   = 0.0f;
        f32         gap      = 0.0f;
        ButtonIcon  icon{};
        ButtonLabel label{};
        Held        held{};
        Faces       colors{};
    };
    struct Pulse {
        f32 amount = 0.0f;
        f32 period = 1.0f; // s
    };
    struct TapToPlay {
        std::string_view text;
        f32              size = 0.0f;
        f32              tilt = 0.0f;
        Pulse            pulse{};
        f32              gap = 0.0f;
    };
    struct Panel {
        f32 width   = 0.0f;
        f32 radius  = 0.0f;
        f32 padding = 0.0f;
        f32 opacity = 1.0f;
    };
    struct Label {
        f32 size  = 0.0f;
        u32 color = 0;
    };
    struct Body {
        f32 size        = 0.0f;
        f32 line_height = 1.0f; // × size
    };
    struct Heading {
        f32 size  = 0.0f;
        f32 gap   = 0.0f;
        u32 color = 0;
    };
    struct Pop {
        f32        from     = 1.0f;
        anim::Ease ease     = anim::Ease::Linear;
        f32        duration = 0.0f;
    };
    struct Go {
        std::string_view text;
        f32              size = 0.0f;
    };
    struct Countdown {
        f32    size = 0.0f;
        f32    step = 0.0f; // s, each of 3, 2, 1 and « Go ! »
        Pop    pop{};
        Timing fade{};
        Go     go{};
    };
    struct Size {
        f32 size = 0.0f;
    };
    struct Roll {
        f32        delay    = 0.0f;
        f32        duration = 0.0f;
        anim::Ease ease     = anim::Ease::Linear;
    };
    struct Stat {
        f32 size   = 0.0f;
        f32 height = 0.0f;
    };
    struct RecordBadge {
        std::string_view text;
        std::string_view first; // the very first game's
        f32              height  = 0.0f;
        f32              padding = 0.0f;
        f32              size    = 0.0f;
        u32              top     = 0;
        u32              bottom  = 0;
        Outline          outline{}; // points
        f32              tilt = 0.0f;
        Pop              pop{};
    };
    struct RecordPrevious {
        std::string_view text;
        f32              size = 0.0f;
        f32              icon = 0.0f;
    };
    struct Record {
        f32            slot = 0.0f; // the card's room under the score
        RecordBadge    badge{};
        RecordPrevious previous{};
    };
    struct Over {
        Size   score{};
        Roll   roll{};
        Stat   stat{};
        Record record{};
    };
    struct Credits {
        f32 fade = 0.0f;
    };
    struct Bullet {
        f32 size  = 0.0f;
        f32 gap   = 0.0f;
        u32 color = 0;
    };
    struct NewsText {
        f32 body        = 0.0f;
        f32 heading     = 0.0f;
        f32 date        = 0.0f;
        f32 line_height = 0.0f;
        f32 heading_gap = 0.0f;
    };
    struct News {
        u32      upcoming = 0;
        NewsText text{};
        Bullet   bullet{};
        f32      item_gap = 0.0f;
        f32      width    = 0.0f;
    };
    struct Row {
        f32 height      = 0.0f;
        f32 wide_height = 0.0f;
        f32 size        = 0.0f;
    };
    struct KnobShadow {
        f32 offset  = 0.0f;
        f32 blur    = 0.0f;
        f32 opacity = 0.0f; // black
    };
    struct Knob {
        u32        top     = 0;
        u32        bottom  = 0;
        u32        outline = 0;
        KnobShadow shadow{};
    };
    struct Track {
        f32    height = 0.0f;
        f32    inset  = 0.0f;
        Face   off{};
        Knob   knob{};
        Timing slide{};
    };
    struct Dot {
        u32 color   = 0;
        f32 opacity = 1.0f;
    };
    struct Notch {
        f32 size = 0.0f;
        Dot on{};  // on the green
        Dot off{}; // on the night blue
    };
    struct Grow {
        f32 grow = 1.0f;
    };
    struct Slider {
        u32   steps = 2;
        Notch notch{};
        Grow  held{};
    };
    struct Arrow {
        f32 size    = 0.0f; // × the knob's
        u32 color   = 0;
        f32 opacity = 1.0f;
    };
    struct Selector {
        std::array<std::string_view, 4> values{}; // view::QualityChoice's order
        f32                             size = 0.0f;
        Arrow                           arrow{};
        f32                             shift = 0.0f;
    };
    struct Settings {
        Row      row{};
        f32      wide_title = 1.0f;
        f32      label_gap  = 0.0f;
        Track    track{};
        Slider   slider{};
        Selector selector{};
    };
    // The shop (C15).
    struct Selected {
        f32 grow   = 1.0f;
        f32 border = 0.0f;
        u32 color  = 0;
    };
    struct Card {
        f32      width       = 0.0f;
        f32      height      = 0.0f;
        f32      wide_height = 0.0f;
        f32      gap         = 0.0f;
        f32      radius      = 0.0f;
        f32      padding     = 0.0f;
        Selected selected{};
    };
    struct Swatch {
        f32 size    = 0.0f;
        f32 gap     = 0.0f;
        f32 outline = 0.0f;
    };
    struct Status {
        f32              size = 0.0f;
        std::string_view owned;
        std::string_view equipped;
        u32              equipped_color = 0;
        f32              poor           = 1.0f; // opacity of a price out of reach
    };
    struct Detail {
        f32 size = 0.0f;
        f32 tier = 0.0f;
        f32 gap  = 0.0f;
    };
    struct Tiers {
        u32 free   = 0;
        u32 common = 0;
        u32 fine   = 0;
        u32 rare   = 0;
    };
    struct Action {
        f32              width  = 0.0f;
        f32              height = 0.0f;
        f32              size   = 0.0f;
        std::string_view missing;
    };
    struct Confirm {
        std::string_view title;
        std::string_view after;
        std::string_view no;
        f32              button = 0.0f;
        f32              width  = 0.0f;
    };
    struct Loading {
        std::string_view text;
        std::string_view unavailable; // its model could not be read (C15 T6)
        f32              size    = 0.0f;
        f32              height  = 0.0f;
        f32              padding = 0.0f;
    };
    struct Pager {
        f32 size = 0.0f;
        f32 gap  = 0.0f;
        f32 off  = 1.0f; // the other crafts' dots' opacity
    };
    struct Chip {
        f32 size    = 0.0f;
        f32 height  = 0.0f;
        f32 padding = 0.0f;
        f32 gap     = 0.0f;
    };
    struct Lock {
        u32 body    = 0;
        u32 shackle = 0;
        u32 outline = 0;
    };
    struct Crafts {
        f32              name = 0.0f;
        f32              gap  = 0.0f;
        Pager            dot{};
        f32              arrow = 0.0f;
        Chip             chip{};
        Lock             lock{};
        std::string_view included;
        std::string_view buy;
    };
    struct Shop {
        std::string_view title;
        f32              bar_title = 1.0f;
        Card             card{};
        Swatch           swatch{};
        Size             name{};
        Status           status{};
        Detail           detail{};
        Tiers            tiers{};
        Action           action{};
        Confirm          confirm{};
        Loading          loading{};
        Crafts           crafts{};
    };
    // The missions (C31).
    struct MissionsPanel {
        f32 width      = 0.0f;
        f32 wide_width = 0.0f;
        f32 gap        = 0.0f; // between the two panels (portrait)
    };
    struct MissionsHeader {
        f32 size       = 0.0f; // « Série N »
        f32 multiplier = 0.0f; // « ×N »
        f32 star       = 0.0f;
        f32 height     = 0.0f;
    };
    struct MissionRow {
        f32 height      = 0.0f;
        f32 wide_height = 0.0f;
        f32 text        = 0.0f;
        f32 wide_text   = 0.0f;
        f32 line_height = 1.0f;
        f32 star        = 0.0f;
        f32 gap         = 0.0f;
    };
    struct MissionBar {
        f32 height = 0.0f;
        f32 count  = 0.0f; // « 45 / 70 »'s size
        f32 gap    = 0.0f; // between the text and the bar
    };
    struct MissionHint {
        f32              size = 0.0f;
        std::string_view next;
        std::string_view capped;
        std::string_view coins;
    };
    struct MissionChallenge {
        std::string_view title;
        f32              text   = 0.0f;
        f32              date   = 0.0f;
        f32              reward = 0.0f;
        std::string_view once;
        std::string_view won;
        std::string_view action; // « Jouer le défi »: its button
        f32              width  = 0.0f;
        f32              height = 0.0f;
        f32              size   = 0.0f;
    };
    struct MissionBanner {
        std::string_view title;
        f32              heading = 0.0f;
        f32              size    = 0.0f;
        f32              height  = 0.0f;
        f32              padding = 0.0f;
        f32              star    = 0.0f;
        f32              show    = 0.0f; // s
        f32              slide   = 0.0f;
        f32              wide    = 1.0f; // at most this share of the width (landscape)
    };
    struct MissionPause {
        f32 gap        = 0.0f;
        f32 wide_width = 1.0f;
        f32 width      = 0.0f;
        f32 padding    = 0.0f;
        f32 header     = 0.0f;
        f32 head_size  = 0.0f;
        f32 row_height = 0.0f;
        f32 bar_gap    = 0.0f;
        f32 text       = 0.0f;
        f32 split      = 0.0f;
        f32 least      = 1.0f; // the spacing shrinks to this share at most
    };
    struct MissionRibbon {
        f32 height  = 0.0f;
        f32 padding = 0.0f;
        f32 size    = 0.0f;
        u32 top     = 0;
        u32 bottom  = 0;
        f32 delay   = 0.0f; // s after the score lands
    };
    struct MissionOver {
        std::string_view one;
        std::string_view more;
        f32              line        = 0.0f;
        f32              line_height = 1.0f;
        std::string_view challenge;
        std::string_view series;
        std::string_view series_coins;
        std::string_view coins;
        MissionRibbon    ribbon{};
    };
    struct Missions {
        std::string_view title;
        MissionsPanel    panel{};
        MissionsHeader   header{};
        MissionRow       row{};
        MissionBar       bar{};
        std::string_view done;
        MissionHint      hint{};
        MissionChallenge challenge{};
        MissionBanner    banner{};
        MissionPause     pause{};
        MissionOver      over{};
    };
    // The celebrations (C37): the end of the game's moments one after the
    // other, in flight, back on the title.
    // A swell: the scale grows by `amount` over the first `rise` of
    // `duration` (quad-out), then comes back (back-out, a small rebound).
    struct Swell {
        f32 amount   = 0.0f;
        f32 rise     = 0.0f; // share of the duration
        f32 duration = 0.0f; // s
    };
    // A burst of sparks: anim::BurstSettings' members, a flat ring on the
    // screen, `gravity` along y (down), in points (view::spark_burst).
    struct SparkBurst {
        u32 count       = 0;
        f32 speed       = 0.0f;
        f32 drag        = 0.0f;
        f32 lifetime    = 0.0f;
        f32 size        = 0.0f;
        f32 jitter      = 0.0f;
        f32 gravity     = 0.0f;
        f32 life_jitter = 0.0f;
    };
    struct Gold {
        u32 top    = 0; // the end's score
        u32 bottom = 0;
        u32 text   = 0; // the HUD's score
        f32 fade   = 0.0f;
    };
    struct Sparks {
        u32        top    = 0;
        u32        bottom = 0;
        f32        inner  = 0.5f;
        u32        most   = 0; // a screen's at most, a frame
        SparkBurst land{};
        SparkBurst star{};
        SparkBurst chip{};
    };
    struct Tally {
        f32        delay    = 0.0f; // after the screen arrives
        f32        duration = 0.0f;
        anim::Ease ease     = anim::Ease::Linear;
        u32        ticks    = 0;
        f32        rise     = 0.0f; // semitones in all
    };
    struct Sheen {
        f32 duration = 0.0f;
        f32 width    = 0.0f; // digits
        f32 strength = 0.0f;
        f32 every    = 0.0f; // s, once golden
    };
    struct CoinsFlight {
        f32        gap     = 0.0f;
        f32        hold    = 0.0f;
        u32        flying  = 0;
        f32        stagger = 0.0f;
        f32        flight  = 0.0f;
        f32        size    = 0.0f;
        f32        arc     = 0.0f;
        anim::Ease ease    = anim::Ease::Linear;
        Swell      arrive{}; // the balance as one lands
    };
    struct Shake {
        f32 amplitude = 0.0f;
        f32 frequency = 0.0f; // Hz
        f32 duration  = 0.0f;
    };
    struct RecordStrike {
        f32   gap  = 0.0f;
        f32   hold = 0.0f;
        Shake shake{};
    };
    struct Stars {
        f32 gap  = 0.0f;
        f32 step = 0.0f; // between two stars
        Pop pop{};
        f32 rise = 0.0f; // semitones a star
    };
    struct Fly {
        f32        delay    = 0.0f;
        f32        duration = 0.0f;
        anim::Ease ease     = anim::Ease::Linear;
        f32        arc      = 0.0f;
    };
    struct Reward {
        f32   gap  = 0.0f;
        f32   hold = 0.0f;
        Swell swell{};
        Fly   fly{};
    };
    struct SeriesFly {
        f32        delay    = 0.0f;
        f32        duration = 0.0f;
        anim::Ease ease     = anim::Ease::Linear;
        f32        arc      = 0.0f;
        f32        size     = 0.0f;
        f32        grow     = 0.0f; // half-way
    };
    struct Series {
        f32       gap = 0.0f;
        SeriesFly fly{};
        Swell     land{}; // the chip
    };
    struct SeriesChip {
        f32 size    = 0.0f;
        f32 star    = 0.0f;
        f32 height  = 0.0f;
        f32 padding = 0.0f;
    };
    struct CelebrationOver {
        f32          budget = 0.0f; // s, from the score's first count
        f32          solo   = 0.0f; // the gallery's
        Tally        tally{};
        Swell        land{};
        Sheen        sheen{};
        CoinsFlight  coins{};
        RecordStrike record{};
        Stars        stars{};
        Reward       reward{};
        Series       series{};
        SeriesChip   chip{};
    };
    struct FlightStar {
        f32 delay = 0.0f;
        Pop pop{};
    };
    struct FlightChallenge {
        std::string_view title;
        u32              color = 0;
    };
    struct FlightRecord {
        Swell            swell{};
        std::string_view text;
        f32              size = 0.0f;
        f32              show = 0.0f;
        f32              fade = 0.0f;
        Pop              pop{};
    };
    struct CelebrationFlight {
        FlightStar      star{};
        FlightChallenge challenge{};
        FlightRecord    record{};
    };
    struct BadgeChange {
        f32    delay = 0.0f; // after the title arrives
        Swell  swell{};
        Timing flip{};
    };
    struct Celebration {
        Gold              gold{};
        Sparks            sparks{};
        CelebrationOver   over{};
        CelebrationFlight flight{};
        BadgeChange       title{};
    };
    struct Transition {
        Timing enter{};
        Timing leave{};
        f32    slide = 0.0f;
        Timing hud{};
    };

    Title       title{};
    Logo        logo{};
    TopBar      top_bar{};
    Button      button{};
    TapToPlay   tap_to_play{};
    Panel       panel{};
    Label       label{};
    Body        body{};
    Heading     heading{};
    Countdown   countdown{};
    Over        over{};
    Credits     credits{};
    News        news{};
    Settings    settings{};
    Shop        shop{};
    Missions    missions{};
    Celebration celebration{};
    Transition  transition{};
};

// clang-format off
inline constexpr MenuStyle kMenuStyle{
    .title = {
        .top = 0xFFE45C,
        .bottom = 0xFF8A1F,
        .outline = {.color = 0x24124F, .width = 0.13f},
        .relief = 0.08f,
        .tilt = -4.0f,
        .size = 56.0f,
    },
    .logo = {
        .lines = {"Grégoire", "2Tours"},
        .size = 76.0f,
        .landscape_size = 58.0f,
        .shift = 0.35f,
        .line_gap = 0.86f,
        .accent = {.text = "2", .scale = 1.18f, .top = 0x9BE8FF, .bottom = 0x2E8CFF},
        .ribbon = {
            .height = 30.0f,
            .padding = 26.0f,
            .size = 20.0f,
            .top = 0x47AEFF,
            .bottom = 0x1F6FE5,
            .outline = {.color = 0x24124F, .width = 2.0f},
        },
    },
    .top_bar = {
        .height = 44.0f,
        .padding = 12.0f,
        .gap = 8.0f,
        .size = 24.0f,
        .icon = 28.0f,
        .trophy = {.top = 0xFFE45C, .bottom = 0xF5A40E, .outline = {.color = 0x7A3F00, .width = 2.0f}},
        .plus = {.size = 32.0f, .radius = 9.0f},
    },
    .button = {
        .size = 88.0f,
        .big_size = 112.0f,
        .radius = 0.25f,
        .border = 3.0f,
        .gap = 30.0f,
        .icon = {.size = 0.5f, .color = 0x1B1A45, .opacity = 0.85f},
        .label = {.size = 22.0f, .big_size = 26.0f, .color = 0xFFE45C},
        .held = {.sink = 0.6f},
        .colors = {
            .green = {.top = 0x7BE35A, .bottom = 0x2E9E2A, .border = 0xE9FFE0},
            .violet = {.top = 0xB98AFF, .bottom = 0x6A3BD6, .border = 0xF1E8FF},
            .blue = {.top = 0x47AEFF, .bottom = 0x1F6FE5, .border = 0xE3F3FF},
        },
    },
    .tap_to_play = {
        .text = "Touchez pour jouer",
        .size = 30.0f,
        .tilt = -3.0f,
        .pulse = {.amount = 0.06f, .period = 1.1f},
        .gap = 26.0f,
    },
    .panel = {.width = 300.0f, .radius = 24.0f, .padding = 18.0f, .opacity = 0.86f},
    .label = {.size = 20.0f, .color = 0xBFD4F5},
    .body = {.size = 20.0f, .line_height = 1.3f},
    .heading = {.size = 24.0f, .gap = 14.0f, .color = 0xFFE45C},
    .countdown = {
        .size = 140.0f,
        .step = 0.375f,
        .pop = {.from = 2.2f, .ease = anim::Ease::BackOut, .duration = 0.16f},
        .fade = {.duration = 0.1f, .ease = anim::Ease::QuadIn},
        .go = {.text = "Go !", .size = 116.0f},
    },
    .over = {
        .score = {.size = 56.0f},
        .roll = {.delay = 0.15f, .duration = 0.9f, .ease = anim::Ease::CubicOut},
        .stat = {.size = 24.0f, .height = 40.0f},
        .record = {
            .slot = 44.0f,
            .badge = {
                .text = "Nouveau record !",
                .first = "Premier record !",
                .height = 34.0f,
                .padding = 22.0f,
                .size = 22.0f,
                .top = 0xFF7A9C,
                .bottom = 0xE0245E,
                .outline = {.color = 0x24124F, .width = 2.0f},
                .tilt = -4.0f,
                .pop = {.from = 2.0f, .ease = anim::Ease::BackOut, .duration = 0.2f},
            },
            .previous = {.text = "Record : ", .size = 20.0f, .icon = 22.0f},
        },
    },
    .credits = {.fade = 24.0f},
    .news = {
        .upcoming = 0x9BE8FF,
        .text = {.body = 16.0f, .heading = 20.0f, .date = 14.0f, .line_height = 1.4f, .heading_gap = 12.0f},
        .bullet = {.size = 6.0f, .gap = 8.0f, .color = 0xFFE45C},
        .item_gap = 6.0f,
        .width = 340.0f,
    },
    .settings = {
        .row = {.height = 56.0f, .wide_height = 44.0f, .size = 26.0f},
        .wide_title = 0.8f,
        .label_gap = 14.0f,
        .track = {
            .height = 40.0f,
            .inset = 4.0f,
            .off = {.top = 0x5B6894, .bottom = 0x323D6B, .border = 0xC9D3F0},
            .knob = {.top = 0xFFFFFF, .bottom = 0xE6ECF8, .outline = 0x24124F, .shadow = {.offset = 1.5f, .blur = 3.0f, .opacity = 0.25f}},
            .slide = {.duration = 0.16f, .ease = anim::Ease::CubicOut},
        },
        .slider = {
            .steps = 6,
            .notch = {.size = 6.0f, .on = {.color = 0xFFFFFF, .opacity = 0.6f}, .off = {.color = 0xC9D3F0, .opacity = 0.45f}},
            .held = {.grow = 1.15f},
        },
        .selector = {
            .values = {"Auto", "Haut", "Moyen", "Bas"},
            .size = 22.0f,
            .arrow = {.size = 0.5f, .color = 0x1B1A45, .opacity = 0.85f},
            .shift = 16.0f,
        },
    },
    .shop = {
        .title = "Hangar",
        .bar_title = 0.6f,
        .card = {
            .width = 112.0f,
            .height = 128.0f,
            .wide_height = 112.0f,
            .gap = 12.0f,
            .radius = 18.0f,
            .padding = 12.0f,
            .selected = {.grow = 1.08f, .border = 4.0f, .color = 0xFFE45C},
        },
        .swatch = {.size = 18.0f, .gap = 6.0f, .outline = 2.0f},
        .name = {.size = 22.0f},
        .status = {.size = 22.0f, .owned = "Possédée", .equipped = "Équipée", .equipped_color = 0x7BE35A, .poor = 0.45f},
        .detail = {.size = 40.0f, .tier = 20.0f, .gap = 10.0f},
        .tiers = {.free = 0xBFD4F5, .common = 0xBFD4F5, .fine = 0xD9C2FF, .rare = 0xFFE45C},
        .action = {.width = 220.0f, .height = 64.0f, .size = 28.0f, .missing = "Il manque "},
        .confirm = {.title = "Acheter ?", .after = "Solde après : ", .no = "Annuler", .button = 52.0f, .width = 320.0f},
        .loading = {.text = "Chargement…", .unavailable = "Indisponible", .size = 20.0f, .height = 36.0f, .padding = 16.0f},
        .crafts = {
            .name = 36.0f,
            .gap = 8.0f,
            .dot = {.size = 10.0f, .gap = 10.0f, .off = 0.4f},
            .arrow = 56.0f,
            .chip = {.size = 20.0f, .height = 32.0f, .padding = 12.0f, .gap = 6.0f},
            .lock = {.body = 0xFFE45C, .shackle = 0xFFE45C, .outline = 0x24124F},
            .included = "Avec l'appareil",
            .buy = "Acheter l'appareil",
        },
    },
    .missions = {
        .title = "Missions",
        .panel = {.width = 340.0f, .wide_width = 330.0f, .gap = 14.0f},
        .header = {.size = 24.0f, .multiplier = 30.0f, .star = 28.0f, .height = 40.0f},
        .row = {.height = 76.0f, .wide_height = 58.0f, .text = 19.0f, .wide_text = 17.0f, .line_height = 1.15f, .star = 26.0f, .gap = 10.0f},
        .bar = {.height = 12.0f, .count = 16.0f, .gap = 8.0f},
        .done = "Fait !",
        .hint = {.size = 17.0f, .next = "Les trois finies : ×", .capped = "Les trois finies : +", .coins = " pièces"},
        .challenge = {
            .title = "Défi du jour",
            .text = 19.0f,
            .date = 17.0f,
            .reward = 24.0f,
            .once = "Une fois par jour",
            .won = "Réussi ! Revenez demain",
            .action = "Jouer le défi",
            .width = 220.0f,
            .height = 64.0f,
            .size = 24.0f,
        },
        .banner = {.title = "Mission accomplie !", .heading = 15.0f, .size = 19.0f, .height = 56.0f, .padding = 14.0f, .star = 26.0f, .show = 2.0f, .slide = 60.0f, .wide = 0.4f},
        .pause = {.gap = 24.0f, .wide_width = 0.44f, .width = 340.0f, .padding = 20.0f, .header = 46.0f, .head_size = 20.0f, .row_height = 64.0f, .bar_gap = 10.0f, .text = 16.0f, .split = 22.0f, .least = 0.6f},
        .over = {
            .one = "Mission accomplie",
            .more = "Missions accomplies",
            .line = 18.0f,
            .line_height = 1.45f,
            .challenge = "Défi du jour réussi : +",
            .series = "Série terminée : ×",
            .series_coins = "Série terminée : +",
            .coins = " pièces !",
            .ribbon = {.height = 34.0f, .padding = 22.0f, .size = 21.0f, .top = 0x7BE35A, .bottom = 0x2E9E2A, .delay = 0.35f},
        },
    },
    .celebration = {
        .gold = {.top = 0xFFFBE6, .bottom = 0xFFB300, .text = 0xFFD43B, .fade = 0.2f},
        .sparks = {
            .top = 0xFFFFFF,
            .bottom = 0xFFE45C,
            .inner = 0.32f,
            .most = 64,
            .land = {.count = 14, .speed = 320.0f, .drag = 6.0f, .lifetime = 0.6f, .size = 13.0f, .jitter = 0.5f, .gravity = 140.0f, .life_jitter = 0.3f},
            .star = {.count = 6, .speed = 170.0f, .drag = 7.0f, .lifetime = 0.4f, .size = 9.0f, .jitter = 0.4f, .gravity = 0.0f, .life_jitter = 0.2f},
            .chip = {.count = 10, .speed = 220.0f, .drag = 7.0f, .lifetime = 0.5f, .size = 10.0f, .jitter = 0.5f, .gravity = 80.0f, .life_jitter = 0.3f},
        },
        .over = {
            .budget = 3.0f,
            .solo = 0.5f,
            .tally = {.delay = 0.3f, .duration = 0.9f, .ease = anim::Ease::QuartOut, .ticks = 16, .rise = 12.0f},
            .land = {.amount = 0.28f, .rise = 0.3f, .duration = 0.4f},
            .sheen = {.duration = 0.5f, .width = 1.6f, .strength = 0.85f, .every = 2.4f},
            .coins = {.gap = 0.08f, .hold = 0.2f, .flying = 6, .stagger = 0.05f, .flight = 0.32f, .size = 24.0f, .arc = 60.0f, .ease = anim::Ease::QuadIn, .arrive = {.amount = 0.25f, .rise = 0.3f, .duration = 0.2f}},
            .record = {.gap = 0.06f, .hold = 0.28f, .shake = {.amplitude = 5.0f, .frequency = 22.0f, .duration = 0.3f}},
            .stars = {.gap = 0.08f, .step = 0.13f, .pop = {.from = 0.2f, .ease = anim::Ease::BackOut, .duration = 0.3f}, .rise = 2.0f},
            .reward = {.gap = 0.06f, .hold = 0.25f, .swell = {.amount = 0.45f, .rise = 0.35f, .duration = 0.25f}, .fly = {.delay = 0.18f, .duration = 0.36f, .ease = anim::Ease::QuadIn, .arc = 50.0f}},
            .series = {
                .gap = 0.08f,
                .fly = {.delay = 0.15f, .duration = 0.42f, .ease = anim::Ease::CubicInOut, .arc = 70.0f, .size = 34.0f, .grow = 0.35f},
                .land = {.amount = 0.5f, .rise = 0.3f, .duration = 0.35f},
            },
            .chip = {.size = 20.0f, .star = 18.0f, .height = 30.0f, .padding = 10.0f},
        },
        .flight = {
            .star = {.delay = 0.18f, .pop = {.from = 0.2f, .ease = anim::Ease::BackOut, .duration = 0.35f}},
            .challenge = {.title = "Défi du jour réussi !", .color = 0x7BE35A},
            .record = {
                .swell = {.amount = 0.35f, .rise = 0.3f, .duration = 0.45f},
                .text = "Record !",
                .size = 20.0f,
                .show = 1.2f,
                .fade = 0.25f,
                .pop = {.from = 1.8f, .ease = anim::Ease::BackOut, .duration = 0.2f},
            },
        },
        .title = {.delay = 0.55f, .swell = {.amount = 0.6f, .rise = 0.3f, .duration = 0.5f}, .flip = {.duration = 0.25f, .ease = anim::Ease::CubicOut}},
    },
    .transition = {
        .enter = {.duration = 0.3f, .ease = anim::Ease::BackOut},
        .leave = {.duration = 0.18f, .ease = anim::Ease::CubicIn},
        .slide = 40.0f,
        .hud = {.duration = 0.25f, .ease = anim::Ease::BackOut},
    },
};
// clang-format on

} // namespace g2t::view

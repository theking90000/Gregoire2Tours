#pragma once

#include <g2t/core/math/rect.hpp>
#include <g2t/core/types.hpp>
#include <g2t/input/event.hpp>
#include <g2t/ui/batch.hpp>
#include <g2t/ui/buttons.hpp>
#include <g2t/ui/font.hpp>
#include <g2t/ui/layout.hpp>
#include <g2t/view/celebration.hpp>
#include <g2t/view/debug_overlay.hpp>
#include <g2t/view/flow.hpp>
#include <g2t/view/mission_bricks.hpp>
#include <g2t/view/ui_bricks.hpp>

#include <array>
#include <optional>
#include <span>
#include <string_view>

namespace g2t::view {

// What the game did to the missions (C31, decision 7), given by the app
// (progress::MissionOutcome): the missions done in it, the daily challenge
// won, the series ended. Nothing: no panel. The texts are copied.
struct OverMissions {
    std::array<std::string_view, kMissionSlots> done{}; // the missions done in this game
    usize                                       done_count = 0;
    u64                                         challenge  = 0; // the challenge won: its coins
    u32 series = 0; // the series ended: the next game's multiplier
    u64 coins  = 0; // the series ended past the cap: its coins

    [[nodiscard]] bool empty() const noexcept {
        return done_count == 0 && challenge == 0 && series == 0 && coins == 0;
    }
};

// What the end of the game shows, given by the app from the rules and the
// progression (progress::Outcome, C14: the view does not know them).
struct OverFrame {
    f64          score         = 0.0;   // points
    f64          distance      = 0.0;   // metres flown
    u32          coins         = 0;     // taken this game
    u64          previous_best = 0;     // the record before this game (0: none yet)
    bool         new_best      = false; // this game beat it
    bool         first_game    = false; // the very first game counted
    OverMissions missions{};            // C31
    u64          balance = 0;           // C37: the balance before this game (its coins join it)
};

// What the card says of the record (C14 decision 8, choices 13 and 14): a
// record beaten (« Nouveau record ! »), the very first game's (« Premier
// record ! »), on a ribbon; else the previous record (« Record : 18250 »);
// nothing when there is none (a first game of 0 points).
enum class RecordNote : u8 { None, Beaten, First, Previous };
[[nodiscard]] RecordNote record_note(const OverFrame& frame) noexcept;

// The end's layout as the gallery's mock-up draws it (drawOver in
// tools/gallery/menus.js): the numbers that are not charter values.
// Lengths in charter points (× the layout scale).
struct OverTuning {
    // The title's centre: upright, a share of the safe height from its top;
    // on a wide screen, a margin under the top.
    f32 portrait_title = 0.14f;
    // Upright, the card under the title (× the title's size), the row this
    // far under the card; on a wide screen, side by side this far apart,
    // the card's middle at this share of the safe height.
    f32 card_below     = 0.9f;
    f32 row_below      = 24.0f;
    f32 between        = 36.0f;
    f32 landscape_card = 0.47f;
    // The score's line in the card (× its size).
    f32 score_line = 0.8f;
    // The coin in its pill (× the HUD's coin).
    f32 coin = 0.9f;
    // Between the trophy and the previous record (C14).
    f32 record_gap = 6.0f;
    // From this many metres, the distance is in kilometres.
    f64 kilometres_from = 10'000.0;
    // Points around a button that still press it (HudTuning::touch_slop).
    f32 touch_slop = 6.0f;
    // The missions' panel (C31, the mock-up's drawMissionsOver): this far
    // under the card (upright) or the row's labels (wide); in it, its
    // padding (× the panel's), the label's line (× its size), the star
    // (× the line's size), the gap after it, the ribbon's gap above.
    f32 missions_gap     = 12.0f;
    f32 missions_padding = 0.7f;
    f32 missions_label   = 1.3f;
    f32 missions_star    = 1.1f;
    f32 missions_indent  = 8.0f;
    f32 ribbon_gap       = 10.0f;
    f32 missions_least   = 0.7f; // the panel shrinks to this at most (wide, many lines)
    // C37: the widest balance the title keeps clear of on a wide screen.
    std::string_view widest_balance = "00000";
    // The chip « ★ ×N » in the card's corner (× the card's padding).
    f32 chip_right = 0.6f;
    f32 chip_top   = 0.5f;
    // The challenge's « +250 » flying (× the missions' line).
    f32 reward_size = 1.3f;
};

// Where the end's parts are on a screen, in points, at rest.
struct OverLayout {
    static constexpr usize kButtons = 2; // « Rejouer », « Menu »

    f32                        scale = 1.0f;
    Vec2                       title{}; // the centre of the title's capitals
    f32                        title_size = 0.0f;
    Rect                       card{};     // the panel
    Rect                       record{};   // the record's line under the score (C14; empty: none)
    Rect                       distance{}; // its two pills
    Rect                       coins{};
    std::array<Rect, kButtons> buttons{};
    std::array<Rect, kButtons> touches{};
    Rect                       missions{}; // C31's panel (empty: nothing to say)
    f32  missions_scale = 1.0f;            // its content's (the layout's, less when room is short)
    Rect balance{};                        // C37: the balance's pill, top right (at rest)
};

// The end of the game (C13 T5, decisions 8, 19): once the crash has played
// out, the HUD leaves (view::hud_presence) and a veil, the title « Partie
// terminée » and a narrow card arrive: the score rolling up to its value,
// the record under it (C14: a ribbon striking as the score lands when it is
// beaten, else the previous record), the distance and the coins taken; then
// « Rejouer » (big, green) and « Menu ». Upright, stacked; on a wide screen, the card and the row
// side by side, above the plane. With missions done (C31): a panel under the card (upright) or
// under the row (wide), « Mission accomplie » and each one after a lit star, the challenge won,
// « Série terminée : ×N ! » on a green ribbon striking after the score. It follows view::Flow: it
// arrives on Over and leaves for a new game or the title, keeping the ended game's numbers. Built
// into its own ui::Batch each frame; never allocates.
//
// C37: the balance at the top right, and the celebrations one after the
// other (view::over_plan, decision 3): the score counts fast then slowly,
// lands with a swell, a sheen and sparks; the game's coins fly to the
// balance; a record turns the score gold, its ribbon strikes and the card
// shakes; the missions' stars light one by one; the challenge's « +250 »
// jumps and flies to the balance; the series' « ×N » flies to a chip
// « ★ ×N » in the card's corner. A touch off the buttons lands all of it at
// once (the buttons always work). Its sounds: cues().
//
//     over.update(flow.screen(), flow.previous(), {.score = …}, dt);
//     over.build(screen);
class OverScreen {
public:
    explicit OverScreen(ui::Font font, const OverTuning& tuning = {});

    // An input event, through the buttons of the last frame built.
    [[nodiscard]] ScreenInput feed(const input::Event& event) noexcept;

    // The screens and the game's numbers this frame (kept from the end on:
    // the next game's are not shown as the screen leaves); `dt` (s, real
    // time) moves the transitions.
    void update(GameScreen screen, GameScreen previous, const OverFrame& frame, f32 dt) noexcept;

    // Lays the screen out and fills the batch (empty unless the end is up
    // or leaving).
    void build(const ui::Screen& screen) noexcept;

    [[nodiscard]] const ui::Batch&  batch() const noexcept { return batch_; }
    [[nodiscard]] const OverLayout& layout() const noexcept { return layout_; }
    // The numbers as shown this frame, rolling up to the game's.
    [[nodiscard]] std::string_view score_text() const noexcept { return score_.view(); }
    [[nodiscard]] std::string_view distance_text() const noexcept { return distance_.view(); }
    [[nodiscard]] std::string_view coins_text() const noexcept { return coins_.view(); }
    // What the card says of the record (empty: nothing).
    [[nodiscard]] RecordNote       record() const noexcept { return note_; }
    [[nodiscard]] std::string_view record_text() const noexcept { return record_.view(); }
    // The missions' lines (C31): the challenge's, the series' ribbon.
    [[nodiscard]] std::string_view challenge_text() const noexcept { return challenge_.view(); }
    [[nodiscard]] std::string_view series_text() const noexcept { return series_.view(); }
    // C37: the celebrations planned, the time they are at (the screen's, or
    // past the end once a touch landed them), the balance shown, the sounds
    // asked for by the last update.
    [[nodiscard]] const OverPlan&      plan() const noexcept { return plan_; }
    [[nodiscard]] f32                  celebration_time() const noexcept { return at_; }
    [[nodiscard]] std::string_view     balance_text() const noexcept { return balance_.view(); }
    [[nodiscard]] std::span<const Cue> cues() const noexcept { return cues_.view(); }
    [[nodiscard]] u32                  sparks() const noexcept { return sparks_.drawn(); }

private:
    // A text formatted without allocating; its length, not a view of
    // itself, so that the screen stays copyable.
    struct ShortText {
        std::array<char, 24> chars{};
        usize                size = 0;

        [[nodiscard]] std::string_view view() const noexcept { return {chars.data(), size}; }
    };

    // Where the flights start and end, as drawn this frame.
    struct Flights {
        Vec2                card_coin{}; // the coin of the card's « +N »
        Vec2                bank_coin{}; // the balance's
        std::optional<Vec2> reward;      // the missions' « +250 »
        std::optional<Vec2> ribbon;      // the series' ribbon
        std::optional<Vec2> chip;        // the chip's star
        Vec2                score{};     // the score's centre
    };

    [[nodiscard]] OverLayout layout_on(const ui::Screen& screen) const noexcept;
    void                     format(f32 roll) noexcept;
    void                     draw(const Presence& look, bool touchable) noexcept;
    void                     draw_card(f32 dx, f32 dy, f32 alpha, Flights& flights) noexcept;
    void                     draw_score(Vec2 centre, f32 size, f32 alpha) noexcept;
    void                     draw_record(f32 dx, f32 dy, f32 alpha) noexcept;
    [[nodiscard]] f32        missions_height(f32 scale) const noexcept; // 0: no panel
    void                     draw_missions(f32 dy, f32 alpha, Flights& flights) noexcept;
    void                     draw_balance(f32 dy, f32 alpha, Flights& flights) noexcept;
    void                     draw_chip(const Rect& card, f32 alpha, Flights& flights) noexcept;
    void                     draw_flights(f32 alpha, const Flights& flights) noexcept;
    void                     celebrate(GameScreen screen, f32 dt) noexcept;
    [[nodiscard]] f32        since(std::optional<f32> moment) const noexcept; // < 0: not yet
    [[nodiscard]] u64        balance_now() const noexcept;

    ui::Font    font_;
    OverTuning  tuning_;
    ScreenClock clock_;
    OverFrame   frame_;
    Vec2        size_{};

    ShortText  score_;
    ShortText  distance_;
    ShortText  final_distance_; // the widest it gets: its size is fitted once
    ShortText  coins_;
    RecordNote note_ = RecordNote::None;
    TextLine   record_;
    // The missions' (C31): their texts kept, the challenge's and the
    // series' lines.
    std::array<MissionText, kMissionSlots> done_{};
    TextLine                               challenge_;
    TextLine                               series_;
    // The celebrations (C37).
    OverPlan           plan_;
    f32                at_ = 0.0f;    // their time (the screen's, or past the end)
    std::optional<f32> skipped_;      // the screen's time of the touch that landed them
    bool               skip_ = false; // a touch since the last update
    bool               over_ = false; // on the end at the last update
    Cues               cues_;
    SparkBudget        sparks_;
    TextLine           balance_;
    TextLine           reward_; // « +250 »
    TextLine           flying_; // « ×5 » or « +500 »
    TextLine           chip_;   // « ×4 » then « ×5 »

    OverLayout  layout_;
    ui::Batch   batch_;
    ui::Buttons buttons_;
};

// A distance as the end shows it: whole metres (« 812 m »), kilometres with
// a decimal comma from `kilometres_from` metres on (« 12,4 km »). Writes
// into `out`, returns the length.
[[nodiscard]] usize format_distance(f64 metres, f64 kilometres_from,
                                    std::array<char, 24>& out) noexcept;

} // namespace g2t::view

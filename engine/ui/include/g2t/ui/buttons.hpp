#pragma once

#include <g2t/core/math/rect.hpp>
#include <g2t/core/types.hpp>
#include <g2t/input/event.hpp>

#include <array>
#include <optional>

namespace g2t::ui {

// Names a button for its owner (the HUD's pause, a menu's entries).
using ButtonId = u8;

// What a pointer event did to the buttons.
struct ButtonResult {
    // The event belongs to a contact that began on a button: it is not for
    // the game's gestures.
    bool claimed = false;
    // Released on the button it was pressed on: the button is pressed.
    std::optional<ButtonId> pressed;
};

// The interface's touchable zones, and the contacts that began on them.
//
// A contact (finger or mouse button) that goes down on a zone belongs to
// that zone until it ends: its events are claimed, so the game's gesture
// recogniser never sees them, and a touch on a button never becomes a
// swipe (C12, decision 9). It presses the button when it is released over
// the zone; sliding off and letting go cancels it. A contact that goes down
// elsewhere is never claimed, even when it then crosses a button: swipes
// next to a button are untouched. Several contacts at once each follow
// their own zone.
//
// The zones are those of the last frame laid out (what the player saw),
// normalized like input positions. Fixed capacity, never allocates.
//
//     buttons.clear();                          // laying the frame out
//     buttons.add(kPause, screen.normalized(zone));
//     ...
//     const ui::ButtonResult result = buttons.feed(event); // next frame's events
//     if (!result.claimed) { controls.feed(event); }
class Buttons {
public:
    static constexpr usize kMaxButtons  = 16;
    static constexpr usize kMaxContacts = 4;

    // Forgets the zones (not the contacts), before laying a frame out.
    void clear() noexcept { zone_count_ = 0; }

    // A touchable zone, normalized to [0, 1] from the screen's top left.
    // The first zone added wins where zones overlap.
    void add(ButtonId id, const Rect& zone) noexcept;

    [[nodiscard]] ButtonResult feed(const input::Event& event) noexcept;

    // A contact went down on the button and is over it now: to draw it
    // pressed.
    [[nodiscard]] bool held(ButtonId id) const noexcept;

private:
    struct Zone {
        ButtonId id = 0;
        Rect     rect{};
    };
    struct Contact {
        bool               active  = false; // a slot in use
        input::PointerKind kind    = input::PointerKind::Touch;
        input::PointerId   pointer = 0;
        ButtonId           button  = 0;
        bool               over    = true; // over its button's zone
    };

    [[nodiscard]] const Zone* zone_at(Vec2 position) const noexcept;
    [[nodiscard]] bool        over(ButtonId id, Vec2 position) const noexcept;
    [[nodiscard]] Contact*    contact_of(const input::Event& event) noexcept;
    [[nodiscard]] Contact*    free_contact() noexcept;

    std::array<Zone, kMaxButtons>     zones_{};
    usize                             zone_count_ = 0;
    std::array<Contact, kMaxContacts> contacts_{};
};

} // namespace g2t::ui

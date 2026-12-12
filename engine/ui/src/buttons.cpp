#include <g2t/core/assert.hpp>
#include <g2t/ui/buttons.hpp>

#include <algorithm>
#include <span>

namespace g2t::ui {

void Buttons::add(ButtonId id, const Rect& zone) noexcept {
    G2T_ASSERT(zone_count_ < zones_.size(), "too many buttons on screen");
    if (zone_count_ < zones_.size()) {
        zones_[zone_count_++] = {.id = id, .rect = zone};
    }
}

const Buttons::Zone* Buttons::zone_at(Vec2 position) const noexcept {
    const auto zones = std::span(zones_).first(zone_count_);
    const auto found =
        std::ranges::find_if(zones, [&](const Zone& zone) { return zone.rect.contains(position); });
    return found == zones.end() ? nullptr : &*found;
}

bool Buttons::over(ButtonId id, Vec2 position) const noexcept {
    return std::ranges::any_of(std::span(zones_).first(zone_count_), [&](const Zone& zone) {
        return zone.id == id && zone.rect.contains(position);
    });
}

Buttons::Contact* Buttons::contact_of(const input::Event& event) noexcept {
    for (Contact& contact : contacts_) {
        if (contact.active && contact.kind == event.kind && contact.pointer == event.pointer) {
            return &contact;
        }
    }
    return nullptr;
}

Buttons::Contact* Buttons::free_contact() noexcept {
    for (Contact& contact : contacts_) {
        if (!contact.active) {
            return &contact;
        }
    }
    return nullptr;
}

ButtonResult Buttons::feed(const input::Event& event) noexcept {
    if (event.type == input::EventType::FocusLost) {
        contacts_.fill({}); // nothing pressed; the game still sees the focus loss
        return {};
    }
    if (!event.is_pointer()) {
        return {};
    }
    Contact* const contact = contact_of(event);

    if (event.type == input::EventType::PointerDown) {
        if (contact != nullptr) {
            *contact = {}; // its release was lost: start over
        }
        const Zone* const zone = zone_at(event.position);
        Contact* const    free = free_contact();
        if (zone == nullptr || free == nullptr) {
            return {};
        }
        *free = {.active = true, .kind = event.kind, .pointer = event.pointer, .button = zone->id};
        return {.claimed = true, .pressed = std::nullopt};
    }
    if (contact == nullptr) {
        return {}; // hover, or a contact that began outside the buttons
    }
    contact->over = over(contact->button, event.position);
    if (event.type == input::EventType::PointerMove) {
        return {.claimed = true, .pressed = std::nullopt};
    }
    const bool     pressed = event.type == input::EventType::PointerUp && contact->over;
    const ButtonId button  = contact->button;
    *contact               = {}; // released or cancelled
    return {.claimed = true, .pressed = pressed ? std::optional(button) : std::nullopt};
}

bool Buttons::held(ButtonId id) const noexcept {
    return std::ranges::any_of(contacts_, [&](const Contact& contact) {
        return contact.active && contact.button == id && contact.over;
    });
}

} // namespace g2t::ui

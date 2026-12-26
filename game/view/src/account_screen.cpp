#include <g2t/view/account_screen.hpp>
#include <g2t/view/debug_overlay.hpp>

#include <algorithm>

namespace g2t::view {
namespace {
using Action                       = AccountAction;
using Page                         = AccountPage;
constexpr auto&            kColors = kMenuStyle.button.colors;
constexpr std::string_view kKeys   = "0123456789abcdef";
using Keypad                       = std::array<ui::Buttons, 2>;

[[nodiscard]] std::string_view letters(const AccountFrame& state) noexcept {
    if (state.numbers) {
        return "1234567890_-";
    }
    return state.uppercase ? "AZERTYUIOPQSDFGHJKLMWXCVBN_-" : "azertyuiopqsdfghjklmwxcvbn_-";
}

// Five rows of controls. In landscape the instructions move to their left
// so the keypad can keep the same touch targets on a short screen.
class Panel {
public:
    Panel(ui::Batch& batch, const ui::Font& font, const ui::Screen& screen, ui::Buttons& buttons,
          Keypad& keypad)
        : batch_(batch), font_(font), screen_(screen), buttons_(buttons), keypad_(keypad) {
        const auto room  = screen.safe.size();
        const bool wide  = room.x > room.y * 1.25f;
        const f32  width = kMenuStyle.panel.width;
        const f32  row   = kMenuStyle.top_bar.height + kUiStyle.gap;
        const Vec2 extent{width * (wide ? 2.0f : 1.0f), row * (wide ? 5.0f : 8.0f)};
        const f32  pad = kUiStyle.margin;
        scale_ =
            std::min({screen.scale, room.x / (extent.x + 4 * pad), room.y / (extent.y + 4 * pad)});
        const Rect inner = centred(screen.safe.center(), extent * scale_);
        batch.box({.max = screen.size}, veil());
        batch.box(inflated(inner, pad * scale_), panel(scale_));
        width_         = width * scale_;
        row_           = row * scale_;
        const f32 left = inner.min.x + width_ * 0.5f;
        center_        = {left, wide ? inner.center().y : inner.min.y + 1.5f * row_};
        actions_       = {inner.max.x - width_, inner.max.y - 5 * row_};
    }

    void heading(std::string_view title, std::string_view first = {},
                 std::string_view second = {}) {
        centred_title(batch_, font_, title, {center_.x, center_.y - row_},
                      fitted_size(font_, title, kMenuStyle.title.size * scale_, width_), 1,
                      ui::Digits::Proportional, 0);
        line(first, -0.27f, kMenuStyle.body.size, kUiStyle.text.color);
        line(second, 0.28f, kMenuStyle.body.size, kUiStyle.text.color);
    }

    void line(std::string_view text, f32 y, f32 size, u32 color) {
        centred_text(batch_, font_, text, {center_.x, center_.y + y * row_},
                     text_style(fitted_size(font_, text, size * scale_, width_), color));
    }

    void choice(Action action, std::string_view label, int row,
                const MenuStyle::Face& face = kColors.blue, int column = 0, int columns = 1,
                bool enabled = true) {
        const auto id = static_cast<ui::ButtonId>(action);
        draw(buttons_, id, label, cell(row, column, columns), face, enabled);
    }

    void keypad(const AccountFrame& state) {
        const bool             recovery = state.page == Page::Recover;
        const usize            length   = recovery ? 32 : 8;
        const std::string_view code     = state.code;
        const auto             count    = text_line("{} / {}", code.size(), length);
        heading(recovery ? "Code de secours" : "Valider un appareil",
                recovery ? code.substr(0, 16) : "Code du nouvel appareil",
                recovery ? code.substr(std::min<usize>(16, code.size())) : code);
        if (state.message.empty()) {
            line(count.view(), 0.93f, kMenuStyle.label.size, kMenuStyle.label.color);
        }
        const int columns = recovery ? 4 : 3;
        const int keys    = recovery ? 16 : 10;
        for (int i = 0; i < keys; ++i) {
            const int  number = i == 0 ? 10 : i - 1;
            const int  pos    = recovery ? i : number;
            const auto key    = static_cast<ui::ButtonId>(i);
            draw(keypad_.front(), key, kKeys.substr(key, 1),
                 cell(pos / columns, pos % columns, columns), kColors.blue, code.size() < length);
        }
        choice(Action::Back, "Retour", 4, kColors.violet, 0, 3);
        choice(Action::Undo, "Effacer", 4, kColors.blue, 1, 3, !code.empty());
        choice(Action::Confirm, recovery ? "Suite" : "Valider", 4, kColors.green, 2, 3,
               code.size() == length);
    }

    void username(const AccountFrame& state) {
        const auto text = text_line("{}|", state.code);
        heading("Pseudo public", text.view(), "3 à 16 lettres sans accent, 0-9, _ ou -");
        const auto keys    = letters(state);
        const int  columns = state.numbers ? 3 : 7;
        for (usize i = 0; i < keys.size(); ++i) {
            const auto key   = static_cast<ui::ButtonId>(i);
            const auto index = static_cast<int>(i);
            draw(keypad_.at(i / ui::Buttons::kMaxButtons), key, keys.substr(i, 1),
                 cell(index / columns, index % columns, columns), kColors.blue,
                 state.code.size() < kUsernameMax);
        }
        choice(Action::Back, "Retour", 4, kColors.violet, 0, 5);
        choice(Action::Shift, state.uppercase ? "abc" : "ABC", 4, kColors.blue, 1, 5,
               !state.numbers);
        choice(Action::Numbers, state.numbers ? "Lettres" : "123", 4, kColors.blue, 2, 5);
        choice(Action::Undo, "Effacer", 4, kColors.blue, 3, 5, !state.code.empty());
        choice(Action::Confirm, "OK", 4, kColors.green, 4, 5, valid_username(state.code));
    }

    void devices(const AccountFrame& state) {
        if (state.devices.empty()) {
            heading("Appareils", "Actualisez la liste.");
        } else {
            const std::string_view key = state.devices.at(state.selected);
            const auto             index =
                text_line("Appareil {} / {}", state.selected + 1, state.devices.size());
            const bool here = state.self == key;
            heading(index.view(), here ? "Cet appareil" : "Autre appareil", key.substr(0, 12));
            choice(Action::Previous, "Précédent", 0, kColors.blue, 0, 2, state.selected > 0);
            choice(Action::Next, "Suivant", 0, kColors.blue, 1, 2,
                   state.selected + 1 < state.devices.size());
            if (!here) {
                choice(Action::Remove, "Retirer cet appareil", 2, kColors.violet);
            }
        }
        choice(Action::Refresh, "Actualiser", 3);
        choice(Action::Back, "Retour", 4, kColors.violet);
    }

    void home(const AccountFrame& state) {
        if (state.name.empty()) {
            heading("Compte", "Sans e-mail ni mot de passe", "Le jeu reste accessible hors ligne.");
            choice(Action::Create, "Créer un compte", 0, kColors.green);
            choice(Action::Link, "Lier cet appareil", 1);
            choice(Action::Recover, "Code de secours", 2);
        } else {
            heading("Compte", state.username.empty() ? state.name : state.username,
                    state.self.empty() ? "Actualisez pour vérifier." : state.sync);
            choice(Action::Username,
                   state.username.empty() ? "Choisir un pseudo" : "Modifier le pseudo", 0,
                   kColors.green);
            choice(Action::Approve, "Valider un appareil", 1);
            choice(Action::Devices, "Mes appareils", 2);
            choice(Action::Security, "Sécurité du compte", 3, kColors.violet);
        }
        choice(Action::Back, "Retour", 4, kColors.violet, 0, 2);
        choice(Action::Refresh, "Actualiser", 4, kColors.blue, 1, 2);
    }

    void ranking(const AccountFrame& state) {
        const auto& board    = state.ranking;
        auto        name     = text_line("Connectez-vous pour apparaître ici.");
        auto        personal = text_line("Réglages · Compte");
        if (board) {
            const auto& me = board->me;
            if (!me.name.empty()) {
                name     = text_line("{}", me.label());
                personal = me.rank == 0 ? text_line("Terminez un vol pour entrer.")
                                        : text_line("Rang {} · {} points", me.rank, me.score);
            }
            if (board->top.empty()) {
                middle("Aucun score pour le moment.", 1);
            }
            const auto first  = cell(0, 0, 1);
            const auto height = row_ * 0.4f;
            const auto top    = actions_.y;
            const auto size   = kMenuStyle.news.text.body * scale_;
            for (const auto& entry : board->top) {
                const f32  y = top + (static_cast<f32>(entry.rank) - 0.5f) * height;
                const auto color =
                    entry.name == me.name ? kMenuStyle.heading.color : kUiStyle.text.color;
                const auto rank   = text_line("{}", entry.rank);
                const auto points = text_line("{}", entry.score);
                const auto label  = entry.label();
                right_text(batch_, font_, rank.view(), {first.min.x + width_ * 0.09f, y},
                           text_style(size, color));
                left_text(batch_, font_, label, {first.min.x + width_ * 0.15f, y},
                          text_style(fitted_size(font_, label, size, width_ * 0.54f), color));
                right_text(
                    batch_, font_, points.view(), {first.max.x, y},
                    text_style(fitted_size(font_, points.view(), size, width_ * 0.28f), color));
            }
        } else if (!state.name.empty() && state.can_manage) {
            name     = text_line("{}", state.username.empty() ? state.name : state.username);
            personal = {};
        }
        heading("Classement", name.view(), personal.view());
        line(state.ranking_status.empty() ? state.score_status : state.ranking_status, 0.93f,
             kMenuStyle.news.text.body, kMenuStyle.heading.color);
        choice(Action::Back, "Retour", 4, kColors.violet, 0, 2);
        choice(Action::Ranking, "Actualiser", 4, kColors.blue, 1, 2);
    }

    void show(const AccountFrame& state) {
        if (state.busy) {
            heading("En ligne", "Connexion en cours…");
            choice(Action::Back, "Retour aux réglages", 4);
            return;
        }
        line(state.message, 0.93f, kMenuStyle.news.text.body, kMenuStyle.heading.color);
        switch (state.page) {
        case Page::Home: home(state); return;
        case Page::Username: username(state); return;
        case Page::Security:
            heading("Sécurité du compte");
            choice(Action::Renew, "Nouveau code de secours", 0);
            choice(Action::Erase, "Supprimer le compte", 1, kColors.violet);
            choice(Action::Back, "Retour", 4, kColors.violet);
            return;
        case Page::Devices: devices(state); return;
        case Page::Recover:
        case Page::Approve: keypad(state); return;
        case Page::Link:
            heading("Code de liaison", "Sur l’ancien appareil, choisissez",
                    "« Valider un appareil ».");
            middle(state.code, 0);
            middle("Valable trois minutes", 1);
            choice(Action::Refresh, "Actualiser", 3, kColors.green);
            choice(Action::Back, "Retour", 4);
            return;
        case Page::Backup:
            heading("Code de secours", "Notez ce code hors de l’appareil.", "Gardez-le secret.");
            middle(std::string_view(state.code).substr(0, 16), 0);
            middle(std::string_view(state.code).substr(16), 1);
            middle("Les deux lignes forment un seul code.", 2);
            choice(Action::Confirm, "J’ai noté le code", 4, kColors.green);
            return;
        case Page::Create:
            heading("Créer un compte", "Le profil et le score seront partagés",
                    "avec le serveur du jeu.");
            middle("Le pseudo et le meilleur score", 0);
            middle("seront visibles dans le classement.", 1);
            break;
        case Page::Merge:
            heading("Fusionner les profils ?", "Ce profil local a déjà servi",
                    "sur un autre compte.");
            middle(text_line("Nouveau compte · {}", state.name).view(), 0);
            middle("La fusion est définitive.", 1);
            break;
        case Page::ConfirmRecovery:
            heading("Récupération", "Tous les autres appareils", "perdront leur accès.");
            middle("Un nouveau code sera affiché.", 1);
            break;
        case Page::Remove:
            heading("Retirer l’appareil",
                    std::string_view(state.devices.at(state.selected)).substr(0, 12),
                    "Il perdra son accès au compte.");
            break;
        case Page::Renew:
            heading("Nouveau code", "Le code de secours actuel", "ne fonctionnera plus.");
            break;
        case Page::Erase:
            heading("Supprimer le compte", "Le profil en ligne et le classement",
                    "seront effacés définitivement.");
            middle("Le profil local sera conservé.", 0);
            // Keep the destructive confirmation away from the original tap.
            choice(Action::Confirm, "Supprimer définitivement", 2, kColors.violet);
            choice(Action::Back, "Annuler", 4);
            return;
        }
        choice(Action::Confirm, "Confirmer", 3,
               state.page == Page::Create ? kColors.green : kColors.violet);
        choice(Action::Back, "Annuler", 4);
    }

private:
    void middle(std::string_view text, int row) {
        const auto rect = cell(row, 0, 1);
        centred_text(
            batch_, font_, text, rect.center(),
            text_style(fitted_size(font_, text, kMenuStyle.heading.size * scale_, rect.size().x),
                       kMenuStyle.heading.color));
    }

    [[nodiscard]] Rect cell(int row, int column, int columns) const {
        const f32  step   = width_ / static_cast<f32>(columns);
        const Vec2 center = actions_ + Vec2{(static_cast<f32>(column) + 0.5f) * step,
                                            (static_cast<f32>(row) + 0.5f) * row_};
        return inflated(centred(center, {step, row_}), -kUiStyle.gap * scale_ * 0.5f);
    }

    void draw(ui::Buttons& keys, ui::ButtonId id, std::string_view text, Rect rect,
              const MenuStyle::Face& face, bool enabled) {
        if (enabled) {
            keys.add(id, screen_.normalized(rect));
        }
        const bool held  = enabled && keys.held(id);
        const f32  alpha = enabled ? 1.0f : 0.45f;
        rect             = moved(rect, button_sink(held, kMenuStyle.button.held.sink, scale_));
        batch_.box(rect, ui::faded(button(menu_face(face), kMenuStyle.button.radius * rect.size().y,
                                          held, scale_),
                                   alpha));
        const f32 size = fitted_size(font_, text, kMenuStyle.button.label.size * scale_,
                                     rect.size().x - 2 * kUiStyle.gap * scale_);
        centred_text(batch_, font_, text, rect.center(), ui::faded(text_style(size), alpha));
    }

    // Short-lived drawing context, bound only for the duration of build().
    // NOLINTBEGIN(cppcoreguidelines-avoid-const-or-ref-data-members)
    ui::Batch&        batch_;
    const ui::Font&   font_;
    const ui::Screen& screen_;
    ui::Buttons&      buttons_;
    Keypad&           keypad_;
    // NOLINTEND(cppcoreguidelines-avoid-const-or-ref-data-members)
    f32  scale_;
    f32  width_;
    f32  row_;
    Vec2 center_;
    Vec2 actions_;
};
} // namespace

std::optional<AccountInput> AccountScreen::take() noexcept {
    if (input_.empty()) {
        return {};
    }
    const auto item = input_.front();
    input_.pop();
    return item;
}

ScreenInput AccountScreen::feed(const input::Event& event) noexcept {
    const auto button  = buttons_.feed(event);
    bool       claimed = button.claimed;
    for (auto& pad : keypad_) {
        const auto key = pad.feed(event);
        claimed        = claimed || key.claimed;
        if (active_ && key.pressed && *key.pressed < keys_.size()) {
            static_cast<void>(input_.push({Action::Digit, keys_[*key.pressed]}));
        }
    }
    if (!active_) {
        return {};
    }
    if (event.type == input::EventType::Character && editing_) {
        if (event.character >= 32 && event.character < 127) {
            static_cast<void>(input_.push({Action::Digit, static_cast<char>(event.character)}));
        }
        return {.claimed = true, .intent = std::nullopt};
    }
    std::optional<Action> pressed;
    if (button.pressed) {
        pressed = static_cast<Action>(*button.pressed);
    }
    if (event.type == input::EventType::KeyDown) {
        claimed = true;
        if (!event.repeat && event.key == input::Key::Escape) {
            pressed = Action::Back;
        }
        if (editing_ && !event.repeat && event.key == input::Key::Enter) {
            pressed = Action::Confirm;
        }
        if (editing_ && event.key == input::Key::Backspace) {
            pressed = Action::Undo;
        }
    }
    if (pressed == Action::Back && home_) {
        input_.clear();
        return {.claimed = true, .intent = FlowIntent::Back};
    }
    if (pressed) {
        static_cast<void>(input_.push({*pressed}));
    }
    return {.claimed = claimed, .intent = std::nullopt};
}

void AccountScreen::build(ui::Batch& batch, const ui::Screen& screen, const AccountFrame* frame,
                          bool ranking) noexcept {
    buttons_.clear();
    for (auto& pad : keypad_) {
        pad.clear();
    }
    active_ = frame != nullptr;
    if (!active_) {
        input_.clear();
        return;
    }
    home_    = ranking || frame->page == Page::Home || frame->busy;
    editing_ = !home_ && (frame->page == Page::Username || frame->page == Page::Approve ||
                          frame->page == Page::Recover);
    keys_    = frame->page == Page::Username ? letters(*frame) : kKeys;
    Panel panel(batch, font_, screen, buttons_, keypad_);
    if (ranking) {
        panel.ranking(*frame);
    } else {
        panel.show(*frame);
    }
}
} // namespace g2t::view

#include "game_account.hpp"

#include <g2t/platform/storage.hpp>

#include <yyjson.h>

#include <algorithm>
#include <format>
#include <span>

namespace g2t::app {
namespace {
using Page                          = view::AccountPage;
constexpr std::string_view kHex     = "0123456789abcdef";
constexpr std::string_view kDigits  = "0123456789";
constexpr std::string_view kOwner   = "profile_owner";
constexpr std::string_view kInvalid = "Réponse invalide. Actualisez le compte.";

[[nodiscard]] bool valid(std::string_view text, usize length, std::string_view alphabet = kHex) {
    return text.size() == length && text.find_first_not_of(alphabet) == std::string_view::npos;
}

[[nodiscard]] std::string_view word(const yyjson_val* value) {
    return yyjson_is_str(value) ? std::string_view(yyjson_get_str(value), yyjson_get_len(value))
                                : std::string_view{};
}

[[nodiscard]] std::vector<std::string> devices(const yyjson_val* array, std::string_view self) {
    const usize count = yyjson_arr_size(array);
    if (count > 16) {
        return {};
    }
    std::vector<std::string> keys;
    for (usize i = 0; i < count; ++i) {
        const auto key = word(yyjson_arr_get(array, i));
        if (!valid(key, 64) || std::ranges::contains(keys, key)) {
            return {};
        }
        keys.emplace_back(key);
    }
    if (!std::ranges::contains(keys, self)) {
        return {};
    }
    return keys;
}
[[nodiscard]] std::string_view failure(int status, std::string_view path) noexcept {
    switch (status) {
    case 403: return "Code de secours refusé.";
    case 404: return path == "/v1/approve" ? "Code invalide ou expiré." : "Appareil introuvable.";
    case 409: return "Vérifiez les appareils liés.";
    case 429: return "Trop de demandes. Patientez une minute.";
    default: return "Service indisponible. Actualisez le compte.";
    }
}

void show_failure(view::AccountFrame& frame, int status, std::string_view path,
                  const yyjson_val* root) {
    const auto error = word(yyjson_obj_get(root, "error"));
    if ((frame.page == Page::Create || frame.page == Page::Username) &&
        (error == "username_taken" || error == "invalid_username")) {
        frame.page    = Page::Username;
        frame.message = error == "username_taken" ? "Ce pseudo est déjà pris." : "Pseudo invalide.";
    } else if (path == "/v1/recover" && error == "recovery_limited") {
        frame.message = "Trop d’essais. Attendez 30 min.";
    } else if (path == "/v1/recover" && status == 403) {
        frame.page = frame.recovery_name.empty() ? Page::LegacyRecover : Page::Recover;
        frame.code.clear();
        frame.message =
            frame.recovery_name.empty() ? "Code de secours refusé." : "Pseudo ou code incorrect.";
    } else {
        frame.message = failure(status, path);
    }
}
} // namespace

GameAccount::GameAccount(platform::Storage& storage) : storage_(storage), client_(storage) {
    frame_.can_manage = client_.available();
    if (!frame_.can_manage) {
        return;
    }
    if (const auto bytes = storage_.read(platform::SignedClient::account_slot());
        bytes && bytes->size() == 8) {
        std::string name(8, ' ');
        std::ranges::copy(*bytes, std::as_writable_bytes(std::span(name)).begin());
        if (valid(name, 8)) {
            frame_.name = std::move(name);
        }
    }
    scores_.identify(storage_, frame_.name);
}

void GameAccount::page(Page next) {
    frame_.message = {};
    frame_.page    = next;
    if (next == Page::Home) {
        frame_.recovery_name.clear();
    }
    if (next != Page::ConfirmRecovery && next != Page::Create) {
        frame_.code.clear();
    }
}

void GameAccount::identify(std::string name) {
    if (frame_.name != name) {
        frame_.username.clear();
        scores_.identify(storage_, name);
        frame_.ranking.reset();
        frame_.ranking_status = {};
        frame_.score_status   = {};
        reload_ranking_       = viewing_ranking_;
    }
    sync_       = {};
    frame_.sync = {};
    binding_    = Binding::Check;
    verify_at_  = 0;
    frame_.name = std::move(name);
    if (frame_.name.empty()) {
        frame_.devices.clear();
        frame_.self.clear();
        if (!storage_.remove(platform::SignedClient::account_slot())) {
            frame_.message = "Accès retiré. Stockage local indisponible.";
        }
    } else if (!storage_.write(platform::SignedClient::account_slot(),
                               std::as_bytes(std::span(frame_.name)))) {
        frame_.message = "Compte lié. Stockage local indisponible.";
    }
}

void GameAccount::request(const char* method, const char* path, std::string body) {
    if (!client_.start(method, path, std::move(body))) {
        frame_.message = "Service occupé. Réessayez.";
        return;
    }
    frame_.message = {};
    frame_.busy    = true;
    pending_       = path;
}

void GameAccount::confirm() {
    switch (frame_.page) {
    case Page::Merge:
        binding_ = Binding::Allowed;
        page(Page::Home);
        break;
    case Page::RecoveryName:
    case Page::Username:
    case Page::Create:
        if (!view::valid_username(frame_.code)) {
            frame_.message = "3 à 16 caractères requis.";
        } else if (frame_.page == Page::RecoveryName) {
            frame_.recovery_name = frame_.code;
            page(Page::Recover);
        } else if (frame_.page == Page::Username && frame_.name.empty()) {
            page(Page::Create);
        } else {
            const bool create = frame_.page == Page::Create;
            request(create ? "POST" : "PUT", create ? "/v1/account" : "/v1/username",
                    std::format(R"({{"username":"{}"}})", frame_.code));
        }
        break;
    case Page::Approve:
        if (valid(frame_.code, view::kLinkCodeDigits, kDigits)) {
            request("POST", "/v1/approve", std::format(R"({{"code":"{}"}})", frame_.code));
        }
        break;
    case Page::LegacyRecover:
    case Page::Recover:
        if (frame_.page == Page::LegacyRecover
                ? valid(frame_.code, view::kLegacyRecoveryLength)
                : valid(frame_.code, view::kRecoveryDigits, kDigits)) {
            page(Page::ConfirmRecovery);
        }
        break;
    case Page::ConfirmRecovery:
        if (frame_.recovery_name.empty()) {
            request("POST", "/v1/recover", std::format(R"({{"recovery":"{}"}})", frame_.code));
        } else {
            request("POST", "/v1/recover",
                    std::format(R"({{"username":"{}","recovery":"{}"}})", frame_.recovery_name,
                                frame_.code));
        }
        break;
    case Page::Backup:
        page(Page::Home);
        request("GET", "/v1/devices");
        break;
    case Page::Remove:
        request("POST", "/v1/revoke",
                std::format(R"({{"key":"{}"}})", frame_.devices.at(frame_.selected)));
        break;
    case Page::Renew: request("POST", "/v1/recovery"); break;
    case Page::Erase: request("DELETE", "/v1/account"); break;
    default: break;
    }
}

void GameAccount::act(view::AccountInput input) {
    using enum view::AccountAction;
    frame_.message = {};
    switch (input.action) {
    case Back:
        if (frame_.page == Page::Merge) {
            binding_    = Binding::Declined;
            frame_.sync = "Profil local. Actualisez pour fusionner.";
            page(Page::Home);
        } else if (frame_.page == Page::Create) {
            frame_.page = Page::Username;
        } else if (frame_.page == Page::ConfirmRecovery) {
            frame_.page = frame_.recovery_name.empty() ? Page::LegacyRecover : Page::Recover;
        } else if (frame_.page == Page::Recover) {
            page(Page::RecoveryName);
            frame_.code = frame_.recovery_name;
        } else if (frame_.page != Page::Backup) {
            page(frame_.page == Page::Remove ? Page::Devices : Page::Home);
        }
        break;
    case Ranking:
        reload_ranking_       = true;
        frame_.ranking_status = "Actualisation…";
        break;
    case Recover:
    case Create:
    case Username:
        page(input.action == Recover ? Page::RecoveryName : Page::Username);
        frame_.code      = frame_.username;
        frame_.numbers   = false;
        frame_.uppercase = false;
        break;
    case Shift: frame_.uppercase = !frame_.uppercase; break;
    case Numbers: frame_.numbers = !frame_.numbers; break;
    case Security: page(Page::Security); break;
    case Refresh: request("GET", "/v1/devices"); break;
    case Link: request("POST", "/v1/link"); break;
    case Approve: page(Page::Approve); break;
    case LegacyRecover: page(Page::LegacyRecover); break;
    case Devices:
        page(Page::Devices);
        request("GET", "/v1/devices");
        break;
    case Previous:
        if (frame_.selected > 0) {
            --frame_.selected;
        }
        break;
    case Next:
        if (frame_.selected + 1 < frame_.devices.size()) {
            ++frame_.selected;
        }
        break;
    case Remove:
        if (frame_.selected < frame_.devices.size() &&
            frame_.devices.at(frame_.selected) != frame_.self) {
            page(Page::Remove);
        }
        break;
    case Renew: page(Page::Renew); break;
    case Erase: page(Page::Erase); break;
    case Digit: type(input.digit); break;
    case Undo:
        if (!frame_.code.empty()) {
            frame_.code.pop_back();
        }
        break;
    case Confirm: confirm(); break;
    }
}

AccountChange GameAccount::read_devices(const yyjson_val* root, const std::string& key) {
    const auto  name     = word(yyjson_obj_get(root, "name"));
    auto        keys     = devices(yyjson_obj_get(root, "devices"), key);
    const auto* nick     = yyjson_obj_get(root, "username");
    const auto  username = word(nick);
    if (!valid(name, 8) || keys.empty() || (nick != nullptr && !view::valid_username(username))) {
        frame_.message = kInvalid;
        return AccountChange::None;
    }
    page(frame_.page == Page::Devices ? Page::Devices : Page::Home);
    frame_.devices     = std::move(keys);
    frame_.selected    = 0;
    frame_.self        = key;
    frame_.message     = frame_.name.empty() ? "Appareil lié." : "Compte vérifié.";
    const bool changed = frame_.name != name;
    identify(std::string(name));
    frame_.username = username;
    reload_ranking_ = viewing_ranking_;
    return changed ? AccountChange::Linked : AccountChange::Refreshed;
}

void GameAccount::type(char key) {
    if (frame_.page == Page::Username || frame_.page == Page::RecoveryName) {
        if (frame_.code.size() < view::kUsernameMax && view::kUsernameChars.contains(key)) {
            frame_.code.push_back(key);
        }
        return;
    }
    if (key >= 'A' && key <= 'F') {
        key = static_cast<char>(key - 'A' + 'a');
    }
    if ((frame_.page == Page::Approve && frame_.code.size() < view::kLinkCodeDigits &&
         kDigits.contains(key)) ||
        (frame_.page == Page::Recover && frame_.code.size() < view::kRecoveryDigits &&
         kDigits.contains(key)) ||
        (frame_.page == Page::LegacyRecover && frame_.code.size() < view::kLegacyRecoveryLength &&
         kHex.contains(key))) {
        frame_.code.push_back(key);
    }
}

AccountChange GameAccount::receive(const platform::SignedReply& reply) {
    const auto path = std::exchange(pending_, {});
    frame_.busy     = false;
    if (reply.status == 401) {
        if (frame_.page == Page::Link) {
            frame_.message = "En attente de validation.";
        } else {
            unlink();
            return AccountChange::Unlinked;
        }
        return AccountChange::None;
    }
    const std::unique_ptr<yyjson_doc, decltype(&yyjson_doc_free)> doc(
        yyjson_read(reply.body.data(), reply.body.size(), 0), yyjson_doc_free);
    const auto* root = yyjson_doc_get_root(doc.get());
    if (reply.status != 200) {
        show_failure(frame_, reply.status, path, root);
        return AccountChange::None;
    }
    if (!yyjson_is_obj(root)) {
        frame_.message = kInvalid;
        return AccountChange::None;
    }

    if (path == "/v1/devices") {
        return read_devices(root, reply.public_key);
    }
    if (path == "/v1/username") {
        const auto username = word(yyjson_obj_get(root, "username"));
        if (!view::valid_username(username) || username != frame_.code) {
            frame_.message = kInvalid;
            return AccountChange::None;
        }
        frame_.username = username;
        frame_.ranking.reset();
        page(Page::Home);
        frame_.message = "Pseudo enregistré.";
        return AccountChange::None;
    }
    if (path == "/v1/link") {
        const auto code = word(yyjson_obj_get(root, "code"));
        if (!valid(code, view::kLinkCodeDigits, kDigits)) {
            frame_.message = kInvalid;
            return AccountChange::None;
        }
        page(Page::Link);
        frame_.code = code;
        return AccountChange::None;
    }
    if (frame_.page == Page::Erase) {
        page(Page::Home);
        frame_.message = "Compte supprimé. Partie locale conservée.";
        identify({});
        return AccountChange::Unlinked;
    }
    if (path == "/v1/approve" || path == "/v1/revoke") {
        page(Page::Devices);
        frame_.devices.clear();
        request("GET", "/v1/devices");
    } else {
        const auto backup   = word(yyjson_obj_get(root, "recovery"));
        const auto username = word(yyjson_obj_get(root, "username"));
        if (!valid(backup, view::kRecoveryDigits, kDigits) || !view::valid_username(username)) {
            page(Page::Home);
            frame_.message = kInvalid;
            return AccountChange::None;
        }
        page(Page::Backup);
        frame_.code          = backup;
        frame_.recovery_name = username;
    }
    return AccountChange::None;
}

AccountChange GameAccount::update(std::optional<view::AccountInput> input) {
    if (!pending_.empty()) {
        if (auto reply = client_.poll()) {
            return receive(*reply);
        }
    } else if (input && frame() != nullptr &&
               (frame_.can_manage || input->action == view::AccountAction::Ranking)) {
        act(*input);
    }
    return AccountChange::None;
}

void GameAccount::unlink() {
    page(Page::Home);
    frame_.message = "Cet appareil n’est pas lié.";
    identify({});
}

// The owner is local metadata, never embedded in the shared profile. A
// revoked device keeps its progress but cannot pass it silently to a new account.
bool GameAccount::bind(save::Saves& saves) {
    if (binding_ == Binding::Declined || frame_.page == Page::Merge) {
        return false;
    }
    if (saves.settings_read_only() || saves.profile_read_only() || !saves.profile_checked()) {
        frame_.sync = "Profil local protégé.";
        return false;
    }
    const auto previous = saves.settings().word(kOwner);
    const auto owner    = std::format("{}:{}", platform::SignedClient::account_slot(), frame_.name);
    if (previous != owner) {
        if (!previous.empty() && binding_ != Binding::Allowed) {
            page(Page::Merge);
            return false;
        }
        saves.change_settings().set(kOwner, owner);
    }
    saves.use_device(std::string_view(frame_.self).substr(0, 16));
    saves.flush();
    if (saves.pending()) {
        frame_.sync = "Stockage local indisponible.";
        return false;
    }
    binding_ = Binding::Bound;
    return true;
}

bool GameAccount::exchange_profile(save::Saves& saves, Seconds now) {
    bool changed = false;
    if (sync_.pending()) {
        if (const auto reply = client_.poll()) {
            if (reply->status == 401) {
                unlink();
                return false;
            }
            changed = sync_.receive(saves, reply->status, reply->body, now);
        }
    }
    if (!client_.busy()) {
        if (auto request = sync_.next(saves, now)) {
            if (!client_.start(std::move(request->method), "/v1/profile",
                               std::move(request->body))) {
                static_cast<void>(sync_.receive(saves, 0, {}, now));
            }
        }
    }
    frame_.sync = sync_.message();
    return changed;
}

bool GameAccount::synchronize(save::Saves& saves, Seconds now) {
    if (!frame_.can_manage || frame_.name.empty() || !pending_.empty()) {
        return false;
    }
    if (frame_.self.empty()) {
        // A stored account name alone cannot authorize an upload.
        if (frame_.page == Page::Home && !client_.busy() && now >= verify_at_) {
            verify_at_ = now + 30;
            request("GET", "/v1/devices");
        }
        return false;
    }
    if (!confirmed() && (now < verify_at_ || !bind(saves))) {
        if (saves.pending() && now >= verify_at_) {
            verify_at_ = now + 5;
        }
        return false;
    }
    return exchange_profile(saves, now);
}

void GameAccount::record_score(const save::Saves& saves, const progress::FinishedGame& flight,
                               Seconds play_time, f32 base) {
    if (!frame_.can_manage || saves.profile_read_only() || !saves.profile_checked() ||
        saves.profile().best_of(kTrialProfile) != 0) {
        return;
    }
    if (frame_.name.empty()) {
        // Revocation keeps the former owner's profile on this device.
        if (saves.settings_read_only() || saves.settings().has(kOwner)) {
            return;
        }
    } else if (saves.settings().word(kOwner) !=
               std::format("{}:{}", platform::SignedClient::account_slot(), frame_.name)) {
        // Offline play counts only for a previously bound account.
        return;
    }
    scores_.record(storage_, flight, play_time, base);
}

void GameAccount::read_board(const platform::SignedReply& reply) {
    frame_.ranking_status = "Classement indisponible.";
    if (reply.status == 200) {
        const auto name =
            reply.public_key.empty() ? std::string_view{} : std::string_view(frame_.name);
        if (auto board = read_ranking(reply.body, name)) {
            if (!name.empty()) {
                frame_.username = board->me.username;
            }
            frame_.ranking        = std::move(board);
            frame_.ranking_status = {};
        }
    }
}

void GameAccount::start_board() {
    reload_ranking_       = false;
    reading_ranking_      = frame_.can_manage && !frame_.self.empty()
                                ? client_.start("GET", "/v1/leaderboard")
                                : client_.get_public("/v1/leaderboard");
    frame_.ranking_status = reading_ranking_ ? "Actualisation…" : "Classement indisponible.";
}

void GameAccount::update_leaderboard(Seconds now, bool visible) {
    if (visible && !viewing_ranking_) {
        reload_ranking_       = true;
        frame_.ranking_status = "Actualisation…";
    }
    viewing_ranking_ = visible;
    if (reading_ranking_ || scores_.pending()) {
        const auto reply = client_.poll();
        if (!reply) {
            return;
        }
        const bool reading = std::exchange(reading_ranking_, false);
        if (reply->status == 401 && !reply->public_key.empty()) {
            unlink();
            return;
        }
        if (reading) {
            read_board(*reply);
        } else {
            scores_.receive(storage_, reply->status, now);
        }
    }
    if (client_.busy()) {
        return;
    }
    if (confirmed()) {
        if (auto body = scores_.next(now)) {
            if (!client_.start("POST", "/v1/score", std::move(*body))) {
                scores_.receive(storage_, 0, now);
            }
        }
        frame_.score_status = scores_.message();
    }
    if (visible && reload_ranking_ && !client_.busy()) {
        start_board();
    }
}
} // namespace g2t::app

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
} // namespace

GameAccount::GameAccount(platform::Storage& storage) : storage_(storage), client_(storage) {
    if (!client_.available()) {
        return;
    }
    if (const auto bytes = storage_.read(platform::SignedClient::account_slot());
        bytes && bytes->size() == 8) {
        std::string name(8, ' ');
        std::ranges::copy(*bytes, std::as_writable_bytes(std::span(name)).begin());
        if (valid(name, 8)) {
            frame_.name = std::move(name);
            scores_.identify(storage_, frame_.name);
        }
    }
}

void GameAccount::page(Page next) {
    frame_.message = {};
    frame_.page    = next;
    if (next != Page::ConfirmRecovery) {
        frame_.code.clear();
    }
}

void GameAccount::identify(std::string name) {
    if (frame_.name != name) {
        scores_.identify(storage_, name);
        frame_.ranking.reset();
        frame_.ranking_status = {};
        frame_.score_status   = {};
        reload_ranking_       = false;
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
    case Page::Create: request("POST", "/v1/account"); break;
    case Page::Approve:
        if (valid(frame_.code, 8, kDigits)) {
            request("POST", "/v1/approve", std::format(R"({{"code":"{}"}})", frame_.code));
        }
        break;
    case Page::Recover:
        if (valid(frame_.code, 32)) {
            page(Page::ConfirmRecovery);
        }
        break;
    case Page::ConfirmRecovery:
        request("POST", "/v1/recover", std::format(R"({{"recovery":"{}"}})", frame_.code));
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
        } else if (frame_.page == Page::ConfirmRecovery) {
            frame_.page = Page::Recover; // edit the entered code before trying again
        } else if (frame_.page != Page::Backup) {
            page(frame_.page == Page::Remove ? Page::Devices : Page::Home);
        }
        break;
    case Ranking:
        if (!confirmed()) {
            frame_.message = "Actualisez le compte avant de continuer.";
            break;
        }
        page(Page::Ranking);
        reload_ranking_       = true;
        frame_.ranking_status = "Actualisation…";
        break;
    case Security: page(Page::Security); break;
    case Refresh: request("GET", "/v1/devices"); break;
    case Create: page(Page::Create); break;
    case Link: request("POST", "/v1/link"); break;
    case Approve: page(Page::Approve); break;
    case Recover: page(Page::Recover); break;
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
    case Digit:
        if ((frame_.page == Page::Approve && frame_.code.size() < 8 &&
             kDigits.contains(input.digit)) ||
            (frame_.page == Page::Recover && frame_.code.size() < 32 &&
             kHex.contains(input.digit))) {
            frame_.code.push_back(input.digit);
        }
        break;
    case Undo:
        if (!frame_.code.empty()) {
            frame_.code.pop_back();
        }
        break;
    case Confirm: confirm(); break;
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
    if (reply.status != 200) {
        frame_.message = failure(reply.status, path);
        return AccountChange::None;
    }
    const std::unique_ptr<yyjson_doc, decltype(&yyjson_doc_free)> doc(
        yyjson_read(reply.body.data(), reply.body.size(), 0), yyjson_doc_free);
    const auto* root = yyjson_doc_get_root(doc.get());
    if (!yyjson_is_obj(root)) {
        frame_.message = kInvalid;
        return AccountChange::None;
    }

    if (path == "/v1/devices") {
        const auto name = word(yyjson_obj_get(root, "name"));
        auto       keys = devices(yyjson_obj_get(root, "devices"), reply.public_key);
        if (!valid(name, 8) || keys.empty()) {
            frame_.message = kInvalid;
            return AccountChange::None;
        }
        page(frame_.page == Page::Devices ? Page::Devices : Page::Home);
        frame_.devices     = std::move(keys);
        frame_.selected    = 0;
        frame_.self        = reply.public_key;
        frame_.message     = frame_.name.empty() ? "Appareil lié." : "Compte vérifié.";
        const bool changed = frame_.name != name;
        identify(std::string(name));
        return changed ? AccountChange::Linked : AccountChange::Refreshed;
    }
    if (path == "/v1/link") {
        const auto code = word(yyjson_obj_get(root, "code"));
        if (!valid(code, 8, kDigits)) {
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
        const auto backup = word(yyjson_obj_get(root, "recovery"));
        if (!valid(backup, 32)) {
            page(Page::Home);
            frame_.message = kInvalid;
            return AccountChange::None;
        }
        page(Page::Backup);
        frame_.code = backup;
    }
    return AccountChange::None;
}

AccountChange GameAccount::update(std::optional<view::AccountInput> input) {
    if (!pending_.empty()) {
        if (auto reply = client_.poll()) {
            return receive(*reply);
        }
    } else if (input && frame() != nullptr) {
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
    if (frame() == nullptr || frame_.name.empty() || !pending_.empty()) {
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
    if (frame() == nullptr || frame_.name.empty() || saves.profile_read_only() ||
        !saves.profile_checked() || saves.profile().best_of(kTrialProfile) != 0) {
        return;
    }
    // A previous binding allows offline play, but never sending to an
    // unverified account, or silently transferring scores between accounts.
    if (saves.settings().word(kOwner) ==
        std::format("{}:{}", platform::SignedClient::account_slot(), frame_.name)) {
        scores_.record(storage_, flight, play_time, base);
    }
}

void GameAccount::read_board(const platform::SignedReply& reply) {
    frame_.ranking_status = "Classement indisponible.";
    if (reply.status == 200) {
        if (auto board = read_ranking(reply.body, frame_.name)) {
            frame_.ranking        = std::move(board);
            frame_.ranking_status = {};
        }
    }
}

void GameAccount::update_leaderboard(Seconds now) {
    if (!confirmed()) {
        return;
    }
    if (reading_ranking_ || scores_.pending()) {
        const auto reply = client_.poll();
        if (!reply) {
            return;
        }
        const bool reading = std::exchange(reading_ranking_, false);
        if (reply->status == 401) {
            unlink();
            return;
        }
        if (reading) {
            read_board(*reply);
        } else {
            scores_.receive(storage_, reply->status, now);
        }
    }
    if (!client_.busy()) {
        if (auto body = scores_.next(now)) {
            if (!client_.start("POST", "/v1/score", std::move(*body))) {
                scores_.receive(storage_, 0, now);
            }
        } else if (std::exchange(reload_ranking_, false) && frame_.page == Page::Ranking) {
            reading_ranking_ = client_.start("GET", "/v1/leaderboard");
            if (!reading_ranking_) {
                frame_.ranking_status = "Classement indisponible.";
            }
        }
    }
    frame_.score_status = scores_.message();
}
} // namespace g2t::app

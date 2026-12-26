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
        if (frame_.page == Page::ConfirmRecovery) {
            frame_.page = Page::Recover; // edit the entered code before trying again
        } else if (frame_.page != Page::Backup) {
            page(frame_.page == Page::Remove ? Page::Devices : Page::Home);
        }
        break;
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
            page(Page::Home);
            frame_.message = "Cet appareil n’est pas lié.";
            identify({});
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
        frame_.message     = frame_.name.empty() ? "Appareil lié." : "Compte à jour.";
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
    } else if (input && client_.available()) {
        act(*input);
    }
    return AccountChange::None;
}

} // namespace g2t::app

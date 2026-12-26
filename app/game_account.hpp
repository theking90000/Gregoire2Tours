#pragma once

#include <g2t/platform/signed_client.hpp>
#include <g2t/view/account_screen.hpp>

namespace g2t::app {

enum class AccountChange : u8 { None, Linked, Refreshed, Unlinked };

// The name is a local hint until GET /devices confirms the association.
// An account exchange only consumes its own reply; the signed client can
// also serve the profile and leaderboard between exchanges.
class GameAccount {
public:
    explicit GameAccount(platform::Storage& storage);
    AccountChange                           update(std::optional<view::AccountInput> input);
    [[nodiscard]] const view::AccountFrame* frame() const noexcept {
        return client_.available() ? &frame_ : nullptr;
    }
    [[nodiscard]] platform::SignedClient& client() noexcept { return client_; }

private:
    void          act(view::AccountInput input);
    void          confirm();
    void          request(const char* method, const char* path, std::string body = {});
    AccountChange receive(const platform::SignedReply& reply);
    void          identify(std::string name);
    void          page(view::AccountPage next);

    platform::Storage&     storage_;
    platform::SignedClient client_;
    view::AccountFrame     frame_;
    std::string_view       pending_;
};

} // namespace g2t::app

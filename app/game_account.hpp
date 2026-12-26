#pragma once

#include <g2t/platform/signed_client.hpp>
#include <g2t/save/saves.hpp>
#include <g2t/view/account_screen.hpp>

#include "profile_sync.hpp"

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
        return !disabled_ && client_.available() ? &frame_ : nullptr;
    }
    [[nodiscard]] platform::SignedClient& client() noexcept { return client_; }

    // Call only between flights. True when the local profile changed.
    [[nodiscard]] bool synchronize(save::Saves& saves, Seconds now);
    [[nodiscard]] bool confirmed() const noexcept {
        return !disabled_ && binding_ == Binding::Bound;
    }
    void disable() noexcept { disabled_ = true; }
    void unlink();

private:
    enum class Binding : u8 { Check, Allowed, Declined, Bound };
    bool          bind(save::Saves& saves);
    bool          exchange_profile(save::Saves& saves, Seconds now);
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
    ProfileSync            sync_;
    Seconds                verify_at_ = 0;
    bool                   disabled_  = false;
    Binding                binding_   = Binding::Check;
};

} // namespace g2t::app

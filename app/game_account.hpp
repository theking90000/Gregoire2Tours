#pragma once

#include <g2t/platform/signed_client.hpp>
#include <g2t/save/saves.hpp>
#include <g2t/view/account_screen.hpp>

#include "leaderboard.hpp"
#include "profile_sync.hpp"

struct yyjson_val; // NOLINT(readability-identifier-naming): yyjson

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
        return client_.configured() ? &frame_ : nullptr;
    }
    [[nodiscard]] platform::SignedClient& client() noexcept { return client_; }

    // Call only between flights. True when the local profile changed.
    [[nodiscard]] bool synchronize(save::Saves& saves, Seconds now);
    [[nodiscard]] bool confirmed() const noexcept {
        return frame_.can_manage && binding_ == Binding::Bound;
    }
    // Queue a completed flight locally. Exchange results only between flights,
    // after synchronize() has had its turn with the signed client.
    void record_score(const save::Saves& saves, const progress::FinishedGame& flight,
                      Seconds play_time, f32 base);
    void update_leaderboard(Seconds now, bool visible);

    void disable() noexcept { frame_.can_manage = false; }
    void unlink();

private:
    enum class Binding : u8 { Check, Allowed, Declined, Bound };
    [[nodiscard]] bool can_record(const save::Saves& saves) const;
    bool               bind(save::Saves& saves);
    bool               exchange_profile(save::Saves& saves, Seconds now);
    void               start_board();
    AccountChange      read_devices(const yyjson_val* root, const std::string& key);
    void               read_backup(const yyjson_val* root, const std::string& key, bool created);
    void               read_board(const platform::SignedReply& reply);
    void               act(view::AccountInput input);
    void               type(char key);
    void               confirm();
    void               request(const char* method, const char* path, std::string body = {});
    AccountChange      receive(const platform::SignedReply& reply);
    void               identify(std::string name);
    void               clear_creation();
    void               page(view::AccountPage next);

    platform::Storage&     storage_;
    platform::SignedClient client_;
    view::AccountFrame     frame_;
    std::string_view       pending_;
    std::string            creation_; // public key and username from a successful signup
    ProfileSync            sync_;
    ScoreQueue             scores_;
    bool                   reload_ranking_  = false;
    bool                   reading_ranking_ = false;
    Seconds                verify_at_       = 0;
    bool                   viewing_ranking_ = false;
    Binding                binding_         = Binding::Check;
};

} // namespace g2t::app

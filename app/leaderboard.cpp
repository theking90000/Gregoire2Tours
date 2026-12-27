#include "leaderboard.hpp"

#include <g2t/core/log.hpp>
#include <g2t/platform/signed_client.hpp>
#include <g2t/platform/storage.hpp>
#include <g2t/progress/progress.hpp>

#include <yyjson.h>

#include <algorithm>
#include <cmath>
#include <format>
#include <memory>
#include <span>
#include <utility>

namespace g2t::app {
namespace {
using Document = std::unique_ptr<yyjson_doc, decltype(&yyjson_doc_free)>;

[[nodiscard]] std::string score_slot(std::string_view name) {
    return std::format("score-{}-{}", platform::SignedClient::account_slot(),
                       name.empty() ? "guest" : name);
}

void forget(platform::Storage& storage, std::string_view slot) {
    if (!storage.remove(slot)) {
        // Repeating a score on the same account cannot raise its maximum.
        log::warning("ranking: could not clear the pending score");
    }
}

[[nodiscard]] bool before(const view::RankedScore& a, const view::RankedScore& b) {
    return a.score > b.score || (a.score == b.score && a.name < b.name);
}

[[nodiscard]] u64 number(const yyjson_val* row, const char* field) {
    return yyjson_get_uint(yyjson_obj_get(row, field));
}

[[nodiscard]] std::optional<view::RankedScore> entry(const yyjson_val* row) {
    const auto* id = yyjson_obj_get(row, "name");
    if (!yyjson_is_str(id) || yyjson_get_len(id) != 8 ||
        !yyjson_is_uint(yyjson_obj_get(row, "rank")) ||
        !yyjson_is_uint(yyjson_obj_get(row, "score"))) {
        return {};
    }
    const std::string_view name(yyjson_get_str(id), 8);
    const auto             rank  = number(row, "rank");
    const auto             score = number(row, "score");
    if (name.find_first_not_of("0123456789abcdef") != std::string_view::npos ||
        (rank == 0) != (score == 0)) {
        return {};
    }
    view::RankedScore entry{rank, std::string(name), score, {}};
    if (const auto* username = yyjson_obj_get(row, "username")) {
        if (!yyjson_is_str(username)) {
            return {};
        }
        const std::string_view text(yyjson_get_str(username), yyjson_get_len(username));
        if (!view::valid_username(text)) {
            return {};
        }
        entry.username = text;
    }
    return entry;
}

[[nodiscard]] std::string encode(u64 score, u64 distance, u64 duration, u64 base) {
    return std::format(R"({{"score":{},"distance":{},"duration_ms":{},"multiplier":{}}})", score,
                       distance, duration, base);
}
} // namespace

std::optional<view::Ranking> read_ranking(std::string_view body, std::string_view name) {
    const Document doc(yyjson_read(body.data(), body.size(), 0), yyjson_doc_free);
    const auto*    root = yyjson_doc_get_root(doc.get());
    const auto*    top  = yyjson_obj_get(root, "top");
    const usize    size = yyjson_arr_size(top);
    if (!yyjson_is_arr(top) || size > 10) {
        return {};
    }
    view::Ranking board;
    const auto*   mine = yyjson_obj_get(root, "me");
    if (name.empty()) {
        if (mine != nullptr) {
            return {};
        }
    } else {
        const auto me = entry(mine);
        if (!me || me->name != name || (size < 10 && me->rank > size)) {
            return {};
        }
        board.me = *me;
    }
    for (usize i = 0; i < size; ++i) {
        auto row = entry(yyjson_arr_get(top, i));
        if (!row || row->rank != i + 1 ||
            std::ranges::contains(board.top, row->name, &view::RankedScore::name)) {
            return {};
        }
        if (i != 0 && !before(board.top.back(), *row)) {
            return {};
        }
        if ((row->name == name || row->rank == board.me.rank) && *row != board.me) {
            return {};
        }
        board.top.push_back(std::move(*row));
    }
    if (board.me.rank > size && !before(board.top.back(), board.me)) {
        return {};
    }
    return board;
}

void ScoreQueue::identify(platform::Storage& storage, std::string_view name) {
    auto slot = score_slot(name);
    if (slot_ == slot) {
        return;
    }
    // Discovering an account does not yet bind the guest profile to it.
    if (!guest_ && !slot_.empty()) {
        forget(storage, slot_);
    }
    *this            = {};
    slot_            = std::move(slot);
    guest_           = name.empty();
    const auto bytes = storage.read(slot_);
    if (!bytes) {
        if (bytes.error().kind != platform::StorageErrorKind::NotFound) {
            slot_.clear(); // Never overwrite a potentially better unreadable record.
        }
        return;
    }
    if (bytes->empty() || bytes->size() > 256) {
        return;
    }
    std::string text(bytes->size(), ' ');
    std::ranges::copy(*bytes, std::as_writable_bytes(std::span(text)).begin());
    const Document doc(yyjson_read(text.data(), text.size(), 0), yyjson_doc_free);
    const auto*    root     = yyjson_doc_get_root(doc.get());
    const auto     score    = number(root, "score");
    const auto     distance = number(root, "distance");
    const auto     duration = number(root, "duration_ms");
    const auto     base     = number(root, "multiplier");
    // Never pass arbitrary storage contents through the signed client.
    if (score > 0 && distance > 0 && duration > 0 && duration <= 86'400'000 && base > 0 &&
        base <= 30 && text == encode(score, distance, duration, base)) {
        best_    = score;
        body_    = std::move(text);
        message_ = "Score en attente.";
    }
}

bool ScoreQueue::flush(platform::Storage& storage) {
    if (dirty_) {
        dirty_   = !storage.write(slot_, std::as_bytes(std::span(body_)));
        message_ = dirty_ ? "Score en mémoire seulement." : "Score en attente.";
    }
    return !dirty_;
}

bool ScoreQueue::take_guest(platform::Storage& storage) {
    if (guest_ || slot_.empty()) {
        return false;
    }
    ScoreQueue guest;
    guest.identify(storage, {});
    if (guest.slot_.empty()) {
        return false;
    }
    // A restart between the write and the removal may find both records.
    // The account may also hold a newer flight kept only in memory.
    if (guest.best_ > best_) {
        best_  = guest.best_;
        body_  = std::move(guest.body_);
        dirty_ = true;
    }
    return flush(storage) && storage.remove(guest.slot_).has_value();
}

void ScoreQueue::discard_guest(platform::Storage& storage) {
    forget(storage, score_slot({}));
    if (guest_) {
        best_  = 0;
        dirty_ = false;
        body_.clear();
        message_ = {};
    }
}

void ScoreQueue::record(platform::Storage& storage, const progress::FinishedGame& flight,
                        Seconds play_time, f32 base) {
    const bool valid_duration = play_time >= 0.001 && play_time <= 86400;
    const bool valid_base     = base >= 1 && base <= 30 && std::trunc(base) == base;
    if (slot_.empty() || flight.abandoned || flight.score <= best_ || flight.distance == 0 ||
        !valid_duration || !valid_base) {
        return;
    }
    best_  = flight.score;
    body_  = encode(best_, flight.distance, static_cast<u64>(std::round(play_time * 1000)),
                    static_cast<u64>(base));
    dirty_ = true;
    static_cast<void>(flush(storage));
}

std::optional<std::string> ScoreQueue::next(Seconds now) {
    if (guest_ || pending() || body_.empty() || now < retry_at_) {
        return {};
    }
    sent_    = best_;
    message_ = "Envoi du score…";
    return body_;
}

void ScoreQueue::receive(platform::Storage& storage, int status, Seconds now) {
    if (!pending()) {
        return;
    }
    const auto sent = std::exchange(sent_, 0);
    if (status == 0 || status == 408 || status == 429 || status >= 500) {
        retry_at_ = now + (status == 429 ? 60 : 20);
        message_  = "Hors ligne. Score en attente.";
    } else if (sent == best_) {
        // A 422 must not prevent a later, lower score from going through.
        if (status != 200) {
            best_ = 0;
        }
        dirty_ = false;
        body_.clear();
        forget(storage, slot_);
        message_ = status == 200 ? "" : "Score refusé par le serveur.";
    }
}
} // namespace g2t::app

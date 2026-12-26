#include "profile_sync.hpp"

#include <g2t/save/saves.hpp>

#include <yyjson.h>

#include <cstdlib>
#include <limits>
#include <memory>

namespace g2t::app {
namespace {
constexpr usize            kMaxProfile = usize{256} * 1024;
constexpr std::string_view kCurrent    = "Profil synchronisé.";
constexpr std::string_view kInvalid    = "Profil incompatible. Copie locale conservée.";
constexpr std::string_view kTooLarge   = "Profil trop grand. Sauvegarde locale.";

using Document = std::unique_ptr<yyjson_doc, decltype(&yyjson_doc_free)>;

[[nodiscard]] std::optional<u64> revision(const yyjson_val* root) {
    const auto* value = yyjson_obj_get(root, "revision");
    if (!yyjson_is_uint(value) ||
        yyjson_get_uint(value) > static_cast<u64>(std::numeric_limits<i64>::max())) {
        return {};
    }
    return yyjson_get_uint(value);
}

[[nodiscard]] std::string encode(u64 revision, std::string_view text) {
    const std::unique_ptr<yyjson_mut_doc, decltype(&yyjson_mut_doc_free)> doc(
        yyjson_mut_doc_new(nullptr), yyjson_mut_doc_free);
    auto* root = yyjson_mut_obj(doc.get());
    yyjson_mut_doc_set_root(doc.get(), root);
    yyjson_mut_obj_add_uint(doc.get(), root, "revision", revision);
    yyjson_mut_obj_add_strn(doc.get(), root, "profile", text.data(), text.size());
    const std::unique_ptr<char, decltype(&std::free)> json(yyjson_mut_write(doc.get(), 0, nullptr),
                                                           std::free);
    return json ? std::string(json.get()) : std::string{};
}
} // namespace

std::optional<ProfileSync::Request> ProfileSync::next(save::Saves& saves, Seconds now) {
    if (pending_ || stopped_ || now < retry_at_) {
        return {};
    }
    if (saves.profile_read_only() || !saves.profile_checked() ||
        saves.profile().best_of(kTrialProfile) != 0) {
        stopped_ = true;
        message_ = "Ce profil reste local.";
        return {};
    }
    if (saves.profile_pending()) {
        message_ = "Sauvegarde locale en attente.";
        return {};
    }
    if (current_ == saves.profile_revision()) {
        return {};
    }
    message_ = "Synchronisation…";
    if (!writing_) {
        pending_ = true;
        return Request{"GET", {}};
    }
    const auto text = saves.profile_text();
    if (text.empty() || text.size() > kMaxProfile) {
        stopped_ = true;
        message_ = kTooLarge;
        return {};
    }
    sent_    = saves.profile_revision();
    pending_ = true;
    return Request{"PUT", encode(*writing_, text)};
}

void ProfileSync::retry(Seconds when, std::string_view message) noexcept {
    writing_.reset();
    current_.reset();
    retry_at_ = when;
    message_  = message;
}

bool ProfileSync::receive(save::Saves& saves, int status, std::string_view body, Seconds now) {
    if (!pending_) {
        return false;
    }
    pending_ = false;
    if (status == 409) {
        retry(now + 1, "Profil modifié ailleurs. Nouvelle lecture…");
    } else if (status == 0 || status == 429 || status >= 500) {
        retry(now + (status == 429 ? 60 : 20), "Hors ligne. Nouvel essai automatique.");
    } else if (status != 200) {
        stopped_ = true;
        message_ = status == 413 ? kTooLarge : kInvalid;
    } else if (!writing_) {
        return merge_remote(saves, body);
    } else {
        const Document doc(yyjson_read(body.data(), body.size(), 0), yyjson_doc_free);
        if (revision(yyjson_doc_get_root(doc.get())) == *writing_ + 1) {
            // A purchase made during the PUT has its own local revision and
            // will trigger another GET, even if this PUT succeeded.
            current_ = sent_;
            writing_.reset();
            message_ = kCurrent;
        } else {
            stopped_ = true;
            message_ = kInvalid;
        }
    }
    return false;
}

bool ProfileSync::merge_remote(save::Saves& saves, std::string_view body) {
    stopped_ = true;
    message_ = kInvalid;
    const Document doc(yyjson_read(body.data(), body.size(), 0), yyjson_doc_free);
    const auto*    root   = yyjson_doc_get_root(doc.get());
    const auto     number = revision(root);
    const auto*    value  = yyjson_obj_get(root, "profile");
    if (!number || saves.profile_read_only() || !saves.profile_checked() ||
        saves.profile().best_of(kTrialProfile) != 0) {
        return false;
    }
    save::Profile remote;
    if (*number != 0) {
        if (!yyjson_is_str(value) || yyjson_get_len(value) > kMaxProfile) {
            return false;
        }
        auto read = save::read_profile({yyjson_get_str(value), yyjson_get_len(value)});
        if (!read || read->newer || !read->checked || read->content.best_of(kTrialProfile) != 0) {
            return false;
        }
        remote = std::move(read->content);
    } else if (!yyjson_is_null(value)) {
        return false;
    }
    // Merge into today's local state, not the snapshot at request time.
    auto       both    = save::merge(saves.profile(), remote);
    const bool changed = both != saves.profile();
    if (changed) {
        saves.change_profile() = std::move(both);
    }
    saves.flush();
    stopped_ = false;
    if (saves.profile_pending()) {
        retry(0, "Sauvegarde locale en attente.");
    } else if (saves.profile() == remote) {
        current_ = saves.profile_revision();
        message_ = kCurrent;
    } else {
        writing_ = number;
        message_ = "Envoi du profil…";
    }
    return changed;
}
} // namespace g2t::app

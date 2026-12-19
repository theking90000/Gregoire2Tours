#include <g2t/progress/liveries.hpp>

#include "catalog_reader.hpp"
#include <yyjson.h>

#include <algorithm>
#include <format>
#include <memory>
#include <utility>

namespace g2t::progress {

using detail::read_livery;
using detail::ReadDoc;
using detail::text_of;
using detail::unknown_key;

std::expected<LiveryCatalog, std::string> LiveryCatalog::parse(std::string_view json,
                                                               std::string_view source) {
    using Fail = std::unexpected<std::string>;
    yyjson_read_err error{};
    // Not read in place: yyjson only takes a mutable pointer.
    const ReadDoc doc{yyjson_read_opts(const_cast<char*>(json.data()), // NOLINT
                                       json.size(), YYJSON_READ_NOFLAG, nullptr, &error)};
    if (!doc) {
        return Fail(std::format("{}: invalid JSON ({})", source, error.msg));
    }
    const yyjson_val* root = yyjson_doc_get_root(doc.get());
    if (!yyjson_is_obj(root)) {
        return Fail(std::format("{}: expected an object", source));
    }
    constexpr std::array<std::string_view, 2> kFields = {"version", "liveries"};
    if (const auto key = unknown_key(root, kFields)) {
        return Fail(std::format("{}: unknown field \"{}\"", source, *key));
    }
    const yyjson_val* version = yyjson_obj_get(root, "version");
    if (!yyjson_is_uint(version) || yyjson_get_uint(version) != kLiveryCatalogVersion) {
        return Fail(std::format("{}: version: expected {}", source, kLiveryCatalogVersion));
    }
    const yyjson_val* list = yyjson_obj_get(root, "liveries");
    if (!yyjson_is_arr(list) || yyjson_arr_size(list) == 0) {
        return Fail(std::format("{}: liveries: expected a list of liveries", source));
    }
    LiveryCatalog     catalog;
    usize             index = 0;
    const yyjson_val* item  = nullptr;
    yyjson_arr_iter   iterator;
    yyjson_arr_iter_init(list, &iterator);
    while ((item = yyjson_arr_iter_next(&iterator)) != nullptr) {
        const yyjson_val* id = yyjson_is_obj(item) ? yyjson_obj_get(item, "id") : nullptr;
        const std::string where =
            yyjson_is_str(id) ? std::format("{}: liveries[{}] \"{}\"", source, index, text_of(id))
                              : std::format("{}: liveries[{}]", source, index);
        std::expected<Livery, std::string> livery = read_livery(item);
        if (!livery) {
            return Fail(std::format("{}: {}", where, livery.error()));
        }
        if (catalog.find(livery->id) != nullptr) {
            return Fail(std::format("{}: id: listed twice", where));
        }
        if (index == 0 && livery->price != 0) {
            return Fail(std::format("{}: price: the first livery is worn by default, it must be "
                                    "free",
                                    where));
        }
        catalog.liveries_.push_back(std::move(*livery));
        ++index;
    }
    return catalog;
}

const Livery* LiveryCatalog::find(std::string_view id) const noexcept {
    const auto found = std::ranges::find(liveries_, id, &Livery::id);
    return found == liveries_.end() ? nullptr : &*found;
}

std::optional<usize> LiveryCatalog::index_of(std::string_view id) const noexcept {
    const auto found = std::ranges::find(liveries_, id, &Livery::id);
    if (found == liveries_.end()) {
        return std::nullopt;
    }
    return static_cast<usize>(found - liveries_.begin());
}

} // namespace g2t::progress

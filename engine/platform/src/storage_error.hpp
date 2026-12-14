#pragma once

#include <g2t/platform/storage.hpp>

#include <expected>
#include <string_view>

namespace g2t::platform {

// The error of every storage given a name is_valid_storage_name() refuses.
[[nodiscard]] std::unexpected<StorageError> invalid_storage_name(std::string_view name);

} // namespace g2t::platform

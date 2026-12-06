#pragma once

#include <string>

namespace g2t::assets {

// Why an asset or the catalog was refused: one readable line naming the
// file and what is wrong in it, ready for the log.
struct Error {
    std::string message;
};

} // namespace g2t::assets

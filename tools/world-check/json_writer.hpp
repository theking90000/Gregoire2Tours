#pragma once

#include <g2t/core/types.hpp>

#include <string>
#include <string_view>
#include <vector>

namespace g2t::tools {

// Writes JSON text by hand (yyjson's writer is left out of the build): the
// commas between members and items are placed for the caller.
//
//     JsonWriter json;
//     json.open('{');
//     json.key("id").text("porte");
//     json.key("rows").open('[').number(1.0).close();
//     json.close();
class JsonWriter {
public:
    JsonWriter& open(char bracket);
    JsonWriter& close();
    JsonWriter& key(std::string_view name);
    JsonWriter& text(std::string_view value);
    JsonWriter& number(f64 value, int decimals = 3);
    JsonWriter& integer(i64 value);
    JsonWriter& boolean(bool value);
    JsonWriter& null();

    [[nodiscard]] const std::string& str() const noexcept { return out_; }

private:
    void before_value();

    std::string       out_;
    std::vector<char> open_;  // the brackets not closed yet
    std::vector<bool> first_; // whether nothing was written in each yet
    bool              after_key_ = false;
};

} // namespace g2t::tools

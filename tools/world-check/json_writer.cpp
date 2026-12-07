#include "json_writer.hpp"

#include <cmath>
#include <format>

namespace g2t::tools {

void JsonWriter::before_value() {
    if (after_key_) {
        after_key_ = false;
        return;
    }
    if (!first_.empty()) {
        if (!first_.back()) {
            out_ += ',';
        }
        first_.back() = false;
    }
}

JsonWriter& JsonWriter::open(char bracket) {
    before_value();
    out_ += bracket;
    open_.push_back(bracket);
    first_.push_back(true);
    return *this;
}

JsonWriter& JsonWriter::close() {
    out_ += open_.back() == '{' ? '}' : ']';
    open_.pop_back();
    first_.pop_back();
    if (open_.size() <= 2) {
        out_ += '\n'; // the report's top-level items each on a line, for diffs
    }
    return *this;
}

JsonWriter& JsonWriter::key(std::string_view name) {
    text(name);
    out_ += ':';
    after_key_ = true;
    return *this;
}

JsonWriter& JsonWriter::text(std::string_view value) {
    before_value();
    out_ += '"';
    for (const char c : value) {
        switch (c) {
        case '"': out_ += "\\\""; break;
        case '\\': out_ += "\\\\"; break;
        case '\n': out_ += "\\n"; break;
        case '\t': out_ += "\\t"; break;
        default:
            if (static_cast<unsigned char>(c) < 0x20) {
                out_ += std::format("\\u{:04x}", static_cast<int>(c));
            } else {
                out_ += c;
            }
        }
    }
    out_ += '"';
    return *this;
}

JsonWriter& JsonWriter::number(f64 value, int decimals) {
    if (!std::isfinite(value)) {
        return null();
    }
    before_value();
    std::string digits = std::format("{:.{}f}", value, decimals);
    if (digits.contains('.')) {
        while (digits.back() == '0') {
            digits.pop_back();
        }
        if (digits.back() == '.') {
            digits.pop_back();
        }
    }
    out_ += digits == "-0" ? "0" : digits;
    return *this;
}

JsonWriter& JsonWriter::integer(i64 value) {
    before_value();
    out_ += std::to_string(value);
    return *this;
}

JsonWriter& JsonWriter::boolean(bool value) {
    before_value();
    out_ += value ? "true" : "false";
    return *this;
}

JsonWriter& JsonWriter::null() {
    before_value();
    out_ += "null";
    return *this;
}

} // namespace g2t::tools

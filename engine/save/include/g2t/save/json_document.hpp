#pragma once

#include <g2t/core/types.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>

// yyjson's mutable tree, for migrations (include <yyjson.h> to write one).
struct yyjson_mut_doc; // NOLINT(readability-identifier-naming): yyjson's name
struct yyjson_mut_val; // NOLINT(readability-identifier-naming): yyjson's name

namespace g2t::save {

struct DocumentInfo;

// A save document on the device (C30, decisions 5 to 7): one JSON object,
// readable by a person, whose first members say what it is and whose last
// one is its checksum:
//
//     {
//       "document": "profile",
//       "version": 1,
//       "device": "3f9a0c7e12b45d68",
//       "revision": 12,
//       "saved_at": "2026-12-14T18:03:27Z",
//       … the content …
//       "checksum": "crc32:5be0e5c4"
//     }
//
// The checksum is the CRC-32 of the object without it, written compactly
// (yyjson, members in their order): spaces and line breaks added by hand do
// not matter, a changed value does. A document without a checksum is
// accepted (edited by hand, decision 12: the player may change their file);
// a wrong one marks it damaged.

// Changes a document of version `from` into version `from + 1`, in place.
// False when it cannot (the document is then treated as damaged).
using MigrateFn = bool (*)(yyjson_mut_doc* document, yyjson_mut_val* root) noexcept;

struct Migration {
    u32       from    = 0;
    MigrateFn migrate = nullptr;
};

// A kind of document: its name, its current version, and one migration per
// older version (decision 7).
struct Format {
    std::string_view           name;
    u32                        version = 1;
    std::span<const Migration> migrations;
};

enum class ReadProblem : u8 {
    NotJson,         // cut short, or not JSON at all
    NotADocument,    // JSON, but not one of ours (no name, version…)
    OtherDocument,   // another kind of document (a profile read as settings)
    BadChecksum,     // altered or damaged
    NoMigration,     // an older version the game cannot bring up to date
    MigrationFailed, // a migration refused it
};

[[nodiscard]] std::string_view name(ReadProblem problem) noexcept;

struct ReadError {
    ReadProblem problem = ReadProblem::NotJson;
    std::string detail; // a readable line for the log
};

// A document's JSON tree: read, checked, and brought to its format's
// version. Its members are the header's and the content's; the checksum is
// gone.
class JsonDocument {
public:
    JsonDocument();
    ~JsonDocument();
    JsonDocument(JsonDocument&&) noexcept;
    JsonDocument& operator=(JsonDocument&&) noexcept;
    JsonDocument(const JsonDocument&)            = delete;
    JsonDocument& operator=(const JsonDocument&) = delete;

    [[nodiscard]] yyjson_mut_doc* document() const noexcept;
    [[nodiscard]] yyjson_mut_val* root() const noexcept;

    // The header as it was read (its version: the one on the device).
    [[nodiscard]] const DocumentInfo& info() const noexcept;

    // Written by a newer game: read as far as possible, never written back.
    [[nodiscard]] bool newer() const noexcept;
    // False when it had no checksum (edited by hand).
    [[nodiscard]] bool checked() const noexcept;

    struct State;

private:
    friend std::expected<JsonDocument, ReadError> read_document(std::string_view text,
                                                                const Format&    format);
    friend JsonDocument new_document(const Format& format, const DocumentInfo& info);

    std::unique_ptr<State> state_;
};

// Reads, checks and migrates a document of `format`.
[[nodiscard]] std::expected<JsonDocument, ReadError> read_document(std::string_view text,
                                                                   const Format&    format);

// An empty document of `format` with this header (`info.version` is
// replaced by the format's), ready for its content.
[[nodiscard]] JsonDocument new_document(const Format& format, const DocumentInfo& info);

// The document's text: its members, two spaces of indentation, then its
// checksum. Ends with a line break.
[[nodiscard]] std::string write_document(const JsonDocument& document);

// "2026-12-14T18:03:27Z" for a time in Unix seconds, and back (nothing
// when the text is not that form).
[[nodiscard]] std::string        format_utc(i64 unix_seconds);
[[nodiscard]] std::optional<i64> parse_utc(std::string_view text) noexcept;

} // namespace g2t::save

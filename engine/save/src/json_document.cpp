#include <g2t/core/assert.hpp>
#include <g2t/core/checksum.hpp>
#include <g2t/save/documents.hpp>
#include <g2t/save/json_document.hpp>

#include <yyjson.h>

#include <charconv>
#include <chrono>
#include <cstdlib>
#include <format>
#include <memory>
#include <utility>

namespace g2t::save {

namespace {

using Fail = std::unexpected<ReadError>;

constexpr const char*      kDocumentKey = "document";
constexpr const char*      kVersionKey  = "version";
constexpr const char*      kDeviceKey   = "device";
constexpr const char*      kRevisionKey = "revision";
constexpr const char*      kSavedAtKey  = "saved_at";
constexpr const char*      kChecksumKey = "checksum";
constexpr std::string_view kCrc32       = "crc32:";
// A number that is not one (NaN, infinity) is written null, never refused:
// writing a save never fails. The checksum is computed the same way.
constexpr yyjson_write_flag kWriteFlags = YYJSON_WRITE_INF_AND_NAN_AS_NULL;

struct DocFree {
    void operator()(yyjson_doc* document) const noexcept { yyjson_doc_free(document); }
};
struct MutDocFree {
    void operator()(yyjson_mut_doc* document) const noexcept { yyjson_mut_doc_free(document); }
};
// yyjson's writer hands out malloc'ed text.
struct TextFree {
    // NOLINTNEXTLINE(cppcoreguidelines-no-malloc,cppcoreguidelines-owning-memory): yyjson's
    void operator()(char* text) const noexcept { std::free(text); }
};
using ReadDoc     = std::unique_ptr<yyjson_doc, DocFree>;
using MutDoc      = std::unique_ptr<yyjson_mut_doc, MutDocFree>;
using WrittenText = std::unique_ptr<char, TextFree>;

[[nodiscard]] std::optional<std::string_view> text_member(const yyjson_mut_val* object,
                                                          const char*           key) noexcept {
    const yyjson_mut_val* value = yyjson_mut_obj_get(object, key);
    if (!yyjson_mut_is_str(value)) {
        return std::nullopt;
    }
    return std::string_view(yyjson_mut_get_str(value), yyjson_mut_get_len(value));
}

[[nodiscard]] std::optional<u64> whole_member(const yyjson_mut_val* object,
                                              const char*           key) noexcept {
    const yyjson_mut_val* value = yyjson_mut_obj_get(object, key);
    return yyjson_mut_is_uint(value) ? std::optional(yyjson_mut_get_uint(value)) : std::nullopt;
}

// The CRC-32 of `root` written compactly, without its checksum member,
// which `root` must not have.
[[nodiscard]] u32 checksum_of(const yyjson_mut_val* root) {
    usize             length = 0;
    const WrittenText text{yyjson_mut_val_write(root, kWriteFlags, &length)};
    G2T_ASSERT(text != nullptr);
    return crc32(std::string_view(text.get(), length));
}

[[nodiscard]] std::optional<u32> parse_checksum(std::string_view text) noexcept {
    if (!text.starts_with(kCrc32) || text.size() != kCrc32.size() + 8) {
        return std::nullopt;
    }
    const std::string_view digits = text.substr(kCrc32.size());
    u32                    value  = 0;
    const char* const      last   = std::to_address(digits.end());
    const auto [end, error] = std::from_chars(std::to_address(digits.begin()), last, value, 16);
    return error == std::errc{} && end == last ? std::optional(value) : std::nullopt;
}

} // namespace

struct JsonDocument::State {
    MutDoc       document;
    DocumentInfo info;
    bool         newer   = false;
    bool         checked = true;
};

JsonDocument::JsonDocument() : state_(std::make_unique<State>()) {
}
JsonDocument::~JsonDocument()                                  = default;
JsonDocument::JsonDocument(JsonDocument&&) noexcept            = default;
JsonDocument& JsonDocument::operator=(JsonDocument&&) noexcept = default;

yyjson_mut_doc* JsonDocument::document() const noexcept {
    return state_->document.get();
}

yyjson_mut_val* JsonDocument::root() const noexcept {
    return yyjson_mut_doc_get_root(state_->document.get());
}

const DocumentInfo& JsonDocument::info() const noexcept {
    return state_->info;
}

bool JsonDocument::newer() const noexcept {
    return state_->newer;
}

bool JsonDocument::checked() const noexcept {
    return state_->checked;
}

std::string_view name(ReadProblem problem) noexcept {
    switch (problem) {
    case ReadProblem::NotJson: return "not JSON (cut short?)";
    case ReadProblem::NotADocument: return "not a save document";
    case ReadProblem::OtherDocument: return "another document";
    case ReadProblem::BadChecksum: return "wrong checksum (damaged)";
    case ReadProblem::NoMigration: return "an old version without migration";
    case ReadProblem::MigrationFailed: return "its migration failed";
    }
    return "?";
}

std::expected<JsonDocument, ReadError> read_document(std::string_view text, const Format& format) {
    const auto fail = [&](ReadProblem problem, std::string_view why) {
        return Fail({.problem = problem, .detail = std::format("{}: {}", format.name, why)});
    };

    const ReadDoc read{yyjson_read(text.data(), text.size(), YYJSON_READ_NOFLAG)};
    if (!read) {
        return fail(ReadProblem::NotJson, "not JSON (cut short?)");
    }
    JsonDocument document;
    document.state_->document.reset(yyjson_doc_mut_copy(read.get(), nullptr));
    yyjson_mut_val* root = document.root();
    if (!yyjson_mut_is_obj(root)) {
        return fail(ReadProblem::NotADocument, "not a JSON object");
    }

    // The checksum first: nothing of a damaged document is trusted.
    if (const yyjson_mut_val* stored = yyjson_mut_obj_remove_key(root, kChecksumKey);
        stored != nullptr) {
        const std::optional<u32> expected =
            yyjson_mut_is_str(stored)
                ? parse_checksum({yyjson_mut_get_str(stored), yyjson_mut_get_len(stored)})
                : std::nullopt;
        if (!expected) {
            return fail(ReadProblem::BadChecksum, "unreadable checksum");
        }
        if (const u32 actual = checksum_of(root); actual != *expected) {
            return fail(
                ReadProblem::BadChecksum,
                std::format("checksum {:08x}, its content gives {:08x}", *expected, actual));
        }
    } else {
        document.state_->checked = false;
    }

    const std::optional<std::string_view> kind    = text_member(root, kDocumentKey);
    const std::optional<u64>              version = whole_member(root, kVersionKey);
    if (!kind || !version || *version == 0 || *version > 0xFFFF'FFFFu) {
        return fail(ReadProblem::NotADocument, "no document name or version");
    }
    if (*kind != format.name) {
        return fail(ReadProblem::OtherDocument, std::format("a '{}' document", *kind));
    }

    DocumentInfo& info     = document.state_->info;
    info.version           = static_cast<u32>(*version);
    info.device            = std::string(text_member(root, kDeviceKey).value_or(""));
    info.revision          = whole_member(root, kRevisionKey).value_or(0);
    info.saved_at          = parse_utc(text_member(root, kSavedAtKey).value_or("")).value_or(0);
    document.state_->newer = info.version > format.version;

    // Older: one step at a time, up to the current version.
    for (u32 from = info.version; from < format.version; ++from) {
        const Migration* step = nullptr;
        for (const Migration& migration : format.migrations) {
            if (migration.from == from) {
                step = &migration;
            }
        }
        if (step == nullptr || step->migrate == nullptr) {
            return fail(ReadProblem::NoMigration,
                        std::format("no migration from version {} to {}", from, from + 1));
        }
        if (!step->migrate(document.document(), root)) {
            return fail(ReadProblem::MigrationFailed,
                        std::format("the migration from version {} to {} failed", from, from + 1));
        }
    }
    if (info.version < format.version) {
        // Now of the current version: written again, it is not migrated twice.
        yyjson_mut_val* stored = yyjson_mut_obj_get(root, kVersionKey);
        yyjson_mut_set_uint(stored, format.version);
    }
    return document;
}

JsonDocument new_document(const Format& format, const DocumentInfo& info) {
    JsonDocument document;
    document.state_->document.reset(yyjson_mut_doc_new(nullptr));
    yyjson_mut_doc* doc  = document.document();
    yyjson_mut_val* root = yyjson_mut_obj(doc);
    yyjson_mut_doc_set_root(doc, root);

    DocumentInfo& stored = document.state_->info;
    stored               = info;
    stored.version       = format.version;
    // Keys are literals (yyjson keeps the pointer); values are copied.
    yyjson_mut_obj_add_strncpy(doc, root, kDocumentKey, format.name.data(), format.name.size());
    yyjson_mut_obj_add_uint(doc, root, kVersionKey, stored.version);
    yyjson_mut_obj_add_strncpy(doc, root, kDeviceKey, stored.device.data(), stored.device.size());
    yyjson_mut_obj_add_uint(doc, root, kRevisionKey, stored.revision);
    const std::string saved_at = format_utc(stored.saved_at);
    yyjson_mut_obj_add_strncpy(doc, root, kSavedAtKey, saved_at.data(), saved_at.size());
    return document;
}

std::string write_document(const JsonDocument& document) {
    // A copy: the document itself never holds its checksum.
    const MutDoc    copy{yyjson_mut_doc_mut_copy(document.document(), nullptr)};
    yyjson_mut_val* root = yyjson_mut_doc_get_root(copy.get());
    G2T_ASSERT(yyjson_mut_is_obj(root));
    const std::string checksum = std::format("{}{:08x}", kCrc32, checksum_of(root));
    yyjson_mut_obj_add_strncpy(copy.get(), root, kChecksumKey, checksum.data(), checksum.size());

    usize             length = 0;
    const WrittenText text{
        yyjson_mut_write(copy.get(), kWriteFlags | YYJSON_WRITE_PRETTY_TWO_SPACES, &length)};
    G2T_ASSERT(text != nullptr);
    std::string written(text.get(), length);
    written += '\n';
    return written;
}

std::string format_utc(i64 unix_seconds) {
    // By hand, not with chrono's formatter: that one brings the locale
    // machinery into the WebAssembly build.
    using namespace std::chrono;
    const sys_seconds       time{seconds(unix_seconds)};
    const sys_days          day = floor<days>(time);
    const year_month_day    date{day};
    const hh_mm_ss<seconds> clock{time - day};
    return std::format("{:04}-{:02}-{:02}T{:02}:{:02}:{:02}Z", static_cast<int>(date.year()),
                       static_cast<unsigned>(date.month()), static_cast<unsigned>(date.day()),
                       clock.hours().count(), clock.minutes().count(), clock.seconds().count());
}

std::optional<i64> parse_utc(std::string_view text) noexcept {
    // YYYY-MM-DDTHH:MM:SSZ
    if (text.size() != 20 || text[4] != '-' || text[7] != '-' || text[10] != 'T' ||
        text[13] != ':' || text[16] != ':' || text[19] != 'Z') {
        return std::nullopt;
    }
    const auto field = [&](usize at, usize length) -> std::optional<int> {
        const std::string_view digits = text.substr(at, length);
        int                    value  = 0;
        const char* const      last   = std::to_address(digits.end());
        const auto [end, error] = std::from_chars(std::to_address(digits.begin()), last, value);
        return error == std::errc{} && end == last ? std::optional(value) : std::nullopt;
    };
    const auto year   = field(0, 4);
    const auto month  = field(5, 2);
    const auto day    = field(8, 2);
    const auto hour   = field(11, 2);
    const auto minute = field(14, 2);
    const auto second = field(17, 2);
    if (!year || !month || !day || !hour || !minute || !second || *hour > 23 || *minute > 59 ||
        *second > 59) {
        return std::nullopt;
    }
    using namespace std::chrono;
    const year_month_day date{std::chrono::year(*year),
                              std::chrono::month(static_cast<unsigned>(*month)),
                              std::chrono::day(static_cast<unsigned>(*day))};
    if (!date.ok()) {
        return std::nullopt;
    }
    const sys_seconds time = sys_days(date) + hours(*hour) + minutes(*minute) + seconds(*second);
    return time.time_since_epoch().count();
}

} // namespace g2t::save

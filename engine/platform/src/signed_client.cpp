#include <g2t/platform/signed_client.hpp>
#include <g2t/platform/storage.hpp>

#if defined(G2T_ONLINE_URL) && !defined(__EMSCRIPTEN__)
#include "disk_file.hpp"
#include <curl/curl.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <yyjson.h>

#include <array>
#include <atomic>
#include <cerrno>
#include <format>
#include <span>
#include <thread>

#ifdef _WIN32
#include <io.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif
#elifdef G2T_ONLINE_URL
#include "web/bridge.hpp"
#endif

namespace g2t::platform {

#ifdef G2T_ONLINE_URL
namespace {
constexpr usize kLimit = usize{2} * 1024 * 1024;

#ifndef __EMSCRIPTEN__
using Key = std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)>;

[[nodiscard]] std::string hex(std::span<const unsigned char> bytes) {
    constexpr std::string_view kDigits = "0123456789abcdef";
    std::string                text;
    text.reserve(bytes.size() * 2);
    for (auto byte : bytes) {
        text.push_back(kDigits[byte >> 4]);
        text.push_back(kDigits[byte & 15]);
    }
    return text;
}

// Never overwrite an unreadable key or race another instance to replace it.
[[nodiscard]] bool save_key(const std::filesystem::path&   path,
                            std::span<const unsigned char> bytes) {
#ifdef _WIN32
    const FileHandle file(_wfopen(path.c_str(), L"wbx"));
    return file && std::fwrite(bytes.data(), 1, bytes.size(), file.get()) == bytes.size() &&
           std::fflush(file.get()) == 0 && _commit(_fileno(file.get())) == 0;
#else
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg): open with owner-only permissions
    const int fd = ::open(path.c_str(), O_CREAT | O_EXCL | O_WRONLY | O_CLOEXEC, 0600);
    if (fd < 0) {
        return false;
    }
    const bool saved =
        ::write(fd, bytes.data(), bytes.size()) == static_cast<ssize_t>(bytes.size()) &&
        ::fsync(fd) == 0;
    return ::close(fd) == 0 && saved;
#endif
}

[[nodiscard]] Key device_key(const std::filesystem::path& path) {
    std::array<unsigned char, 32> seed{};
    const FileHandle              file = open_file(path, FileMode::Read);
    const bool ok = file ? std::fread(seed.data(), 1, seed.size(), file.get()) == seed.size() &&
                               std::fgetc(file.get()) == EOF && std::feof(file.get()) != 0
                         : errno == ENOENT && RAND_priv_bytes(seed.data(), seed.size()) == 1 &&
                               save_key(path, seed);
    Key key(ok ? EVP_PKEY_new_raw_private_key(EVP_PKEY_ED25519, nullptr, seed.data(), seed.size())
               : nullptr,
            EVP_PKEY_free);
    OPENSSL_cleanse(seed.data(), seed.size());
    return key;
}

usize receive(char* data, usize size, usize count, void* output) {
    auto&       body   = *static_cast<std::string*>(output);
    const usize length = size * count;
    if (length > kLimit - body.size()) {
        return 0;
    }
    body.append(data, length);
    return length;
}

[[nodiscard]] SignedReply send(const std::string& method, const std::string& path,
                               const std::string&                 body,
                               std::initializer_list<std::string> headers = {}) {
    const std::unique_ptr<CURL, decltype(&curl_easy_cleanup)>         curl(curl_easy_init(),
                                                                           curl_easy_cleanup);
    const std::unique_ptr<curl_slist, decltype(&curl_slist_free_all)> list(
        curl_slist_append(nullptr, "Content-Type: application/json"), curl_slist_free_all);
    if (!curl || !list) {
        return {};
    }
    for (const auto& header : headers) {
        if (curl_slist_append(list.get(), header.c_str()) == nullptr) {
            return {};
        }
    }

    SignedReply       response;
    const std::string url    = G2T_ONLINE_URL + path;
    auto*             handle = curl.get();
    // libcurl verifies TLS and does not follow redirects by default.
    if (curl_easy_setopt(handle, CURLOPT_URL, url.c_str()) != CURLE_OK ||
        curl_easy_setopt(handle, CURLOPT_HTTPHEADER, list.get()) != CURLE_OK ||
        curl_easy_setopt(handle, CURLOPT_NOSIGNAL, 1L) != CURLE_OK ||
        curl_easy_setopt(handle, CURLOPT_TIMEOUT_MS, 6000L) != CURLE_OK ||
        curl_easy_setopt(handle, CURLOPT_WRITEFUNCTION, receive) != CURLE_OK ||
        curl_easy_setopt(handle, CURLOPT_WRITEDATA, &response.body) != CURLE_OK ||
        (!body.empty() && curl_easy_setopt(handle, CURLOPT_POSTFIELDS, body.c_str()) != CURLE_OK) ||
        curl_easy_setopt(handle, CURLOPT_CUSTOMREQUEST, method.c_str()) != CURLE_OK ||
        curl_easy_perform(handle) != CURLE_OK) {
        return {};
    }
    long status = 0;
    if (curl_easy_getinfo(handle, CURLINFO_RESPONSE_CODE, &status) != CURLE_OK) {
        return {};
    }
    response.status = static_cast<int>(status);
    return response;
}

[[nodiscard]] SignedReply exchange(const std::string& location, const std::string& method,
                                   const std::string& path, const std::string& body) {
    if (location.empty()) {
        return send(method, path, body);
    }
    auto                          key = device_key(location);
    std::array<unsigned char, 32> raw{};
    usize                         size = raw.size();
    if (!key || EVP_PKEY_get_raw_public_key(key.get(), raw.data(), &size) != 1 ||
        size != raw.size()) {
        return {};
    }
    const auto id        = hex(raw);
    auto       challenge = send("POST", "/v1/challenge", std::format(R"({{"key":"{}"}})", id));
    if (challenge.status != 200) {
        return challenge;
    }
    const std::unique_ptr<yyjson_doc, decltype(&yyjson_doc_free)> doc(
        yyjson_read(challenge.body.data(), challenge.body.size(), 0), yyjson_doc_free);
    const auto* field = yyjson_obj_get(yyjson_doc_get_root(doc.get()), "challenge");
    if (!yyjson_is_str(field) || yyjson_get_len(field) != 64) {
        return {};
    }
    const std::string nonce(yyjson_get_str(field), 64);
    if (nonce.find_first_not_of("0123456789abcdef") != std::string::npos) {
        return {};
    }

    const auto message = std::format("g2t-v1\n{}\n{}\n{}\n{}", method, path, nonce, body);
    const std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> ctx(EVP_MD_CTX_new(),
                                                                      EVP_MD_CTX_free);
    std::array<unsigned char, 64>                                 signature{};
    size = signature.size();
    if (!ctx || EVP_DigestSignInit(ctx.get(), nullptr, nullptr, nullptr, key.get()) != 1 ||
        EVP_DigestSign(ctx.get(), signature.data(), &size,
                       // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): EVP bytes
                       reinterpret_cast<const unsigned char*>(message.data()),
                       message.size()) != 1 ||
        size != signature.size()) {
        return {};
    }

    auto result = send(method, path, body,
                       {"X-Key: " + id, "X-Challenge: " + nonce, "X-Signature: " + hex(signature)});
    result.public_key = id;
    return result;
}
#endif
} // namespace

struct SignedClient::Pending {
#ifdef __EMSCRIPTEN__
    std::optional<SignedReply> result;
    ~Pending() { web::cancel_signed(result); }
#else
    SignedReply       result;
    std::atomic<bool> ready{false};
    std::jthread      worker;
#endif
};

SignedClient::SignedClient(const Storage& storage)
#ifdef __EMSCRIPTEN__
    : configured_(true) {
    constexpr auto kStorage = StorageKind::Browser;
#else
    : configured_(curl_global_init(CURL_GLOBAL_DEFAULT) == CURLE_OK) {
    constexpr auto kStorage = StorageKind::Disk;
#endif
    if (configured_ && storage.kind() == kStorage) {
        location_ = storage.location("device-" G2T_SERVICE ".key");
    }
}

SignedClient::~SignedClient() {
#ifndef __EMSCRIPTEN__
    pending_.reset();
    if (configured()) {
        curl_global_cleanup();
    }
#endif
}

std::string_view SignedClient::account_slot() noexcept {
    return "account-" G2T_SERVICE;
}

bool SignedClient::start(std::string method, std::string path, std::string body) {
    return available() && begin(location_, std::move(method), std::move(path), std::move(body));
}

bool SignedClient::get_public(std::string path) {
    return configured() && begin({}, "GET", std::move(path), {});
}

bool SignedClient::begin(std::string location, std::string method, std::string path,
                         std::string body) {
    if (busy() || !path.starts_with("/v1/") ||
        path.find_first_not_of("abcdefghijklmnopqrstuvwxyz", 4) != std::string::npos ||
        body.size() > kLimit || body.contains('\0')) {
        return false;
    }
    if (method == "POST" && body.empty()) {
        body = "{}";
    }
    if (!(method == "POST" || method == "PUT" ||
          ((method == "GET" || method == "DELETE") && body.empty()))) {
        return false;
    }
    pending_ = std::make_unique<Pending>();
#ifdef __EMSCRIPTEN__
    web::start_signed(pending_->result, location, method, path, body, kLimit);
#else
    pending_->worker =
        std::jthread([pending = pending_.get(), location = std::move(location),
                      method = std::move(method), path = std::move(path), body = std::move(body)] {
            pending->result = exchange(location, method, path, body);
            pending->ready.store(true, std::memory_order_release);
        });
#endif
    return true;
}

std::optional<SignedReply> SignedClient::poll() {
    if (!pending_) {
        return {};
    }
#ifdef __EMSCRIPTEN__
    if (!pending_->result) {
        return {};
    }
#else
    if (!pending_->ready.load(std::memory_order_acquire)) {
        return {};
    }
#endif
    auto done = std::move(pending_);
    return std::move(done->result);
}
#else
struct SignedClient::Pending {};
SignedClient::SignedClient(const Storage&) {
}
SignedClient::~SignedClient() = default;
std::string_view SignedClient::account_slot() noexcept {
    return {};
}
bool SignedClient::get_public(std::string) {
    return false;
}
bool SignedClient::start(std::string, std::string, std::string) {
    return false;
}
std::optional<SignedReply> SignedClient::poll() {
    return {};
}
#endif

} // namespace g2t::platform

#include <g2t/audio/vorbis.hpp>
#include <g2t/core/assert.hpp>

#include <stb_vorbis.c> // NOLINT(bugprone-suspicious-include): stb's header part only

#include <algorithm>
#include <array>
#include <format>
#include <limits>
#include <utility>

namespace g2t::audio {

struct VorbisDecoder::State {
    std::vector<std::byte> file; // stb_vorbis reads it in place
    stb_vorbis*            vorbis = nullptr;
    std::string            name;
    Clip                   clip;
    u32                    decoded = 0;

    State()                        = default;
    State(const State&)            = delete;
    State& operator=(const State&) = delete;
    State(State&&)                 = delete;
    State& operator=(State&&)      = delete;
    ~State() {
        if (vorbis != nullptr) {
            stb_vorbis_close(vorbis);
        }
    }
};

VorbisDecoder::VorbisDecoder(std::unique_ptr<State> state) noexcept : state_(std::move(state)) {
}
VorbisDecoder::VorbisDecoder(VorbisDecoder&&) noexcept            = default;
VorbisDecoder& VorbisDecoder::operator=(VorbisDecoder&&) noexcept = default;
VorbisDecoder::~VorbisDecoder()                                   = default;

std::expected<VorbisDecoder, std::string> VorbisDecoder::open(std::vector<std::byte> file,
                                                              std::string_view       name) {
    auto state  = std::make_unique<State>();
    state->file = std::move(file);
    state->name = name;
    if (state->file.size() > static_cast<usize>(std::numeric_limits<int>::max())) {
        return std::unexpected(std::format("{}: too large", name));
    }
    int error = 0;
    state->vorbis =
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): bytes as stb's bytes
        stb_vorbis_open_memory(reinterpret_cast<const unsigned char*>(state->file.data()),
                               static_cast<int>(state->file.size()), &error, nullptr);
    if (state->vorbis == nullptr) {
        return std::unexpected(
            std::format("{}: not an OGG Vorbis file (stb_vorbis error {})", name, error));
    }
    const stb_vorbis_info info = stb_vorbis_get_info(state->vorbis);
    if (std::cmp_not_equal(info.sample_rate, kSampleRate)) {
        return std::unexpected(std::format("{}: {} Hz, the game's sounds are at {} Hz", name,
                                           info.sample_rate, kSampleRate));
    }
    if (info.channels < 1 || std::cmp_greater(info.channels, kMaxChannels)) {
        return std::unexpected(
            std::format("{}: {} channels, 1 or 2 expected", name, info.channels));
    }
    const unsigned int frames = stb_vorbis_stream_length_in_samples(state->vorbis);
    if (frames == 0 || frames > kMaxClipFrames) {
        return std::unexpected(std::format("{}: no length in its last page", name));
    }
    stb_vorbis_seek_start(state->vorbis);
    state->clip.channels = static_cast<u32>(info.channels);
    state->clip.frames   = frames;
    // The samples' memory waits for the first decode(): a caller that
    // expected another length (SoundBank checks the catalog's) refuses the
    // file before a bogus length can take up to a gigabyte.
    return VorbisDecoder(std::move(state));
}

u32 VorbisDecoder::channels() const noexcept {
    return state_ ? state_->clip.channels : 0;
}

u32 VorbisDecoder::frames() const noexcept {
    return state_ ? state_->clip.frames : 0;
}

u32 VorbisDecoder::decoded() const noexcept {
    return state_ ? state_->decoded : 0;
}

bool VorbisDecoder::done() const noexcept {
    return state_ && state_->vorbis == nullptr;
}

std::expected<bool, std::string> VorbisDecoder::decode(u32 max_frames) {
    G2T_ASSERT(state_ != nullptr, "a decoder not taken yet");
    State& s = *state_;
    if (s.vorbis == nullptr) {
        return true;
    }
    const u32 channels = s.clip.channels;
    if (s.clip.samples.empty()) {
        s.clip.samples.resize(static_cast<usize>(s.clip.frames) * channels); // once
    }
    const u32 wanted = std::min(max_frames, s.clip.frames - s.decoded);
    if (wanted > 0) {
        const int got = stb_vorbis_get_samples_short_interleaved(
            s.vorbis, static_cast<int>(channels),
            std::span(s.clip.samples).subspan(static_cast<usize>(s.decoded) * channels).data(),
            static_cast<int>(wanted * channels));
        if (got == 0) {
            return std::unexpected(
                std::format("{}: cut short, {} frames of {}", s.name, s.decoded, s.clip.frames));
        }
        s.decoded += static_cast<u32>(got);
    }
    if (s.decoded < s.clip.frames) {
        return false;
    }
    // Nothing may follow: the length is the loop's.
    std::array<short, 2 * usize{kMaxChannels}> extra{};
    if (stb_vorbis_get_samples_short_interleaved(s.vorbis, static_cast<int>(channels), extra.data(),
                                                 static_cast<int>(extra.size())) != 0) {
        return std::unexpected(std::format(
            "{}: holds more frames than the {} its last page announced", s.name, s.clip.frames));
    }
    stb_vorbis_close(s.vorbis);
    s.vorbis = nullptr;
    s.file   = {};
    return true;
}

Clip VorbisDecoder::take() noexcept {
    G2T_ASSERT(done(), "a decoded file");
    Clip clip = std::move(state_->clip);
    state_.reset();
    return clip;
}

std::expected<Clip, std::string> decode_vorbis(std::span<const std::byte> file,
                                               std::string_view           name) {
    auto decoder = VorbisDecoder::open({file.begin(), file.end()}, name);
    if (!decoder) {
        return std::unexpected(std::move(decoder.error()));
    }
    for (;;) {
        const auto done = decoder->decode(kMaxClipFrames);
        if (!done) {
            return std::unexpected(done.error());
        }
        if (*done) {
            return decoder->take();
        }
    }
}

} // namespace g2t::audio

#pragma once

#include <g2t/audio/clip.hpp>
#include <g2t/core/types.hpp>

#include <cstddef>
#include <expected>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace g2t::audio {

// Decodes an OGG Vorbis file into a Clip, a slice at a time, so that a
// 30-second music never stalls a frame (C17 decision 4: decoded at load,
// never while mixing). The clip's memory is taken once, at the first
// decode() (the file's length is read from its last page when it opens:
// check frames() and channels() first), and the decoded length is checked
// against it: exactly the frames the encoder was given,
// which the music's loops count on.
class VorbisDecoder {
public:
    // Reads the headers. The file must be at kSampleRate, mono or stereo.
    // `name` names it in error messages.
    [[nodiscard]] static std::expected<VorbisDecoder, std::string> open(std::vector<std::byte> file,
                                                                        std::string_view name);

    VorbisDecoder(VorbisDecoder&&) noexcept;
    VorbisDecoder& operator=(VorbisDecoder&&) noexcept;
    VorbisDecoder(const VorbisDecoder&)            = delete;
    VorbisDecoder& operator=(const VorbisDecoder&) = delete;
    ~VorbisDecoder();

    [[nodiscard]] u32  channels() const noexcept;
    [[nodiscard]] u32  frames() const noexcept; // the whole file's
    [[nodiscard]] u32  decoded() const noexcept;
    [[nodiscard]] bool done() const noexcept;

    // Decodes about `max_frames` more frames (whole Vorbis packets); returns
    // done(). An error if the stream is cut or holds more or fewer frames
    // than its last page announced.
    std::expected<bool, std::string> decode(u32 max_frames);

    // The clip, once done(); the decoder is then empty.
    [[nodiscard]] Clip take() noexcept;

private:
    struct State;
    explicit VorbisDecoder(std::unique_ptr<State> state) noexcept;
    std::unique_ptr<State> state_;
};

// A whole file at once (tests, tools).
[[nodiscard]] std::expected<Clip, std::string> decode_vorbis(std::span<const std::byte> file,
                                                             std::string_view           name);

} // namespace g2t::audio

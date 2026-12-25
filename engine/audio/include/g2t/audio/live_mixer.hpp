#pragma once

#include <g2t/audio/clip.hpp>
#include <g2t/audio/mixer.hpp>
#include <g2t/audio/orders.hpp>
#include <g2t/core/spsc_queue.hpp>
#include <g2t/core/types.hpp>

#include <array>
#include <atomic>
#include <span>
#include <vector>

namespace g2t::audio {

// The time an order waits before the audio side mixes it (C20 T6), in ms:
// from the first order of a frame's batch to the block that applies it.
struct OrderWait {
    f32 last  = 0.0f;
    f32 worst = 0.0f; // since the previous read
    u64 count = 0;    // batches measured since the start
};

// Where the orders go when the mixer runs in another program (the browser's
// audio worklet, C20 T6): the host posts them, the clips and reads back the
// voices that ended. Plain functions, so that the audio module needs no
// browser code.
struct RemoteMixer {
    void* user = nullptr;
    // A batch of orders, in order; false to keep it for later.
    bool (*send)(void* user, std::span<const Order> orders) noexcept = nullptr;
    // A clip, before the batch whose SetClip order names it.
    void (*clip)(void* user, SoundId sound, const Clip& clip) noexcept = nullptr;
    // The handles that ended since the last call, at most `out.size()`;
    // returns how many.
    usize (*ended)(void* user, std::span<VoiceId> out) noexcept = nullptr;
    // The wait of the orders, measured over there.
    OrderWait (*wait)(void* user) noexcept = nullptr;
};

// The mixer on its own thread (C20 T6, decision 4): the game gives its
// orders on its side, they go through a lock-free queue, and the audio
// device's thread applies them and mixes, block by block, as the device
// asks (Output's callback). The sound no longer waits for the game's
// frames: its delay is a device block or two, and a slow frame never
// starves it.
//
// Game side (one thread, the main loop): the calls of Mixer that change
// what plays, then send() once a frame, which hands the frame's orders
// over together. Nothing reaches the audio side before send(). Orders that
// repeat the last value (the same bus gain, music control, voice volume)
// are not sent again: the audio side's ramps ignore them anyway, and a
// queue that nobody reads (a browser before its first touch) does not fill.
//
// Audio side (one thread, the device's callback; the same thread in a
// browser, or in tests): render() applies the orders that arrived, then
// mixes. Never allocates, locks nor waits.
//
// Shared between the two only through the queue and atomics: the game
// never reads the mixer. What it needs back, it gets by atomics: which of
// its voices ended (is_playing), and the wait of its orders.
//
// Voices: play() returns the game's own handle at once (the voice is given
// on the audio side later); is_playing() is true from play() until the
// audio side reports the voice ended (played out, stolen, refused).
//
// Full queue (the audio side stopped reading: device suspended, held): the
// orders wait on the game's side, whole batches in order, sent once there
// is room. Once kBatch - kReserve are waiting, a new order replaces the one
// waiting for the same target, where only the last counts (a voice's
// volume, a bus gain, a stop…): the old one goes, the new one is put last.
// One with nothing to replace is dropped and counted (dropped()), unless
// its loss would leave a sound playing for ever (a stop: the game sends it
// once and forgets the voice): those have the last kReserve places, room
// for a stop of every handle. Clips are never dropped.
class LiveMixer {
public:
    static constexpr usize kQueue   = 512;               // orders between the threads
    static constexpr usize kBatch   = 384;               // orders waiting on the game's side
    static constexpr usize kReserve = kVoiceHandles + 3; // Stop of each handle, StopAll,
                                                         // ResetClock, MusicLaw

    explicit LiveMixer(const MixerConfig& config = {});

    LiveMixer(const LiveMixer&)            = delete;
    LiveMixer& operator=(const LiveMixer&) = delete;
    LiveMixer(LiveMixer&&)                 = delete;
    LiveMixer& operator=(LiveMixer&&)      = delete;
    ~LiveMixer()                           = default;

    // --- Game side -------------------------------------------------------

    // As Mixer's. A slot is written once.
    // Game thread: retry until true. The callback only moves the retired
    // samples back into their mailbox. Their storage is freed here.
    bool               clear_clip(SoundId sound) noexcept;
    void               set_clip(SoundId sound, Clip clip);
    [[nodiscard]] bool has_clip(SoundId sound) const noexcept;
    [[nodiscard]] u32  clip_frames(SoundId sound) const noexcept;

    // An invalid id without a clip, or when every handle is taken (counted
    // in dropped()).
    VoiceId            play(SoundId sound, const PlayParams& params = {}) noexcept;
    void               stop(VoiceId id, Seconds fade = kDeclick) noexcept;
    void               stop_all(Seconds fade = kDeclick) noexcept;
    void               set_volume(VoiceId id, f32 volume, Seconds ramp = kDeclick) noexcept;
    void               set_pan(VoiceId id, f32 pan) noexcept;
    void               set_pitch(VoiceId id, f32 pitch) noexcept;
    [[nodiscard]] bool is_playing(VoiceId id) const noexcept;

    void set_bus_gain(Bus bus, f32 gain, Seconds ramp = kDeclick) noexcept;
    void set_master_gain(f32 gain, Seconds ramp = kDeclick) noexcept;

    void set_music_track(usize track, SoundId sound) noexcept;
    void set_music_control(usize control, f32 target, Seconds ramp) noexcept;
    // A function of this program: with a RemoteMixer, the other program
    // uses its own copy of the game's law (C20 T6).
    void set_music_law(MusicLaw law) noexcept;
    void reset_music_clock() noexcept;
    void set_paused(bool paused) noexcept;

    // Hands the orders given since the last call to the audio side, all
    // together. Once a frame, after the game's sound.
    void send() noexcept;

    // Orders lost: no handle left for a play, or too many waiting (never a
    // stop).
    [[nodiscard]] u64 dropped() const noexcept { return dropped_; }
    // Orders given and not yet handed over (the audio side is not reading).
    [[nodiscard]] usize waiting() const noexcept { return batch_count_; }
    // The wait of the orders (OrderWait); resets `worst`.
    [[nodiscard]] OrderWait take_wait() noexcept;

    // From now on, the orders go to `remote` instead of render() (the
    // browser's audio worklet). Before any order is sent; once.
    void               use_remote(const RemoteMixer& remote) noexcept;
    [[nodiscard]] bool is_remote() const noexcept { return remote_.send != nullptr; }

    [[nodiscard]] u32 output_rate() const noexcept { return output_rate_; }

    // --- Audio side --------------------------------------------------------

    // Applies the orders that arrived, then mixes `out.size() / 2` stereo
    // frames.
    void render(std::span<f32> out) noexcept;
    // Applies the orders that arrived, mixes nothing (the output held:
    // nothing plays, nothing moves, the orders do not pile up).
    void receive() noexcept;

    // The mixer itself: on the audio side only (tests: the same thread).
    [[nodiscard]] const Mixer& mixer() const noexcept { return back_.mixer(); }
    [[nodiscard]] Mixer&       mixer() noexcept { return back_.mixer(); }

private:
    struct Sent {
        f32 volume = -1.0f; // the last of each, to skip repeats (< 0: none yet)
        f32 pan    = 2.0f;
        f32 pitch  = -1.0f;
    };

    bool               post(const Order& order) noexcept; // false: dropped
    bool               replace(const Order& order) noexcept;
    bool               send_clips() noexcept;
    void               report_ended(std::span<const VoiceId> ended) noexcept;
    void               poll_remote() noexcept;
    [[nodiscard]] bool owns(VoiceId id) const noexcept;

    // Game side.
    u32              output_rate_;
    std::vector<u32> clip_frames_; // 0: no clip
    enum class Transfer : u8 { Pending, Sent, Retiring };
    std::vector<Transfer>             clip_sent_;
    usize                             clips_to_send_ = 0;
    std::array<u16, kVoiceHandles>    generation_{}; // of each handle's last play
    std::array<bool, kVoiceHandles>   busy_{};
    std::array<Sent, kVoiceHandles>   sent_{};
    u16                               next_handle_ = 0;
    std::array<f32, kBusCount>        bus_target_{};
    std::array<f32, kMusicControls>   control_target_{};
    std::array<SoundId, kMusicTracks> track_{};
    f32                               master_target_ = 1.0f;
    bool                              paused_        = false;
    std::array<Order, kBatch>         batch_{};
    usize                             batch_count_ = 0;
    f64                               batch_time_  = 0.0;
    u64                               dropped_     = 0;
    RemoteMixer                       remote_;
    OrderWait                         remote_wait_;

    // Shared. The clips: written by the game before its SetClip order,
    // moved out by the audio side after it. ClearClip returns ownership
    // to the game via the release/acquire handshake on retired_.
    std::vector<Clip>                           clips_;
    std::vector<std::atomic<bool>>              retired_;
    SpscQueue<Order, kQueue>                    queue_;
    std::array<std::atomic<u16>, kVoiceHandles> ended_{}; // the generation that ended
    std::atomic<f32>                            wait_last_{0.0f};
    std::atomic<f32>                            wait_worst_{0.0f};
    std::atomic<u64>                            wait_count_{0};

    // Audio side.
    MixerBack back_;
};

} // namespace g2t::audio

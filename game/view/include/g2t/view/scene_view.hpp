#pragma once

#include <g2t/anim/interpolate.hpp>
#include <g2t/assets/library.hpp>
#include <g2t/core/asset_id.hpp>
#include <g2t/core/math/rect.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/gfx/device.hpp>
#include <g2t/gfx/draw_list.hpp>
#include <g2t/gfx/mesh.hpp>
#include <g2t/gfx/scene_renderer.hpp>
#include <g2t/sim/lanes.hpp>
#include <g2t/sim/simulation.hpp>
#include <g2t/view/model_cache.hpp>
#include <g2t/view/plane_attitude.hpp>
#include <g2t/view/render_stats.hpp>
#include <g2t/view/runner_camera.hpp>

#include <optional>

namespace g2t::view {

struct FrameContext {
    f32     aspect     = 1.0f;      // width / height of the screen
    Rect    safe       = kUnitRect; // platform::safe_rect()
    Seconds frame_time = 0.0;       // of the last frame, for the statistics
    Seconds now        = 0.0;       // platform clock: smoothing, statistics
    // How far the crash has played out (C06), 0 to 1, blended; 1 once the
    // game is over. Nullopt while the plane flies.
    std::optional<f32> crash;
};

// The plane's model.
inline constexpr AssetId kPlaneModel = asset_id("plane.airliner");

// The crash (C06, provisional until C18's effects): the plane dives nose
// down, rolls and sinks towards the floor, then stops.
struct CrashSettings {
    f32 pitch    = radians(-40.0f); // nose down
    f32 bank     = radians(30.0f);
    f32 max_sink = 12.0f; // m, at most, never below the floor
};

// The 3D world as the player sees it (C01). The plane flies where the
// simulation says, leaning into its moves (PlaneAttitude), jolted by its
// bumps and diving in a crash (C06), followed by the runner's camera (C05),
// through the provisional demo scenery (C01, decision 9: a repeating
// street), lit, fogged into the sky. A simulation that starts again (a new
// game: its play time goes back) starts the animations again.
//
// Owns everything the world needs on the GPU (meshes, draw list, renderer).
// Per frame: update() before the pass, render() inside it.
class SceneView {
public:
    static constexpr u32 kMaxMeshes    = 256;
    static constexpr u32 kMaxInstances = 4096;

    // `lanes`: the grid the ground is drawn for.
    SceneView(const gfx::Device& device, const sim::Lanes& lanes);

    // Uploads the models that arrived.
    void update(const assets::Library& library);

    // The colour the frame is cleared to (the sky covers it).
    [[nodiscard]] gfx::Color clear_color() const noexcept { return frame_.sky.horizon; }

    // `blend` mixes the simulation's previous and current states.
    void render(const sim::Simulation& simulation, anim::StateBlend blend,
                const FrameContext& context) noexcept;

private:
    void add(ModelRef model, Vec3d position, Quat rotation, Vec3d eye) noexcept;

    ClipDepth          clip_depth_;
    gfx::MeshStore     meshes_;
    StoreUploader      uploader_;
    ModelCache         models_;
    gfx::DrawList      list_;
    gfx::SceneRenderer renderer_;
    RenderStatsLog     stats_;
    gfx::FrameParams   frame_;
    ModelRef           ground_;

    PlaneAttitude          attitude_;
    RunnerCamera           camera_;
    std::optional<Seconds> last_play_time_; // the animations' clock
    std::optional<u32>     edge_bumps_;     // seen so far: a new one shakes the camera
    std::optional<u32>     side_bumps_;     // the same against obstacles (C06)
    CrashSettings          crash_settings_;
    ModelRef               ramp_; // the test ramp (C05, provisional)
};

} // namespace g2t::view

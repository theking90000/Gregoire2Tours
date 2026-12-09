#pragma once

#include <g2t/anim/interpolate.hpp>
#include <g2t/core/math/mat4.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/core/math/vec3d.hpp>
#include <g2t/core/types.hpp>
#include <g2t/gfx/line_list.hpp>
#include <g2t/sim/simulation.hpp>
#include <g2t/view/debug_overlay.hpp>
#include <g2t/view/runner_camera.hpp>
#include <g2t/world/world.hpp>

#include <array>
#include <optional>
#include <span>
#include <string_view>

namespace g2t::view {

// The debug drawings that are on (C19): keys C, L, T with --debug, or
// `--draw=collision,lanes,segments`.
struct DebugLayers {
    bool collision = false; // the plane's and the obstacles' collision boxes
    bool lanes     = false; // the grid: lane edges, the riding height over the ground
    bool segments  = false; // where each segment starts, its name and difficulty

    [[nodiscard]] bool any() const noexcept { return collision || lanes || segments; }
};

// `collision,lanes,segments` (any of them, in any order, comma-separated):
// nullopt with an unknown name.
[[nodiscard]] std::optional<DebugLayers> parse_debug_layers(std::string_view names) noexcept;

// The colours of the debug drawings (sRGB, 0xRRGGBB).
namespace debug_colors {
inline constexpr u32 kPlane         = 0x40E0FF; // the plane's box
inline constexpr u32 kObstacle      = 0xFF4040; // an obstacle's boxes
inline constexpr u32 kLaneEdge      = 0x4080FF; // the lanes' edges, on the floor
inline constexpr u32 kRiding        = 0x80FF80; // the riding height over the ground
inline constexpr u32 kMetres        = 0x4080FF; // a mark every 100 m
inline constexpr u32 kSegmentStart  = 0xFFD040; // where a segment's rows start
inline constexpr u32 kJunctionStart = 0xA0A0A0; // where a block (its junction) starts
} // namespace debug_colors

// What the debug drawings show this frame (C19), built on the CPU from the
// simulation and the world, as the scene draws them: the same interpolated
// plane and obstacles, the same shapes as the collisions (ShapeTable), the
// same camera. Lines go to a gfx::LineList (drawn by gfx::LineRenderer),
// labels to the DebugOverlay (they point into the DebugScene: not
// copyable). Nothing is allocated per frame.
//
//     debug.build(layers, game.simulation(), blend, world, scene.camera_rig(), clip_depth);
//     line_renderer.draw(scene.camera_rig().camera, debug.lines());
//     overlay.draw(..., debug.labels());
class DebugScene {
public:
    static constexpr u32   kMaxLines  = 8192;
    static constexpr usize kMaxLabels = 16;

    // How far the drawings reach, in metres from the plane.
    static constexpr f64 kBehind         = 60.0;
    static constexpr f64 kCollisionAhead = 900.0;
    static constexpr f64 kLanesAhead     = 600.0;
    static constexpr f64 kSegmentsAhead  = 1400.0;
    // The riding height is drawn from the ground sampled this often.
    static constexpr f64 kRidingStep = 5.0;

    DebugScene() : lines_(kMaxLines) {}
    DebugScene(const DebugScene&)            = delete;
    DebugScene& operator=(const DebugScene&) = delete;
    DebugScene(DebugScene&&)                 = delete;
    DebugScene& operator=(DebugScene&&)      = delete;
    ~DebugScene()                            = default;

    // Builds this frame's lines and labels for `layers`. `rig`: the camera
    // the scene was drawn with (SceneView::camera_rig()).
    void build(const DebugLayers& layers, const sim::Simulation& simulation, anim::StateBlend blend,
               const world::World& world, const CameraRig& rig, ClipDepth depth) noexcept;

    [[nodiscard]] const gfx::LineList&        lines() const noexcept { return lines_; }
    [[nodiscard]] std::span<const ScreenText> labels() const noexcept {
        return std::span(labels_).first(label_count_);
    }

private:
    void collision(const sim::Simulation& simulation, anim::StateBlend blend, Vec3d plane,
                   Vec3d eye) noexcept;
    void lanes(const world::World& world, const sim::Lanes& lanes, f64 plane_z, Vec3d eye) noexcept;
    void segments(const world::World& world, const sim::Lanes& lanes, f64 plane_z, Vec3d eye,
                  const Mat4& view_projection) noexcept;

    gfx::LineList                      lines_;
    std::array<TextLine, kMaxLabels>   texts_{};
    std::array<ScreenText, kMaxLabels> labels_{}; // their text in texts_
    usize                              label_count_ = 0;
};

} // namespace g2t::view

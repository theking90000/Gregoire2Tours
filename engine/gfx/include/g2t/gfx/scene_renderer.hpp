#pragma once

#include <g2t/core/math/vec.hpp>
#include <g2t/core/types.hpp>
#include <g2t/gfx/camera.hpp>
#include <g2t/gfx/color.hpp>
#include <g2t/gfx/draw_list.hpp>
#include <g2t/gfx/mesh.hpp>
#include <g2t/gfx/resource.hpp>

#include <span>

namespace g2t::gfx {

class Device;

// The light of the scene (C01, decision 11): plain data, one block in the
// shader. Biomes (C16) will blend two of these; shadows, rim light and tone
// mapping will add fields, not change the existing ones. All linear.
struct Lighting {
    Vec3  sun_direction = normalize(Vec3{0.4f, 0.8f, -0.45f}); // towards the sun
    Color sun{1.0f, 0.95f, 0.85f};                             // colour × intensity
    Color sky_ambient{0.55f, 0.62f, 0.75f};                    // on faces looking up
    Color ground_ambient{0.32f, 0.30f, 0.28f};                 // on faces looking down
    f32   exposure = 1.0f;
    // The tone curve (C16 T5): straight up to `tone_shoulder`, then bending
    // towards white (1: a plain clip, the look before C16).
    f32 tone_shoulder = 1.0f;
    // The rim light (C16 T5): faces seen edge-on glow in `rim` (colour ×
    // intensity), sharper with `rim_sharpness`; fully on the meshes the
    // draw marks as emphasized (the plane, the obstacles), `rim_scenery` of
    // it on the others.
    Color rim{0.0f, 0.0f, 0.0f};
    f32   rim_sharpness = 3.0f;
    f32   rim_scenery   = 0.0f;
    // How much the fogs spare the emphasized meshes (C16 T6), 0 to 0.9: the
    // height fog takes that much less, the distance fog comes later (and
    // still whole at its end).
    f32 emphasized_clearance = 0.0f;
};

// The sky: a gradient from the horizon to the zenith. The fog takes the
// colour of the sky behind each object, so the horizon has no seam.
struct Sky {
    Color horizon{0.62f, 0.76f, 0.90f};
    Color zenith{0.25f, 0.45f, 0.78f};
    f32   gradient = 0.6f; // exponent: lower keeps the pale band thinner
    // The sun in the sky (C16 T3), towards Lighting::sun_direction: a disc
    // (`sun_radius` radians; 0: none) and a glow around it, over the sky and
    // the fog, down to a third at `halo_spread` radians.
    Color sun_disc{0.0f, 0.0f, 0.0f};
    f32   sun_radius = 0.0f;
    Color halo{0.0f, 0.0f, 0.0f};
    f32   halo_spread = 0.2f;
};

// Height fog (C07, decision 14): thicker and thicker downwards, from `top`
// to `bottom`, where it is `amount` (1: opaque); in its own colour, which
// the sky shows below the horizon as a sea of mist at `bottom` (C16 T3). Heights relative to the
// camera, like everything the GPU sees (the view subtracts the eye's height). An amount of 0 turns
// it off.
// The sky's gradient `up` (the sine of the elevation, 0 at the horizon)
// above the horizon, as the sky shader draws it (without the sun's glow).
[[nodiscard]] Color sky_gradient(const Sky& sky, f32 up) noexcept;

struct HeightFog {
    f32   top    = 0.0f;
    f32   bottom = -1.0f; // below top: also the level of the sea of mist under the world
    f32   amount = 0.0f;
    Color color{0.62f, 0.76f, 0.90f}; // the mist's (C16 T3), seen below the horizon
};

// Distance fog, in metres from the camera. Total at `end`, which is also
// where the camera's far plane should be (nothing visible gets cut). And
// the height fog under it.
struct Fog {
    f32       start = 300.0f;
    f32       end   = 1200.0f;
    HeightFog height;
};

// The sun's shadows (C16 T4). With a map (SceneRenderer's `shadow_size`
// above 0): the meshes are drawn from the sun, `view_projection` taking
// camera-relative positions to the sun's clip space (an orthographic box
// around where the player looks), and a face takes `strength` of the sun
// away where something stands between it and the sun. Without a map, the
// fallback: a soft round shadow cast by a sphere (`blob_centre`,
// camera-relative, `blob_radius` metres; 0: none), the plane's.
struct Shadow {
    Mat4 view_projection = Mat4::identity();
    f32  strength        = 0.0f; // 0: no shadow at all
    f32  bias            = 0.4f; // metres, along the sun's rays: no self-shadowing
    f32  depth_range     = 1.0f; // metres, the box's near to far
    Vec3 blob_centre{};
    f32  blob_radius = 0.0f;
    // Soft contact on a floor in shade, where the sun map cannot
    // distinguish a foot from its surroundings. Camera-relative metres.
    Vec3 contact_centre{};
    f32  contact_radius = 0.0f;
};

// An energy bubble (C25: the shield): a sphere whose edge glows and whose
// centre stays clear, rippling, drawn over the scene after the sky in one
// call, blended (premultiplied, partly additive), casting no shadow, in no
// fog. A radius of 0: none.
struct Bubble {
    Vec3  centre{}; // camera-relative
    f32   radius = 0.0f;
    Color color{0.4f, 0.75f, 1.0f}; // the edge's glow, linear
    f32   opacity   = 1.0f;
    f32   time      = 0.0f;  // s, moves its ripples
    f32   sharpness = 2.5f;  // how thin the edge's glow is (an exponent)
    f32   ripple    = 0.5f;  // how much the ripples and the shimmer move it
    f32   core      = 0.08f; // the centre's faint glow, a share of the edge's
};

// A band of local ground colour, applied before lighting. Only the
// selected meshes take it, even where other objects touch the floor.
struct SurfaceBand {
    std::span<const bool> meshes;
    Vec3                  centre{}; // camera-relative
    f32                   reach = 0.0f;
    Color                 color;
    f32                   fringe = 0.0f; // lighter, irregular edge
    Vec2                  normal{0, 1};  // unit normal to the shore in the horizontal plane
};

struct FrameParams {
    Camera   camera;
    Lighting lighting;
    Sky      sky;
    Fog      fog;
    Shadow   shadow;
    // The world bends down ahead (C16 T5, T7, decision 4), for the view
    // only (0: flat); the draw list must cull with the same bend.
    Bend        bend;
    Bubble      bubble;
    SurfaceBand surface;
};

// What the GPU was asked to do in the last draw().
struct RenderCounters {
    u32 draw_calls = 0;
    u32 instances  = 0;
    u64 triangles  = 0;
};

// Draws a frame of the 3D world: the draw list's batches with the lit
// shader (one instanced call per mesh), then the sky behind them, then a
// bubble if any (FrameParams::bubble); before
// that, in a pass of its own, the shadow casters from the sun (C16 T4).
// Owns its shaders, pipelines, the shadow map and the per-frame instance
// buffers (fixed capacity: the draw lists').
class SceneRenderer {
public:
    // `shadow_size`: the shadow map's width and height in texels (0: no
    // map; Shadow's fallback still works).
    SceneRenderer(const Device& device, u32 max_instances, u32 shadow_size);

    // Outside any pass, before Device::begin_frame: the casters' depth from
    // the sun, into the shadow map. Nothing without a map or a shadow.
    void draw_shadows(const FrameParams& frame, const DrawList& casters,
                      const MeshStore& meshes) noexcept;

    // Between Device::begin_frame and end_frame. Uploads every instance in
    // one write, then draws. `emphasized[mesh]` true: that mesh takes the
    // full rim light (shorter than the meshes: false). `glow[mesh]`: the
    // share of its colour it gives off, unlit (C11 T5: the coins' gold;
    // shorter than the meshes: none).
    void draw(const FrameParams& frame, const DrawList& list, const MeshStore& meshes,
              std::span<const bool> emphasized = {}, std::span<const f32> glow = {}) noexcept;

    // A new shadow map of `size` texels (0: none), between frames: the
    // quality profile dropped (C20 T3). The old map is released.
    void resize_shadows(u32 size);

    [[nodiscard]] u32                   shadow_size() const noexcept { return shadow_size_; }
    [[nodiscard]] const RenderCounters& counters() const noexcept { return counters_; }
    // The shadow pass's (zero without it).
    [[nodiscard]] const RenderCounters& shadow_counters() const noexcept {
        return shadow_counters_;
    }

private:
    void make_shadow_map(u32 size);

    ClipDepth      clip_depth_;
    bool           origin_top_left_;
    u32            max_instances_;
    u32            shadow_size_;
    bool           shadow_drawn_ = false; // this frame
    Shader         lit_shader_;
    Pipeline       lit_pipeline_;
    Shader         sky_shader_;
    Pipeline       sky_pipeline_;
    Shader         bubble_shader_;
    Pipeline       bubble_pipeline_;
    Shader         shadow_shader_;
    Pipeline       shadow_pipeline_;
    Texture        shadow_map_;
    View           shadow_target_;  // the map as the shadow pass's depth attachment
    View           shadow_texture_; // the map as the lit shader reads it
    Sampler        shadow_sampler_;
    Buffer         instances_;
    Buffer         shadow_instances_;
    RenderCounters counters_;
    RenderCounters shadow_counters_;
};

} // namespace g2t::gfx

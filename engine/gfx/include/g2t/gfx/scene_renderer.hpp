#pragma once

#include <g2t/core/math/vec.hpp>
#include <g2t/core/types.hpp>
#include <g2t/gfx/camera.hpp>
#include <g2t/gfx/color.hpp>
#include <g2t/gfx/draw_list.hpp>
#include <g2t/gfx/mesh.hpp>
#include <g2t/gfx/resource.hpp>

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

struct FrameParams {
    Camera   camera;
    Lighting lighting;
    Sky      sky;
    Fog      fog;
};

// What the GPU was asked to do in the last draw().
struct RenderCounters {
    u32 draw_calls = 0;
    u32 instances  = 0;
    u64 triangles  = 0;
};

// Draws a frame of the 3D world: the draw list's batches with the lit
// shader (one instanced call per mesh), then the sky behind them. Owns its
// shaders, pipelines and the per-frame instance buffer (fixed capacity:
// the draw list's).
class SceneRenderer {
public:
    SceneRenderer(const Device& device, u32 max_instances);

    // Between Device::begin_frame and end_frame. Uploads every instance in
    // one write, then draws.
    void draw(const FrameParams& frame, const DrawList& list, const MeshStore& meshes) noexcept;

    [[nodiscard]] const RenderCounters& counters() const noexcept { return counters_; }

private:
    ClipDepth      clip_depth_;
    u32            max_instances_;
    Shader         lit_shader_;
    Pipeline       lit_pipeline_;
    Shader         sky_shader_;
    Pipeline       sky_pipeline_;
    Buffer         instances_;
    RenderCounters counters_;
};

} // namespace g2t::gfx

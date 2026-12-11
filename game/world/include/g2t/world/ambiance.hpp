#pragma once

#include <g2t/core/math/vec.hpp>
#include <g2t/core/types.hpp>
#include <g2t/world/segment.hpp>

#include <expected>
#include <string>
#include <string_view>

namespace g2t::world {

// The look of a biome (C16): its light, its sky and its fogs, in data, one
// file per biome (assets/world/biomes/cimes.json), read once at startup.
// Plain values: the view turns them into the renderer's (gfx::Lighting,
// gfx::Sky, gfx::Fog). Colours stay as the file writes them, sRGB codes
// (0xRRGGBB, what a colour picker shows): the view decodes them to linear,
// where light adds up (the world module knows nothing of the GPU).
//
//     auto ambiance = world::read_ambiance(json, "biomes/cimes.json");
//     if (!ambiance) log::error("{}", ambiance.error().message);
//     scene.set_ambiance(*ambiance);

// A light: a colour (its hue, sRGB) times an intensity (can pass 1).
struct AmbianceLight {
    u32 color     = 0xFFFFFF;
    f32 intensity = 1.0f;
};

struct Ambiance {
    std::string biome; // the biome it dresses: "cimes"

    // The light (gfx::Lighting).
    Vec3          sun_direction = {0.0f, 1.0f, 0.0f}; // towards the sun, unit length
    AmbianceLight sun;
    AmbianceLight sky_ambient;    // on faces looking up
    AmbianceLight ground_ambient; // on faces looking down
    f32           exposure = 1.0f;

    // The sky (gfx::Sky): a gradient from the horizon to the zenith.
    u32 horizon  = 0xFFFFFF;
    u32 zenith   = 0xFFFFFF;
    f32 gradient = 1.0f;
    // The sun in the sky (C16 T3), towards `sun_direction`: a disc of
    // `sun_size` degrees (radius; 0: none) and a glow around it that falls
    // to a third at `halo_spread` degrees, over the sky and the fog.
    AmbianceLight sun_disc{.color = 0xFFFFFF, .intensity = 0.0f};
    f32           sun_size = 0.0f;
    AmbianceLight halo{.color = 0xFFFFFF, .intensity = 0.0f};
    f32           halo_spread = 10.0f;

    // The distance fog (gfx::Fog), metres from the camera: total at
    // `fog_end`, which is also how far the world is drawn.
    f32 fog_start = 300.0f;
    f32 fog_end   = 1200.0f;

    // The height fog (gfx::HeightFog, C07): from `height_fog_top` (metres,
    // the flight floor at 0) thicker downwards, `height_fog_amount` (1:
    // opaque) at `height_fog_above_cut` metres above the towers' cut (the
    // world's Heights::cut). An amount of 0 turns it off.
    f32 height_fog_top       = -30.0f;
    f32 height_fog_above_cut = 30.0f;
    f32 height_fog_amount    = 1.0f;
    // Its colour, the sea of mist's (C16 T3): seen below the horizon,
    // between the towers.
    u32 mist = 0xFFFFFF;

    // The sun's shadows (C16 T4): how much of the sun's light a shadow
    // takes away (0: none, 1: all of it, only the ambient light is left).
    f32 shadow_strength = 0.0f;

    // How much the fogs spare the plane and the obstacles (C16 T6, 0 to
    // 0.9): they read first, even far away in a thick mist.
    f32 fog_obstacles = 0.0f;

    // The rim light (C16 T5): faces seen edge-on glow in `rim` (colour ×
    // intensity), sharper with `rim_sharpness`; fully on the plane and the
    // obstacles, `rim_scenery` of it on the rest.
    AmbianceLight rim{.color = 0xFFFFFF, .intensity = 0.0f};
    f32           rim_sharpness = 3.0f;
    f32           rim_scenery   = 0.0f;
    // The tone curve (C16 T5): straight up to `tone_shoulder`, then bending
    // towards white (1: a plain clip).
    f32 tone_shoulder = 1.0f;
    // The world's curvature (C16 T5, decision 4): metres it bends down
    // 1000 m ahead of the camera, for the view only (0: flat).
    f32 curvature = 0.0f;
    // Where it starts (C16 T7, the user at pause 2): straight up to
    // `curvature_start` metres ahead of the plane, `curvature` metres down
    // 1000 m past it.
    f32 curvature_start = 0.0f;
};

// Reads a biome's ambiance file. Everything is checked (keys, ranges,
// colours written "#RRGGBB"); on an error the message says where:
// `biomes/cimes.json: light.sun: color: "#FFF" is not a colour (#RRGGBB)`.
[[nodiscard]] std::expected<Ambiance, Error> read_ambiance(std::string_view json,
                                                           std::string_view source);

} // namespace g2t::world

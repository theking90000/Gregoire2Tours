#pragma once

#include <g2t/anim/ease.hpp>
#include <g2t/core/math/rect.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/core/math/vec3d.hpp>
#include <g2t/core/types.hpp>
#include <g2t/view/runner_camera.hpp>

#include <optional>

namespace g2t::view {

// The title screen's camera (C13 T4, decisions 5 and 16; the gallery's
// `presentationRig` and `setCamera`, tools/gallery/interface.js), and its
// glide to the race camera as the plane takes off. Upright and wide values
// are mixed by portrait_amount(), like the race camera's.
struct TitleCameraSettings {
    // A three-quarter view from the front: `angle` degrees about the
    // vertical (0 in front of the plane, 180 behind it, positive on its
    // left), swinging `swing` degrees either side over `swing_period`.
    f32     angle        = 35.0f;
    f32     swing        = 18.0f;
    Seconds swing_period = 40.0;
    // How far from the plane's centre along the ground, how high over it
    // (metres), and where it looks (metres from the plane's centre).
    f32  landscape_distance = 78.0f;
    f32  portrait_distance  = 92.0f;
    f32  landscape_up       = 9.0f;
    f32  portrait_up        = 10.0f;
    Vec3 look{0.0f, 2.0f, -4.0f};
    f32  landscape_fov_y = 50.0f; // degrees
    f32  portrait_fov_y  = 64.0f;
    // The picture shifted right by this share of its width: on a wide
    // screen the plane stands right of the menu's column.
    f32 landscape_shift = 0.2f;
    f32 portrait_shift  = 0.0f;

    // The glide to the race camera, from the take-off's start (the tap):
    // one curve that turns around the plane (angle, distance, height, lens
    // mixed), its aim leaving the plane only at the end (the blend to the
    // power `aim_power`) while its tilt goes from the presentation's to the
    // race camera's at an even pace (no plunging view on the way). It ends a little after the speed
    // peak (0.35 s), about a third up the climb, on the race camera that follows the climb
    // (decision 16, revised in T4 for the take-off of 1.2 s).
    Seconds    glide      = 0.5;
    anim::Ease glide_ease = anim::Ease::SineInOut;
    f32        aim_power  = 4.0f;
    // The race camera's aim, as a point this far ahead of the plane on its
    // line of sight (metres): the aim glides towards it.
    f32 race_aim_ahead = 160.0f;
};

// Which camera the scene is seen through (C13 T4), as the app tells the
// view from the screens.
enum class CameraShot : u8 {
    Race,      // the race camera (C05), the take-off's included
    Title,     // the presentation: the game waits under the title
    Departure, // a game started from the title: the glide along the take-off
    Hangar,    // the shop (C15): a glide to the plane parked in the hangar
};

// The shop's camera (C15, decision 7; the gallery's framing `right` and
// sway `sway`, validated on 2026-12-16: SHOTS, SWAYS and hangarRig in
// tools/gallery/interface.js). The plane is parked in the hangar's door
// (world::Hangar), tail first, `inside` metres under the roof, its nose
// out towards the runway (heading -x). The camera stands `angle` degrees
// round it from its nose (as the title's angle; the hangar on the
// picture's right: nose, flank and fin in sight), swaying `sway` degrees
// either side over `sway_period`. Upright and wide values mixed by
// portrait_amount().
struct HangarCameraSettings {
    f32     inside             = 12.0f; // m under the roof (the tail's)
    f32     plane_length       = 48.0f; // plane.airliner's (models.mjs)
    f32     angle              = 38.0f;
    f32     sway               = 4.0f;
    Seconds sway_period        = 14.0;
    f32     portrait_distance  = 80.0f;
    f32     landscape_distance = 64.0f;
    f32     portrait_up        = 5.0f;
    f32     landscape_up       = 4.0f;
    // Where it aims, from the plane's centre (world metres): `ahead`
    // towards the door (+x), `lift` up.
    f32 ahead           = 2.0f;
    f32 lift            = 2.0f;
    f32 landscape_fov_y = 50.0f; // degrees
    f32 portrait_fov_y  = 64.0f;
    // On a wide screen, the plane right of the shop's column.
    f32 landscape_shift = 0.2f;
    f32 portrait_shift  = 0.0f;
    // Framed in the shop's room (C33 T5, HangarFrame): the craft's
    // bounding sphere seen this wide and this tall (× its radius, from the
    // side the camera stands: the crafts are flat, and their wings swept
    // or short where the sphere's box has corners), filling `fill` of the
    // room; the camera between these distances, its lens widened past the
    // furthest (the hangar's clearing), never past `max_fov_y` degrees.
    f32 frame_width  = 0.8f;
    f32 frame_height = 0.5f;
    f32 fill         = 0.94f;
    f32 min_distance = 45.0f;
    f32 max_distance = 115.0f;
    f32 max_fov_y    = 80.0f;
    // From a craft to another, the framing eases at this rate (1/s).
    f32 frame_rate = 8.0f;

    // The glide between the title's camera and this one, both ways (asked
    // by the user on 2026-12-16 in place of T5's cut): `glide` seconds,
    // speeding up then braking, rising `arc` metres at its middle (an arc
    // from the runway's summit to the hangar's, over the gap between them).
    Seconds    glide      = 1.2;
    anim::Ease glide_ease = anim::Ease::SineInOut;
    f32        arc        = 14.0f;
};

// Where the glide between the title and the hangar is: `progress` 0 (the
// title's camera) to 1 (the hangar's), at an even pace towards the screen
// up; turned back half-way, it goes back from there (no jump).
class HangarGlide {
public:
    // `dt` seconds of real time; `towards`: the shop is up.
    void update(bool towards, f32 dt, const HangarCameraSettings& settings = {}) noexcept;
    // At the title's camera at once (a game under way).
    void reset() noexcept { progress_ = 0.0f; }

    [[nodiscard]] f32 progress() const noexcept { return progress_; }
    // The share of the way, eased (HangarCameraSettings::glide_ease).
    [[nodiscard]] f32 share(const HangarCameraSettings& settings = {}) const noexcept;

private:
    f32 progress_ = 0.0f;
};

// A camera described around the plane: seen from `angle` radians about the
// vertical (0 in front), `distance` metres away along the ground, `up`
// metres over its centre, aiming at `look` (from its centre); its lens.
struct Orbit {
    f32  angle    = 0.0f;
    f32  distance = 0.0f;
    f32  up       = 0.0f;
    Vec3 look{};
    f32  fov_y = 0.0f; // radians
    Vec2 lens_shift{};
};

// The presentation `time` seconds on (the swing's clock), on a screen
// `aspect` wide whose visible part is `safe` (normalized, y down).
[[nodiscard]] Orbit presentation_orbit(Seconds time, f32 aspect, const Rect& safe,
                                       const TitleCameraSettings& settings = {}) noexcept;

// Where the shop shows the parked craft (C33 T5): `room`, the part of the
// screen it fills, whole (normalized, y down: view::ShopLayout::plane_room);
// its bounding sphere, `radius` metres around `middle` (from the craft's
// centre, world axes).
struct HangarFrame {
    Rect room{};
    f32  radius = 0.0f;
    Vec3 middle{};
    f32  half_height = 0.0f; // upright models may be taller than half the radius
};

// The shop's camera `time` seconds on (its sway's clock) around the plane
// parked heading -x. `frame`: the craft fills the shop's room, whole, its
// sphere's middle at the room's centre; none: the C15 distances, the plane
// in the safe area's middle (shifted right on a wide screen).
[[nodiscard]] Orbit hangar_orbit(Seconds time, f32 aspect, const Rect& safe,
                                 const std::optional<HangarFrame>& frame,
                                 const HangarCameraSettings&       settings = {}) noexcept;

// The camera of `orbit` around the plane's centre `plane`, aiming straight
// at its look; `base`'s aspect, near and far planes.
[[nodiscard]] CameraRig orbit_camera(Vec3d plane, const Orbit& orbit,
                                     const CameraRig& base) noexcept;

// The camera `share` (0 to 1, eased) of the way from the title's camera
// `title`, aiming at `title_aim`, to the hangar's `hangar` aiming at
// `hangar_aim` (world points, each taken on its camera's line of sight):
// the eye on a line risen `arc` metres at its middle, the aim gliding from
// one to the other, the lens mixed. At 0 `title`, at 1 `hangar`.
[[nodiscard]] CameraRig glide_camera(const CameraRig& title, Vec3d title_aim,
                                     const CameraRig& hangar, Vec3d hangar_aim, f32 share,
                                     const HangarCameraSettings& settings = {}) noexcept;

// The race camera `race` seen as an orbit around the plane's centre
// `plane`; its angle in [0, 2π), about π behind the plane.
[[nodiscard]] Orbit orbit_of(const CameraRig& race, Vec3d plane,
                             const TitleCameraSettings& settings = {}) noexcept;

// How far the glide has gone `takeoff` seconds into the take-off: 0 (the
// presentation) to 1 (the race camera), eased.
[[nodiscard]] f32 title_glide(Seconds takeoff, const TitleCameraSettings& settings = {}) noexcept;

// The title's camera around the plane's centre `plane`: the presentation
// `time` seconds on, `glide` (0 to 1) of the way to the race camera `race`
// (whose aspect, near and far planes it keeps). At 1, `race` itself.
[[nodiscard]] CameraRig title_camera(Vec3d plane, Seconds time, f32 glide, const CameraRig& race,
                                     const Rect&                safe,
                                     const TitleCameraSettings& settings = {}) noexcept;

} // namespace g2t::view

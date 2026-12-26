#include <g2t/core/math/scalar.hpp>
#include <g2t/view/title_camera.hpp>

#include <algorithm>
#include <cmath>

namespace g2t::view {

Orbit presentation_orbit(Seconds time, f32 aspect, const Rect& safe,
                         const TitleCameraSettings& settings) noexcept {
    const f32  portrait = portrait_amount(aspect);
    const auto phase    = static_cast<f32>(std::fmod(time / settings.swing_period, 1.0));
    const f32  shift    = lerp(settings.landscape_shift, settings.portrait_shift, portrait);
    return {
        .angle    = radians(settings.angle + (settings.swing * std::sin(kTau * phase))),
        .distance = lerp(settings.landscape_distance, settings.portrait_distance, portrait),
        .up       = lerp(settings.landscape_up, settings.portrait_up, portrait),
        .look     = settings.look,
        .fov_y    = radians(lerp(settings.landscape_fov_y, settings.portrait_fov_y, portrait)),
        // Centred on the safe area like the race camera, then shifted.
        .lens_shift =
            {
                (2.0f * safe.center().x) - 1.0f + (2.0f * shift),
                1.0f - (2.0f * safe.center().y),
            },
    };
}

Orbit hangar_orbit(Seconds time, f32 aspect, const Rect& safe,
                   const std::optional<HangarFrame>& frame,
                   const HangarCameraSettings&       settings) noexcept {
    const f32  portrait = portrait_amount(aspect);
    const auto phase    = static_cast<f32>(std::fmod(time / settings.sway_period, 1.0));
    const f32  shift    = lerp(settings.landscape_shift, settings.portrait_shift, portrait);
    const f32  sway     = settings.sway * std::sin(kTau * phase);
    Orbit      orbit{
        // Heading -x: in front of its nose is -π/2 about the vertical.
        .angle    = (-0.5f * kPi) + radians(settings.angle + sway),
        .distance = lerp(settings.landscape_distance, settings.portrait_distance, portrait),
        .up       = lerp(settings.landscape_up, settings.portrait_up, portrait),
        .look     = {settings.ahead, settings.lift, 0.0f},
        .fov_y    = radians(lerp(settings.landscape_fov_y, settings.portrait_fov_y, portrait)),
        .lens_shift =
            {
                (2.0f * safe.center().x) - 1.0f + (2.0f * shift),
                1.0f - (2.0f * safe.center().y),
            },
    };
    if (!frame || frame->radius <= 0.0f || frame->room.size().x <= 0.0f ||
        frame->room.size().y <= 0.0f) {
        return orbit;
    }
    // The sphere's half-width and half-height over the room's (shares of
    // the screen's height, as the lens's tangent counts them): the
    // tangent times the distance it needs.
    const Rect& room = frame->room;
    const f32   wide = frame->radius * settings.frame_width / (room.size().x * aspect);
    const f32   tall =
        std::max(frame->radius * settings.frame_height, frame->half_height) / room.size().y;
    const f32 needed = std::max(wide, tall) / settings.fill;
    const f32 tan_y  = std::tan(0.5f * orbit.fov_y);
    orbit.distance   = clamp(needed / tan_y, settings.min_distance, settings.max_distance);
    orbit.fov_y = std::min(2.0f * std::atan(needed / orbit.distance), radians(settings.max_fov_y));
    orbit.look  = frame->middle;
    orbit.lens_shift = {(2.0f * room.center().x) - 1.0f, 1.0f - (2.0f * room.center().y)};
    return orbit;
}

CameraRig orbit_camera(Vec3d plane, const Orbit& orbit, const CameraRig& base) noexcept {
    const Vec3 eye{
        orbit.distance * std::sin(orbit.angle),
        orbit.up,
        orbit.distance * std::cos(orbit.angle),
    };
    CameraRig rig         = base;
    rig.eye               = plane + eye;
    rig.camera.forward    = normalize(orbit.look - eye);
    rig.camera.fov_y      = orbit.fov_y;
    rig.camera.lens_shift = orbit.lens_shift;
    return rig;
}

void HangarGlide::update(bool towards, f32 dt, const HangarCameraSettings& settings) noexcept {
    const f32 step = settings.glide > 0.0 ? dt / static_cast<f32>(settings.glide) : 1.0f;
    progress_      = saturate(progress_ + (towards ? step : -step));
}

f32 HangarGlide::share(const HangarCameraSettings& settings) const noexcept {
    return anim::ease(settings.glide_ease, progress_);
}

CameraRig glide_camera(const CameraRig& title, Vec3d title_aim, const CameraRig& hangar,
                       Vec3d hangar_aim, f32 share, const HangarCameraSettings& settings) noexcept {
    if (share <= 0.0f) {
        return title;
    }
    if (share >= 1.0f) {
        return hangar;
    }
    const auto t   = static_cast<f64>(share);
    Vec3d      eye = title.eye + ((hangar.eye - title.eye) * t);
    eye.y += static_cast<f64>(settings.arc * std::sin(kPi * share));
    // Each end's aim on its own line of sight (as far as the point given):
    // the turn starts and ends without a jump.
    const auto sighted = [](const CameraRig& rig, Vec3d point) {
        return rig.eye + (rig.camera.forward * length(relative_to(point, rig.eye)));
    };
    const Vec3d from = sighted(title, title_aim);
    const Vec3d aim  = from + ((sighted(hangar, hangar_aim) - from) * t);

    CameraRig rig         = title;
    rig.eye               = eye;
    rig.camera.forward    = normalize(relative_to(aim, eye));
    rig.camera.fov_y      = lerp(title.camera.fov_y, hangar.camera.fov_y, share);
    rig.camera.lens_shift = lerp(title.camera.lens_shift, hangar.camera.lens_shift, share);
    return rig;
}

Orbit orbit_of(const CameraRig& race, Vec3d plane, const TitleCameraSettings& settings) noexcept {
    const Vec3 offset  = relative_to(race.eye, plane);
    const Vec3 forward = race.camera.forward;
    // The aim: where the line of sight passes `race_aim_ahead` past the
    // plane (the race camera looks ahead along the lanes).
    const f32 along = forward.z > 1e-3f ? (settings.race_aim_ahead - offset.z) / forward.z
                                        : settings.race_aim_ahead;
    f32       angle = std::atan2(offset.x, offset.z);
    if (angle < 0.0f) {
        angle += kTau;
    }
    return {
        .angle      = angle,
        .distance   = std::hypot(offset.x, offset.z),
        .up         = offset.y,
        .look       = offset + (forward * along),
        .fov_y      = race.camera.fov_y,
        .lens_shift = race.camera.lens_shift,
    };
}

f32 title_glide(Seconds takeoff, const TitleCameraSettings& settings) noexcept {
    const f32 progress = settings.glide > 0.0 ? static_cast<f32>(takeoff / settings.glide) : 1.0f;
    return anim::ease(settings.glide_ease, progress);
}

CameraRig title_camera(Vec3d plane, Seconds time, f32 glide, const CameraRig& race,
                       const Rect& safe, const TitleCameraSettings& settings) noexcept {
    if (glide >= 1.0f) {
        return race;
    }
    const Orbit from = presentation_orbit(time, race.camera.aspect, safe, settings);
    const Orbit to   = orbit_of(race, plane, settings);
    const f32   t    = saturate(glide);

    // Around the plane, never through it (the T1 log: a straight glide
    // crosses it).
    const f32  angle    = lerp(from.angle, to.angle, t);
    const f32  distance = lerp(from.distance, to.distance, t);
    const Vec3 eye{distance * std::sin(angle), lerp(from.up, to.up, t), distance * std::cos(angle)};
    const Vec3 aim = lerp(from.look, to.look, std::pow(t, settings.aim_power));

    // Turned towards the aim, but tilted from the presentation's tilt to
    // the race camera's at an even pace: aiming at the plane from the
    // rising eye looked down far steeper than either (C13 T4: a plunging
    // view in the middle of the glide).
    const Vec3 toward = normalize(aim - eye);
    const Vec3 start{
        from.distance * std::sin(from.angle),
        from.up,
        from.distance * std::cos(from.angle),
    };
    const f32 tilt =
        lerp(std::asin(normalize(from.look - start).y), std::asin(race.camera.forward.y), t);
    const f32 turn = std::atan2(toward.x, toward.z);

    CameraRig rig      = race;
    rig.eye            = plane + eye;
    rig.camera.forward = {
        std::cos(tilt) * std::sin(turn),
        std::sin(tilt),
        std::cos(tilt) * std::cos(turn),
    };
    rig.camera.fov_y      = lerp(from.fov_y, to.fov_y, t);
    rig.camera.lens_shift = lerp(from.lens_shift, to.lens_shift, t);
    return rig;
}

} // namespace g2t::view

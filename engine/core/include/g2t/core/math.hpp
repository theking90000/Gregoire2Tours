#pragma once

// The whole math library. Conventions: right-handed, Y up; angles in
// radians; matrices column-major, like GLSL. The game's world and its models
// face +Z: the plane flies towards +Z, its left is +X (sim/lanes.hpp).
// kForward and kRight are the axes of a view (OpenGL style, looking down -Z),
// which look_at and Quat::from_euler follow (see vec.hpp).
#include <g2t/core/math/box.hpp>
#include <g2t/core/math/frustum.hpp>
#include <g2t/core/math/mat4.hpp>
#include <g2t/core/math/quat.hpp>
#include <g2t/core/math/rect.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/core/math/sphere.hpp>
#include <g2t/core/math/sweep.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/core/math/vec3d.hpp>

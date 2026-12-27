// The paint is in the skin itself. Each ribbon runs from the leading to
// the trailing edge, with both boundaries given as fractions of the span.
// A change of colour adds vertices, never a second layer over the airfoil.
import { Mesh, merge } from "../modeling/mesh.mjs";

export const CRAFT_CREASE = 54;

function ribbons(pattern, c) {
  const peak = 1 - Math.abs(2 * c - 1);
  switch (pattern) {
    case "chevron": return [[0.35 + 0.18 * peak, 0.49 + 0.18 * peak, 0.54 + 0.18 * peak, 0.72 + 0.18 * peak, 0.95], "MBMABM"];
    case "sunburst": return [[0.18 + c * 0.13, 0.24 + c * 0.27, 0.32 + c * 0.31, 0.38 + c * 0.48, 0.94], "MAMBMA"];
    case "checks": return [[0.29, 0.42, 0.55, 0.68, 0.81, 0.94], "MABABAB"];
    case "wave": {
      const d = 0.13 * Math.sin(c * Math.PI * 2);
      return [[0.36 + d, 0.49 + d, 0.76 + d, 0.93], "MABMA"];
    }
    case "diamond": return [[0.59 - 0.29 * peak, 0.59 - 0.18 * peak, 0.59 + 0.18 * peak, 0.59 + 0.29 * peak, 0.94], "MABAMB"];
    case "bolts": {
      const d = c < 0.45 ? 0.6 * c : c < 0.65 ? 0.27 - (c - 0.45) : 0.07 + (c - 0.65) * 0.85;
      return [[0.23 + d, 0.43 + d, 0.5 + d, 0.94], "MBAMA"];
    }
    case "orbit": {
      const d = Math.sqrt(c * (1 - c));
      return [[0.58 - 0.54 * d, 0.58 - 0.35 * d, 0.58 + 0.35 * d, 0.58 + 0.54 * d, 0.94], "MBABMA"];
    }
    case "rays": return [[0.3 + 0.26 * c, 0.52 + 0.1 * c, 0.58 + c * 0.1, 0.87 - c * 0.13, 0.92], "MABAMB"];
    case "feather": return [[0.22 + 0.25 * c, 0.32 + 0.25 * c, 0.43 + 0.25 * c, 0.53 + 0.25 * c, 0.64 + 0.25 * c, 0.94], "MBMBMAB"];
    case "peaks": return [[0.36 - 0.16 * peak, 0.55 - 0.16 * peak, 0.62 - 0.16 * peak, 0.83 - 0.16 * peak, 0.92], "MBMABA"];
    case "stripes": return [[0.52, 0.62, 0.68, 0.78, 0.93], "MBMAMB"];
    default: throw new Error(`Unknown wing pattern: ${pattern}`);
  }
}

// Clip a ribbon to a station so stripes can turn across a kink in the
// planform without cutting across the underlying wing or changing its span.
function clip(polygon, u, sign) {
  const out = [];
  for (const [i, a] of polygon.entries()) {
    const b = polygon[(i + 1) % polygon.length];
    if ((a[0] - u) * sign >= 0) out.push(a);
    if ((a[0] - u) * (b[0] - u) < 0)
      out.push([u, a[1] + (b[1] - a[1]) * (u - a[0]) / (b[0] - a[0])]);
  }
  return out;
}

// Airliner stations also carry incidence: [x, y, trailing z, leading z,
// thickness, trailing y, leading y]. The chord fraction starts at the nose.
export function paintedHalf({ main, body, accent, pattern }, sections) {
  const mesh = new Mesh();
  const colors = { M: main, B: body, A: accent };
  const root = sections[0][0], span = sections.at(-1)[0] - root;
  const profile = [0, 0.025, 0.1, 0.25, 0.45, 0.65, 0.82, 1];
  const rows = profile.map((c) => {
    const [cuts, paint] = ribbons(pattern, c);
    return { c, stops: [0, ...cuts, 1], paint };
  });
  const point = ([x, y, back, front, thick, rearY = y, foreY = y], c, side) => {
    const h = 5 * (0.2969 * Math.sqrt(c) - 0.126 * c - 0.3516 * c ** 2 + 0.2843 * c ** 3 - 0.1036 * c ** 4);
    return [x, foreY + c * (rearY - foreY) + side * h * thick, front + c * (back - front)];
  };
  for (let j = 1; j < sections.length; j++) {
    const a = sections[j - 1], b = sections[j];
    const lo = (a[0] - root) / span, hi = (b[0] - root) / span;
    for (let k = 1; k < rows.length; k++) {
      const r = rows[k - 1], s = rows[k];
      for (let i = 0; i < r.paint.length; i++) {
        const panel = [[r.stops[i], 0], [r.stops[i + 1], 0], [s.stops[i + 1], 1], [s.stops[i], 1]];
        const patch = clip(clip(panel, lo, 1), hi, -1);
        if (patch.length < 3) continue;
        const flip = pattern === "checks" && i > 0 && i < 6 && (k === 4 || k > 5);
        const color = colors[flip ? (i % 2 ? "B" : "A") : r.paint[i]];
        for (const side of [1, -1]) {
          const corners = patch.map(([u, v]) => {
            const c = r.c + v * (s.c - r.c);
            const left = point(a, c, side), right = point(b, c, side);
            return left.map((x, axis) => x + (right[axis] - x) * (u - lo) / (hi - lo));
          });
          if (side < 0) corners.reverse();
          for (let n = 2; n < corners.length; n++) mesh.triangle(corners[0], corners[n - 1], corners[n], color);
        }
      }
    }
  }
  for (const end of [0, -1]) {
    const section = sections.at(end);
    const color = colors[end ? rows[0].paint.at(-1) : "M"];
    for (let k = 1; k < rows.length; k++) {
      const start = profile[k - 1], finish = profile[k];
      const side = end ? -1 : 1;
      mesh.quad(point(section, start, side), point(section, finish, side),
        point(section, finish, -side), point(section, start, -side), color);
    }
  }
  return mesh;
}

export function decoratedWing(p, sections) {
  const half = paintedHalf(p, sections);
  return merge(half, half.scale([-1, 1, 1]));
}

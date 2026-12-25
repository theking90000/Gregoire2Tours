/** Three twisted blades around a common shaft, looking towards -z.
 * In this source mesh the axis is the origin. After recentering it sits
 * at (0, 24, 0), 24 m above the lower pair of blade tips. */
import { lathe, merge, prism, repeat } from "../modeling/index.mjs";

export const DEFAULTS = { radius: 48 };

export function build(params) {
  const { radius } = { ...DEFAULTS, ...params };
  const blade = prism([[-1.3, 3], [1.3, 3], [3.7, 12], [0, radius], [-1.4, 17]],
    { length: 1.65, color: "metal", ends: "trim" })
    .map(([x, y, z]) => [x, y, z * (1 - 0.7 * y / radius) + 0.16 * x]);
  const hub = lathe([[0, -6], [3.9, -4.5], [5, -2], [5, 3], [3.5, 6], [0, 6]],
    { sides: 8, color: "trim" }).map(([x, y, z]) => [x, -z, y]);
  return merge(hub, repeat(3, (i) => {
    const angle = 2 * Math.PI * i / 3, c = Math.cos(angle), s = Math.sin(angle);
    return blade.map(([x, y, z]) => [x * c - y * s, x * s + y * c, z]);
  })).translate([0, radius / 2, 0]);
}

export const silhouette = build;

/** A full suspension bridge or a broken chalk arch stretching over the sea.
 * Towers and cables stay within the same headroom as the far ledge. */
import { beam, box, merge, recentredBoxes, repeat } from "../modeling/index.mjs";
import { CIMES, fromFloor } from "../cimes.mjs";
import { LANES } from "../lanes.mjs";
import { marker } from "./farm-line.mjs";
import { sandstone } from "./canyon-pillar.mjs";

export const DEFAULTS = { lanes: 1, bridge: false };

function crossing(span, bottom, top, full, coarse) {
  const start = -span - (full ? 12 : 0), width = 12 - start;
  const n = coarse ? 4 : 16;
  const deck = bottom + 12;
  return merge(
    box({ size: [width, 5, 8], at: [start + width / 2, deck, 0], color: "coast.red", bottom: "port.navy" }),
    [12, full ? start : start + 2.5].map((x) => box({ size: [5, top - deck, 10], at: [x, deck, 0],
      color: "coast.slate" })),
    [-1, 1].map((s) => repeat(n, (i) => {
      const cable = (t) => [start + 1 + t * (width - 2), top - 1 - 9 * Math.sin(Math.PI * t), s * 3];
      const a = cable(i / n);
      return merge(
        beam(a, cable((i + 1) / n), { width: 1.4, color: "port.navy" }),
        !coarse && i > 0 && beam([a[0], deck + 5, a[2]], a, { width: 0.8, color: "port.navy" }),
      );
    })),
  );
}

function parts(params, coarse) {
  const { lanes, bridge } = { ...DEFAULTS, ...params };
  const full = lanes === 3;
  const span = lanes * LANES.laneSpacing - (full ? 0 : 1);
  const bottom = fromFloor(CIMES.duckBottom), top = fromFloor(CIMES.roof);
  const pier = coarse ? box({ size: [22, top - 4, 20], color: "coast.chalk" }) : merge(
    box({ size: [22, CIMES.cut, 20], color: "coast.slate" }),
    sandstone(22, 20, [[0, 1, 0, "coast.slate"], [9, 0.85, 0, "coast.chalk"],
      [bridge ? 28 : 40, 0.65, 0]], "coast.grass").translate([0, CIMES.cut, 0]),
  );
  const mesh = merge(
    pier.translate([12, 0, 0]), full && pier.translate([-span - 12, 0, 0]),
    bridge ? crossing(span, bottom, top, full, coarse)
      : coarse ? box({ size: [span, top - bottom, 8], at: [-span / 2, bottom, 0], color: "coast.chalk", bottom: "coast.slate" })
      : repeat(lanes * 4 + 1, (i) => {
        const length = span / (lanes * 4);
        const rise = 9 * Math.sin(Math.PI * i / (lanes * 4));
        return merge(
          box({ size: [length, top - bottom - rise - 2, i % 2 ? 8 : 7], color: i % 2 ? "trim" : "coast.chalk",
            bottom: "coast.slate", at: [0, bottom + rise, 0] }),
          box({ size: [length, 2, 8], color: "coast.grass", at: [0, top - 2, 0] }),
        ).translate([length * (0.5 - i), 0, 0]);
      }),
    repeat(lanes, (i) => marker(-(i + 0.5) * LANES.laneSpacing, bottom, 25, 13, 9, false, coarse)),
  );
  return { mesh, bounds: { min: [-span, bottom, -4], max: [0, top, 4] } };
}

export const build = (params) => parts(params, false).mesh;
export const silhouette = (params) => parts(params, true).mesh;
export function collision(params) {
  const { mesh, bounds } = parts(params, false);
  return recentredBoxes(mesh, [bounds]);
}

/**
 * Terminal lifting equipment. The grid edge is x = 0 here, with the
 * structure on its +x side. Turning the same span by 180° serves the
 * opposite edge, so both faces carry the same indication. The portal and
 * the bascule bridge share the anchoring and lane widths of C08.
 */
import { Mesh, beam, box, dodgeArrow, merge, recentredBoxes, repeat } from "../modeling/index.mjs";
import { CIMES, fromFloor } from "../cimes.mjs";
import { LANES } from "../lanes.mjs";
import { container } from "./port-yard.mjs";

export const DEFAULTS = {
  kind: "gantry", // gantry, hoist (one lane), bridge
  lanes: 1,
  high: false, // bridge: raised deck or low deck
};

const S = LANES.laneSpacing;
const floor = fromFloor(0);

// A recessed dark panel keeps cyan arrows legible against sunset orange.
export function signal(x, y, depth, height, up, coarse) {
  const panel = box({ size: [height * 1.48, height + 1.8, depth], at: [x, y - 0.9, 0],
    color: "port.steel", bottom: "port.steel" });
  const arrow = dodgeArrow({ direction: up ? "up" : "down", at: [x, y, 0], height, side: "both", depth });
  if (!coarse) return merge(panel, arrow);
  // Only the two outer faces are needed before the model is loaded.
  const fronts = arrow.triangles.filter(({ p }) => p.every((v) => Math.abs(v[2]) > depth / 2));
  return merge(panel, new Mesh(fronts));
}

function support(bridge, top, coarse) {
  const width = bridge ? 16.6 : 14.4, depth = bridge ? 25.2 : 22.8;
  const x = 4 + width / 2;
  const body = box({ size: [width - 4, top, depth - 6], at: [x, 0, 0], color: bridge ? "port.roof" : "port.gantry" });
  const feet = box({ size: [width, floor + 9, depth], at: [x, 0, 0], color: "port.steel" });
  if (coarse) return merge(body, feet);
  return merge(
    body, feet,
    repeat(4, (i) => box({
      size: [width / 8, 6, depth + 0.15], at: [x + width * ((i - 1.5) / 4), floor + 0.5, 0],
      color: "obstacle.amber", top: false,
    }).map(([u, v, z]) => [u + (v - floor - 3.5) * 0.29, v, z])),
    box({ size: [width - 1, 2, depth - 1], at: [x, floor + 9, 0], color: "port.girder" }),
    // Rungs face both directions.
    repeat(8, (i) => box({ size: [4, 0.54, depth - 4], at: [x, floor + 12 + i * (top - floor - 15) / 7, 0], color: "obstacle.amber" })),
    [-1, 1].map((s) => box({ size: [0.6, top - floor - 11, depth - 3.8], at: [x + s * 2.2, floor + 11, 0], color: "port.girder" })),
  );
}

function rail(x, width, y) {
  const n = Math.ceil(width / 12);
  return [-1, 1].map((s) => merge(
    repeat(n + 1, (i) => box({ size: [0.55, 5, 0.55], at: [x + (width - 0.6) * (i / n - 0.5), y, s * 3.3], color: "port.girder" })),
    [2.4, 4.7].map((h) => box({ size: [width, 0.6, 0.7], at: [x, y + h, s * 3.3], color: "port.gantry" })),
  ));
}

function cab(x, y) {
  return merge(
    box({ size: [16, 5, 12], at: [x, y, 0], color: "port.edge", bottom: "port.steel" }),
    box({ size: [16, 5, 12], at: [x, y + 5, 0], color: "port.navy" }),
    box({ size: [17, 1.3, 13], at: [x, y + 10, 0], color: "port.roof", bottom: "port.steel" }),
    [-1, 0, 1].map((s) => box({ size: [0.8, 5, 12.3], at: [x + s * 7.5, y + 5, 0], color: "port.edge" })),
  );
}

// A traveller, its two wire ropes and the triangular spreader below them.
function hoist(y, coarse) {
  const x = -(S - 1) / 2;
  return merge(
    coarse ? box({ size: [45, 15, 8], at: [x, y, 0], color: "port.roof", bottom: "port.navy" })
      : container([45, 15, 8], "navy").translate([x, y, 0]),
    box({ size: [44, 2.5, 8.6], at: [x, y + 15, 0], color: "obstacle.amber" }),
    box({ size: [11, 2.5, 6], at: [x, y + 26, 0], color: "port.girder", bottom: "port.steel" }),
    [-1, 1].map((s) => [
      beam([x + s * 3, y + 20, 0], [x + s * 3, y + 27, 0], { width: 0.9, color: "port.steel" }),
      beam([x + s * 17, y + 17, 0], [x + s * 3, y + 21, 0], { width: 1.8, color: "obstacle.amber" }),
    ]),
  );
}

function parts(params, coarse) {
  const { lanes, kind, high } = { ...DEFAULTS, ...params };
  if (![1, 2, 3].includes(lanes)) throw new Error("span: expected 1 to 3 lanes");
  if (!["gantry", "hoist", "bridge"].includes(kind) || (kind === "hoist" && lanes !== 1))
    throw new Error("span: expected a gantry, a bridge or a single-lane hoist");
  const bridge = kind === "bridge", suspended = kind === "hoist";
  const up = bridge && !high, both = lanes === 3;
  const span = lanes * S - (both ? 0 : 1), depth = bridge ? 7.7 : 8;
  const bottom = fromFloor(up ? CIMES.loadBottom : CIMES.duckBottom);
  const top = fromFloor(up ? CIMES.duckBottom : CIMES.roof);
  const end = 10, width = span + end + (both ? end : 0), x = end - width / 2;
  const pier = support(bridge, floor + (bridge ? 57 : suspended ? 59.3 : 47), coarse);
  const y = suspended ? top - 2 : bottom;
  const height = suspended ? 6 : up ? 12.5 : bridge ? 14 : 20;
  const color = bridge ? "port.navy" : "port.gantry";
  const h = up ? 9.5 : suspended ? 11 : bridge ? 11.5 : 14;
  const mesh = merge(
    pier, both && pier.scale([-1, 1, 1]).translate([-span, 0, 0]),
    box({ size: [width, height, depth], at: [x, y, 0], color, bottom: "port.steel" }),
    suspended && hoist(bottom, coarse),
    coarse && bridge && !up && box({ size: [width, top - y - height, depth], at: [x, y + height, 0], color: "port.roof" }),
    repeat(lanes, (i) => signal(-(i + 0.5) * S, bottom + ((suspended ? 15 : height) - h) / 2, depth + 1, h, up, coarse)),
    !coarse && merge(
      // A contrasting bottom edge and a maintenance walkway on the beam.
      box({ size: [width, 1.4, depth + 0.45], at: [x, y + 0.1, 0], color: bridge ? "obstacle.amber" : "port.girder" }),
      !up && rail(x, width, y + height),
      bridge && !up && repeat(lanes, (i) => {
        const left = -i * S - 2.5, right = left - S + 5;
        const chord = y + height + 1;
        return merge(
          box({ size: [S - 4, 2, 6], at: [(left + right) / 2, top - 2, 0], color: "port.roof", bottom: "port.steel" }),
          repeat(4, (j) => {
            const a = left - j * (left - right) / 4, b = a - (left - right) / 4;
            return beam([a, j % 2 ? top - 1 : chord, 0], [b, j % 2 ? chord : top - 1, 0], { width: 3, color: "obstacle.amber" });
          }),
        );
      }),
      !bridge && cab(6, y + height),
      // Bascule bridges pivot on a drum with a pair of steel lifting rods.
      bridge && (both ? [0, -span] : [0]).map((edge) => {
        const side = edge === 0 ? 1 : -1;
        const axis = edge + side * 4;
        return [
          box({ size: [10, 10, 15], at: [axis, y, 0], color: "obstacle.amber" }),
          [-1, 1].map((s) => beam([axis + side * 6, floor + 54, s * 3],
            [edge + side, y + height, s * 3], { width: 1.5, color: "port.girder" })),
        ];
      }),
      // Cantilevers on the short spans, two knees on a full portal.
      !bridge && (both ? [0, -span] : [0]).map((edge) => {
        const side = edge === 0 ? 1 : -1;
        return beam([edge + side * 8, floor + (suspended ? 58 : 45), 0], [edge - side * (both ? 17 : span - 3), y + height - 2, 0],
          { width: 2, color: "port.girder" });
      }),
    ),
  );
  return { mesh, bounds: { min: [-span, bottom, -depth / 2], max: [0, top, depth / 2] } };
}

export const build = (params) => parts(params, false).mesh;
export const silhouette = (params) => parts(params, true).mesh;
export function collision(params) {
  const { mesh, bounds } = parts(params, false);
  return recentredBoxes(mesh, [bounds]);
}

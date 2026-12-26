// Both streets meet at the lane boundaries. Split the ground into faces
// rather than painting lines on it: shallow runner views show z-fighting.
import { Mesh, box, cylinder, lathe, merge, repeat } from "../modeling/index.mjs";
import { LANES } from "../lanes.mjs";
import { block, cream, iron, limestone, slate, stone, zinc } from "../belgium/masonry.mjs";

export const DEFAULTS = { tram: false };

const width = 480, length = 240, height = 8;
const spacing = LANES.laneSpacing;

function paving(tram) {
  const mesh = new Mesh();
  const strip = (left, right, color, start = -length / 2, end = length / 2) =>
    mesh.quad([left, height, start], [left, height, end], [right, height, end], [right, height, start], color);
  const road = tram ? "city.asphalt" : "city.sandstone";
  for (const lane of [-1, 0, 1]) {
    const x = lane * spacing;
    const a = x - spacing / 2 + 0.7, b = x + spacing / 2 - 0.7;
    if (tram && lane) {
      strip(a, x - 4, road);
      strip(x - 4, x - 2.9, zinc);
      strip(x - 2.9, x - 2.4, "port.edge");
      strip(x - 2.4, x + 2.4, zinc);
      strip(x + 2.4, x + 2.9, "port.edge");
      strip(x + 2.9, x + 4, zinc);
      strip(x + 4, b, road);
    } else {
      strip(a, b, road);
    }
  }
  for (const side of [-1, 1]) {
    const x = side * spacing / 2;
    for (let z = -120; z < 120; z += 30) {
      strip(x - 0.7, x + 0.7, cream, z, z + 14);
      strip(x - 0.7, x + 0.7, road, z + 14, z + 30);
    }
    const curb = spacing * 1.5;
    const verge = (a, b, color) => strip(side > 0 ? a : -b, side > 0 ? b : -a, color);
    verge(curb - 0.7, curb + 0.7, "cimes.marking");
    verge(curb + 0.7, 94, "port.edge");
    verge(94, 103, "farm.clover");
    verge(103, width / 2, tram ? "city.lawn" : "port.concrete");
  }
  return mesh;
}

function tree(x, z, scale) {
  return merge(
    cylinder({ radius: 0.74, height: 7, color: "trunk", sides: 5, top: false }),
    lathe([[0, 5], [6, 8], [5, 14], [0, 18]], { sides: 6,
      color: (_, band) => band === 2 ? "farm.leaves" : "farm.hedge" }),
  ).scale(scale).translate([x, height, z]);
}

function lamp(x, z) {
  return merge(
    block(x, height, z, 0.65, 12, 0.65, iron),
    block(x, height, z, 1.4, 2.5, 1.4, slate),
    block(x, height + 12, z, 2.2, 2.7, 2.2, "hangar.lamp"),
    box({ size: [3, 1.6, 3], at: [x, height + 14.7, z], topScale: 0.2, color: iron }),
  );
}

// A bounding box for the whole tile would put the street at treetop
// height until its GLB arrives. Keep the pavement and the tallest tree
// in the silhouette, which is fitted to the same bounds as the full tile.
function street({ tram = false } = {}, coarse) {
  const scale = tram ? 1.13 : 0.85;
  return merge(
    box({ size: [width, height, length], color: stone, top: false }),
    paving(tram),
    coarse && tree(99, -45, scale + 0.13),
    [-1, 1].map((s) => [
      block(0, height - 0.75, s * length / 2, width, 0.5, 0.8, limestone),
      !coarse && repeat(4, (i) => tree(s * 99, -105 + i * 60, scale + (i % 2) * 0.13)),
      !coarse && repeat(3, (i) => lamp(s * 96, -80 + i * 80)),
    ]),
  );
}

export const build = (params) => street(params, false);
export const silhouette = (params) => street(params, true);

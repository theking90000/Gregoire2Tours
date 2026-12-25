/**
 * Ocean freighter. Bow at +z, broad bridge windows, funnel, signal mast
 * and rows of cargo. The coloured holds are deliberately simpler than the
 * containers over the flight path. Base = waterline.
 */
import { Mesh, box, cylinder, merge, repeat } from "../modeling/index.mjs";
import { frustum } from "./cimes-runway.mjs";

export const DEFAULTS = {
  hull: "port.ship",
  courses: [2, 3, 2, 1], // loads in successive holds from stern to bow
  containers: ["port.faded", "port.salt", "port.roof", "port.sand"],
};

function hull(paint) {
  const rim = [[-18, -87], [18, -87], [23, -73], [23, 50], [17, 73], [3, 90], [-3, 90], [-17, 73], [-23, 50], [-23, -73]];
  const scaled = (t) => rim.map(([x, z]) => [x * t, z * t]);
  return merge(
    frustum(scaled(0.86), scaled(0.91), 0, 5, "port.keel"),
    frustum(scaled(0.91), rim, 5, 20, paint, "port.roof"),
    frustum(rim, rim, 20, 21, "port.navy", "port.roof"),
    // The foaming bow wave and broken trails on either side.
    [-1, 1].map((sign) => new Mesh()
      .triangle([0, 0.45, 80], [20, 0.45, 46], [26, 0.45, 21], "port.foam")
      .triangle([21, 0.45, 48], [23, 0.45, 3], [21, 0.45, -56], "port.glint")
      .triangle([23, 0.45, -37], [30, 0.45, -89], [17, 0.45, -66], "port.foam")
      .scale([sign, 1, 1])),
  );
}

function bridge() {
  const cab = merge(
    box({ size: [28, 24, 21], color: "trim" }),
    box({ size: [40, 4, 22], at: [0, 24, 0], color: "facade", bottom: "metal" }),
    box({ size: [38, 4, 20], at: [0, 28, 0], color: "port.navy" }),
    box({ size: [41, 2.5, 23], at: [0, 32, 0], color: "trim", bottom: "port.edge" }),
    repeat(7, (i) => box({ size: [1, 4, 20.25], at: [(i - 3) * 5, 28, 0], color: "trim", top: false })),
    repeat(2, (i) => box({ size: [28.2, 2, 17], at: [0, 8 + i * 7, 0], color: "glazing.dark" })),
    cylinder({ radius: 1.1, height: 16, at: [3, 34.5, 0], color: "metal" }),
    box({ size: [13, 1.1, 1.5], at: [3, 46, 0], color: "port.navy", bottom: "metal" }),
    box({ size: [8, 4.5, 7], at: [-8, 34.5, 0], color: "port.edge" }),
  );
  return merge(
    cab.translate([0, 21, -48]),
    box({ size: [17, 22, 12], at: [0, 21, -72], color: "port.ship" }),
    box({ size: [17.5, 5, 12.5], at: [0, 43, -72], color: "port.navy" }),
  );
}

export function build(params) {
  const { hull: paint, courses, containers } = { ...DEFAULTS, ...params };
  return merge(
    hull(paint), bridge(),
    courses.map((levels, i) => repeat(levels, (j) => repeat(4, (k) => box({
      size: [9.6, 8, 22.4], at: [(k - 1.5) * 10, 21 + 8 * j, -23 + i * 23],
      color: containers[(j + i * 3 + k) % containers.length],
    })))),
  );
}

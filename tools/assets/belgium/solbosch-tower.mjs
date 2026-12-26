// Institut de sociologie, avenue Jeanne. The entrance and the mirrored
// curtain wall are on +z, the two lift cores face the campus on -z.
import { Mesh, beam, box, cylinder, merge, repeat } from "../modeling/index.mjs";
import { block, cream, glass, iron, limestone, panel, sides, slate, zinc } from "./masonry.mjs";

// Four saddle patches share a ridge. The edges are straight, but each
// concrete quadrant twists away from its support towards the free corners.
function entranceShell() {
  const mesh = new Mesh();
  const point = (i, j, bottom) => {
    const x = i / 3, z = j / 3;
    const rise = 0.69 * (1 - x) + 1.53 * z - 1.08 * x * z;
    return [x * 7.42, 3.64 + rise - bottom * 0.21, z * 6.26];
  };
  for (let i = 0; i < 3; i++) {
    for (let j = 0; j < 3; j++) {
      mesh.quad(point(i, j, 0), point(i, j + 1, 0), point(i + 1, j + 1, 0), point(i + 1, j, 0), "cimes.trim");
      mesh.quad(point(i, j, 1), point(i + 1, j, 1), point(i + 1, j + 1, 1), point(i, j + 1, 1), limestone);
    }
  }
  mesh.quad(point(3, 0, 0), point(3, 3, 0), point(3, 3, 1), point(3, 0, 1), cream);
  mesh.quad(point(0, 3, 1), point(3, 3, 1), point(3, 3, 0), point(0, 3, 0), cream);
  return merge(
    sides.map((s) => merge(
      mesh.scale([s, 1, 1]), mesh.scale([s, 1, -1]),
      beam([s * 7.13, 0.19, 0], [s * 6.03, 3.64, 0], { width: 1.54, depth: 0.91, color: limestone }),
      block(s * 7.18, 0, 0, 1.76, 0.36, 2.31, zinc),
    )),
  );
}

function curtainWall() {
  // Cool bands at the top and warmer, darker panes at garden level
  // suggest the reflected sky and trees without a texture or transparency.
  const bands = ["port.rib", glass, "port.salt", "cimes.glass", "port.distant", "glazing", "port.salt"];
  return merge(
    bands.map((color, i) => panel(0, 8.86 + i * 5.34, 0.048, 63.92, 5.34, color)),
    repeat(28, (i) => panel(0, 8.83 + i * 1.335, 0.12, 64, 0.084, iron)),
    repeat(16, (i) => {
      const x = (i - 7.5) * 4;
      return merge(
        panel(x, 8.81, 0.16, 0.11, 37.46, iron),
        repeat(3, (j) => panel(x + (j % 2 ? -1 : 1), 8.86 + (j * 8 + (i * 3) % 7) * 1.335,
          0.08, 1.92, 1.335, bands[1 + (j * 2 + i) % 6])),
        box({ size: [0.41, 37.43, 0.42], at: [x - 2, 8.74, 0.13], color: iron, top: false }),
        // A few panes tilt out independently. Preserve the reflections
        // on their neighbours by keeping each sash within one cell.
        i % 3 === 0 ? box({ size: [1.71, 1.13, 0.12], color: "cimes.darkglass", bottom: slate })
          .map(([u, y, z]) => [x + 1 + u, 8.91 + ((7 * i + 2) % 25) * 1.335 + y, z + 0.51 - y * 0.33]) : null,
      );
    }),
  );
}

function stairEnd(side) {
  return merge(
    box({ size: [5.26, 47.15, 15.18], color: "cimes.trim", top: zinc }),
    merge(
      panel(0.61, 0.27, 7.64, 1.27, 46.87, iron),
      panel(0.61, 0.32, 7.69, 0.98, 45.92, "glazing.dark"),
      repeat(11, (i) => panel(0.61, 3.82 + i * 3.93, 7.75, 1.22, 0.1, iron)),
    ).scale([1, 1, side]),
    panel(0, 0.14, 2.71, 5.21, 46.88, "cimes.glass").rotateY(Math.PI / 2),
    panel(0, 0.12, 2.74, 0.12, 46.95, iron).rotateY(Math.PI / 2),
    repeat(31, (i) => panel(0, 1.45 + 1.49 * i, 2.79, 5.23, 0.1, iron)).rotateY(Math.PI / 2),
    repeat(5, (i) => panel(0, 7.8 * (i + 1), 2.67, 15.1, 0.066, limestone)).rotateY(Math.PI / 2),
  );
}

// Grey metal initials on the end wall, facing the approach to the canopy.
function initials() {
  const bar = (x, y, w, h) => block(x, y, 0, w, h, 0.19, slate);
  return merge(
    bar(-1.59, 0.17, 0.21, 1.12), bar(-0.88, 0.17, 0.21, 1.12), bar(-1.235, 0, 0.87, 0.17),
    bar(-0.47, 0, 0.21, 1.29), bar(-0.04, 0, 0.65, 0.2),
    bar(0.55, 0, 0.21, 1.29), bar(1.34, 0.1, 0.21, 1.09),
    [0, 0.55, 1.09].map((y) => bar(0.946, y, 0.59, 0.2)),
  );
}

function buildingS() {
  return merge(
    block(0, 0, 0, 64.12, 46.66, 14.14, iron),
    curtainWall().translate([0, 0, 7.07]),
    curtainWall().rotateY(Math.PI).translate([0, 0, -7.07]),
    sides.map((s) => merge(
      stairEnd(s).scale([s, 1, 1]).translate([s * 34.54, 0, 0]),
      panel(0, 0.23, 7.16, 63.81, 8.29, glass).scale([1, 1, s]),
      repeat(16, (i) => [
        panel((i - 7.5) * 4, 0.21, 7.25, 0.17, 8.07, zinc),
        panel((i - 8) * 4, 0.21, 7.25, 0.17, 8.07, iron),
      ]).scale([1, 1, s]),
    )),
    block(0, 4.12, 0, 64.21, 0.3, 14.77, limestone),
    block(0, 8.28, 0, 64.29, 0.45, 14.72, slate),
    repeat(16, (i) => block((i - 8) * 4, 7.57, 7.46, 0.65, 1.33, 1.16, iron)),
    initials().translate([-34.49, 8.91, 7.67]),
    panel(0, 0, 7.34, 7.81, 3.76, iron),
    repeat(4, (i) => panel((i - 1.5) * 1.84, 0.14, 7.4, 1.61, 3.42, "glazing.dark")),
    entranceShell().translate([0, 0, 13.11]),
    // Projecting service shafts on the campus side and a flat roof
    // screened by a dark parapet, with plant rooms and radio equipment.
    [-9, 29].map((x) => merge(
      block(x, 0, -8.67, 6.24, 48.21, 5.19, "cimes.trim"),
      block(x, 48.21, -8.67, 6.39, 0.24, 5.34, zinc),
      repeat(12, (i) => panel(x, 1.11 + 3.91 * i, 11.31, 5.93, 0.069, limestone)).scale([1, 1, -1]),
    )),
    block(0, 46.57, 0, 64.3, 0.28, 14.28, slate),
    block(0, 46.85, 0, 63.45, 0.09, 13.62, zinc),
    sides.map((s) => merge(
      block(s * 25.65, 46.79, 0, 11.83, 2.62, 11.61, "cimes.trim"),
      block(s * 25.65, 49.41, 0, 12.02, 0.22, 11.82, zinc),
      panel(s * 25.65, 47.24, 5.89, 5.28, 1.76, iron),
      cylinder({ radius: 0.12, height: 3.41, at: [s * 29, 49.63, -2.54], sides: 5, color: iron }),
      block(s * 29 + 0.21, 50.27, -2.54, 0.32, 1.9, 0.3, limestone),
    )),
  );
}

export const solboschTower = [
  { id: "building-s", name: "Bâtiment S · Institut de sociologie", build: buildingS },
];

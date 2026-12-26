// Building J as seen from both sides of the campus. The doors of the old
// student house look towards avenue Franklin Roosevelt (+z), the lettering
// on the suspended auditorium looks towards the university (-z).
import { Mesh, beam, box, cylinder, merge, prism, repeat } from "../modeling/index.mjs";
import { lettering } from "./lettering.mjs";
import { block, brick, cream, glass, iron, limestone, panel, sides, slate, stone, zinc } from "./masonry.mjs";

const radius = 23, length = 27.5;
const patina = "belgium.patina";

// Both concrete arches meet at the two low points over the side doors.
// The roof rises along z while sagging between the two arches along x.
function roofPoint(a, t, offset = 0) {
  const u = -Math.cos(a), v = t * Math.sin(a);
  return [(radius + offset) * u, 13.42 + 4.93 * v * v - 4.11 * u * u, (length + offset) * v];
}

function membrane(segments, rows) {
  const mesh = new Mesh();
  const point = (i, j) => roofPoint(i * Math.PI / segments, 2 * j / rows - 1);
  for (let i = 0; i < segments; i++) {
    for (let j = 0; j < rows; j++) {
      mesh.quad(point(i, j), point(i, j + 1), point(i + 1, j + 1), point(i + 1, j), "cimes.trim");
    }
  }
  return mesh;
}

function curtain(segments) {
  const mesh = new Mesh();
  // The concrete rim and vertical seams follow the same arch as the roof.
  const rim = (i, offset) => roofPoint(i * Math.PI / segments, 1, offset);
  const lower = ([x, y, z], drop) => [x, y - drop, z];
  const foot = ([x, , z]) => [x, 0, z];
  for (let i = 0; i < segments; i++) {
    const a = rim(i), b = rim(i + 1), c = rim(i, 0.41), d = rim(i + 1, 0.41);
    mesh.quad(foot(a), foot(b), b, a, patina)
      .quad(a, b, d, c, "cimes.trim")
      .quad(lower(c, 0.55), lower(d, 0.55), d, c, limestone)
      .quad(lower(c, 0.55), lower(a, 0.55), lower(b, 0.55), lower(d, 0.55), zinc);
    const rib = rim(i, 0.12), edge = rim(i + 0.14, 0.12);
    mesh.quad(foot(rib), foot(edge), edge, rib, "farm.fir");
  }
  return mesh;
}

export function auditorium(segments = 48, rows = 8) {
  const wall = curtain(segments);
  const entrance = merge(
    block(0, 0, 0, 5.83, 4.32, 0.66, iron),
    repeat(4, (i) => panel((i - 1.5) * 1.31, 0.12, 0.37, 1.19, 3.26, glass)),
    sides.map((s) => beam([s * 5.34, 0.43, 4.19], [0, 9.22, 0.03],
      { width: 1.01, depth: 1.36, color: "trim", ends: "trim" })),
    block(0, 0, 2.22, 12.32, 0.45, 5.12, limestone),
    block(0, 0, 4.88, 12.78, 0.23, 0.69, stone),
  );
  return merge(
    membrane(segments, rows), wall, wall.scale([1, 1, -1]),
    sides.map((s) => entrance.rotateY(s * Math.PI / 2).translate([radius * s, 0, 0])),
    block(0, 0, -27.21, 6.27, 4.98, 1.08, iron),
    repeat(4, (i) => panel((i - 1.5) * 1.41, 0.18, 27.8, 1.26, 3.09, glass).rotateY(Math.PI)),
    lettering("PAUL ÉMILE JANSON", 0.128)
      .map(([x, y]) => [x, 12.28 + y, (length + 0.22) * Math.sqrt(1 - (x / radius) ** 2)])
      .rotateY(Math.PI),
  );
}

function windowStrip(count, pitch) {
  return merge(
    panel(0, 1.83, 0.04, count * pitch, 3.61, glass),
    repeat(count + 1, (i) => block(pitch * (i - count / 2), 1.72, 0.1, 0.15, 3.82, 0.29, cream)),
    [1.73, 4.11, 5.39].map((y) => block(0, y, 0.17, count * pitch + 0.21, 0.17, 0.26, cream)),
  );
}

function hip(width, depth, rise) {
  return box({ size: [width, rise, depth], color: slate })
    .map(([x, y, z]) => y ? [x - Math.sign(x) * 0.4 * depth, y, z * 0.08] : [x, 0, z]);
}

function studentHouse() {
  const wing = merge(
    block(0, 0, -6.5, 23.6, 6.1, 13, brick),
    block(0, 5.91, -6.5, 24.36, 0.33, 13.76, cream),
    hip(24.32, 13.72, 4.96).translate([0, 6.24, -6.5]),
    windowStrip(12, 1.81),
    windowStrip(5, 2.07).rotateY(Math.PI / 2).translate([11.8, 0, -6.5]),
    windowStrip(12, 1.79).rotateY(Math.PI).translate([0, 0, -13]),
    repeat(6, (i) => panel((i - 2.5) * 3.57, 0.44, 0.06, 1.21, 0.72, iron)),
  );
  const gable = [[-5.8, 0], [-5.8, 1.33], [-4.6, 1.7], [-4.3, 2.68],
    [0, 6.61], [4.3, 2.68], [4.6, 1.7], [5.8, 1.33], [5.8, 0]];
  return merge(
    block(0, 0, -8, 17.12, 6.13, 11.6, cream),
    block(0, 6.1, -7.79, 17.64, 0.33, 12.77, "trim"),
    hip(17.6, 12.67, 4.91).translate([0, 6.43, -7.79]),
    sides.map((s) => [
      wing.scale([s, 1, 1]).translate([20.35 * s, 0, 0]),
      cylinder({ radius: 0.44, at: [3.59 * s, 0.81, -1.38], height: 5.24, color: limestone }),
      block(s * 3.59, 5.72, -1.38, 1.16, 0.38, 1.12, stone),
      windowStrip(2, 1.45).translate([s * 6.31, 0, -2.2]),
    ]),
    repeat(6, (i) => block(0, 0.15 * i, 0.74 - 0.46 * i, 9.27, 0.15, 0.54, limestone)),
    block(0, 0.86, -2.04, 6.61, 4.7, 0.39, iron),
    repeat(3, (i) => panel((i - 1) * 1.95, 1.06, -1.81, 1.81, 3.75, glass)),
    block(0, 3.31, -1.67, 2.55, 1.66, 0.21, "port.navy"),
    prism(gable, { at: [0, 6.33, -2], color: cream, length: 1.4 }),
    sides.map((s) => beam([4.32 * s, 9, -1.28], [0, 13.04, -1.28], { color: zinc, width: 0.24 })),
    block(0, 7.07, -1.22, 6.38, 1.49, 0.31, stone),
    repeat(5, (i) => panel((i - 2) * 1.17, 7.26, -1, 1.02, 1.12, iron)),
    panel(0, 10.12, -1.22, 0.92, 0.82, zinc),
  );
}

export function janson() {
  return merge(auditorium(), studentHouse().translate([0, 0, 38.6]));
}

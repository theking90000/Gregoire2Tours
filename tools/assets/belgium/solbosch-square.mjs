// Along avenue Paul Héger and in the courtyard of building U. The grey
// wayfinder uses coloured directions and a schematic map, without branding.
import { Mesh, beam, box, cylinder, lathe, merge, prism, repeat } from "../modeling/index.mjs";
import { block, gold, iron, limestone, panel, sides, slate, wood, zinc } from "./masonry.mjs";

const white = "trim", blue = "port.navy", green = "farm.fir";

function wayfinder() {
  const arrow = prism([[-0.03, -0.02], [0.005, -0.02], [0.005, -0.04], [0.05, 0],
    [0.005, 0.04], [0.005, 0.02], [-0.03, 0.02]], { length: 0.008, color: white });
  const plan = merge(
    panel(0, 0, 0, 0.65, 0.67, white),
    ...[gold, "port.salt", "farm.clover"].map((color, i) => merge(
      panel(-0.219 + i * 0.161, 0.36, 0.005, 0.145, 0.272, color),
      repeat(4, (j) => panel(-0.244 + i * 0.161, 0.39 + j * 0.06, 0.011, j % 2 ? 0.05 : 0.077, 0.037, blue)),
      panel(-0.167 + i * 0.161, 0.376, 0.011, 0.022, 0.236, iron),
      panel(-0.2 + i * 0.197, 0.278, 0.005, 0.177, 0.043, color),
      repeat(4, (j) => panel(-0.2 + i * 0.197, 0.068 + j * 0.05, 0.005, 0.16, 0.012, zinc)),
    )),
    panel(0.23, 0.36, 0.005, 0.11, 0.27, limestone),
  );
  const face = merge(
    panel(-0.055, 2.45, 0, 0.82, 0.72, blue),
    repeat(3, (i) => panel(-0.145, 2.52 + 0.08 * i, 0.005, 0.44 - i * 0.034, 0.02, white)),
    // The entrance number, high enough to be read over a parked car.
    repeat(3, (i) => panel(0.223, 2.837 + 0.12 * i, 0.006, 0.142, 0.037, white)),
    panel(0.275, 2.841, 0.01, 0.038, 0.253, white),
    ...["farm.hedge", "port.sea", gold].map((color, i) => merge(
      panel(-0.054, 1.717 + 0.115 * i, 0, 0.82, 0.096, color),
      panel(-0.263, 1.751 + 0.115 * i, 0.006, 0.258, 0.022, white),
      arrow.scale([i === 0 ? -1 : 1, 1, 1]).translate([0.284, 1.765 + 0.115 * i, 0.01]),
    )),
    plan.translate([-0.062, 0.642, 0.008]),
  );
  return merge(
    block(0, 0, 0, 0.949, 3.17, 0.127, zinc),
    block(0, 0, 0, 0.962, 0.22, 0.151, limestone),
    block(0.418, 0, 0, 0.121, 3.183, 0.158, blue),
    face.translate([0, 0, 0.067]), face.rotateY(Math.PI).translate([-0.11, 0, -0.067]),
  );
}

function memorial() {
  // The G follows the slope of the polished face. The plinth is 4 × 6 m,
  // the pyramid is 1.6 m high, and the twelve steel markers have slanted tops.
  const letter = new Mesh();
  const point = (angle, radius) => {
    const x = radius * Math.cos(angle), y = 0.57 + radius * Math.sin(angle);
    return [x, y, 0.958 - y * 0.95 / 1.6];
  };
  for (let i = 0; i < 18; i++) {
    const a = (i + 2) * Math.PI / 10, b = a + Math.PI / 10;
    letter.quad(point(a, 0.314), point(a, 0.353), point(b, 0.353), point(b, 0.314), iron);
  }
  const post = (i) => cylinder({ radius: 0.056, height: 0.48 - i * 0.056, sides: 8, color: zinc, top: "chrome.light" })
    .map(([x, y, z]) => [x, y ? y - z * 0.8 : 0, z]);
  return merge(
    repeat(6, (i) => repeat(4, (j) => block(j - 1.5, 0, i - 2.5, 0.998, 0.05, 0.998,
      (i + j) % 2 ? "port.concrete" : "port.slab"))),
    box({ at: [0, 0.05, -1.23], size: [1.9, 1.6, 1.9], topScale: 0, color: slate }),
    letter.translate([0, 0.05, -1.23]),
    block(0.318, 0.602, -0.616, 0.108, 0.036, 0.044, iron),
    repeat(6, (i) => sides.map((s) => post(i).translate([i * 0.477 - 1.526, 0.05, 0.94 + s * 0.285]))),
    cylinder({ at: [1.413, 0.05, 0.94], radius: 0.4, height: 0.05, sides: 16, color: zinc, top: "chrome" }),
  );
}

function bicycle(color) {
  // Open wheel rims let the ground show through even in a row of bikes.
  const rim = lathe([[0.332, -0.024], [0.332, 0.024], [0.286, 0.024], [0.286, -0.024], [0.332, -0.024]],
    { sides: 10, rotation: Math.PI / 10, color: iron }).map(([x, y, z]) => [x, -z, y]);
  const wheel = merge(rim, repeat(3, (i) => {
    const x = 0.297 * Math.cos(i * Math.PI / 3), y = 0.297 * Math.sin(i * Math.PI / 3);
    return beam([-x, -y, 0], [x, y, 0], { width: 0.013, color: zinc });
  }));
  const rear = [-0.545, 0.332, 0], front = [0.545, 0.332, 0];
  const seat = [-0.19, 0.84, 0], crank = [-0.06, 0.282, 0], fork = [0.363, 0.849, 0];
  return merge(
    wheel.translate(rear), wheel.translate(front),
    beam(crank, [-0.11, 0.012, -0.175], { width: 0.026, color: iron }),
    ...[[rear, crank], [rear, seat], [crank, seat], [crank, fork], [seat, fork], [front, fork]]
      .map(([a, b]) => beam(a, b, { width: 0.047, color })),
    block(-0.19, 0.84, 0, 0.23, 0.072, 0.162, iron),
    block(0.363, 0.838, 0, 0.037, 0.158, 0.037, iron),
    block(0.363, 0.984, 0, 0.045, 0.045, 0.553, iron),
  );
}

function cycleShelter() {
  const arch = [[-1.11, 0], [-0.6, 0.231], [0, 0.312], [0.6, 0.231], [1.11, 0]];
  const roof = prism([...arch, ...arch.toReversed().map(([x, y]) => [x, y - 0.054])],
    { length: 4.74, color: "chrome.light", ends: iron });
  return merge(
    sides.map((s) => merge(
      roof.translate([s * 1.135, 2.658, 0]),
      block(s * 2.25, 2.51, 0, 0.105, 0.176, 4.82, green),
      block(0, 2.37, s * 2.24, 4.59, 0.19, 0.151, green),
      block(0, 2.416, s * 2.328, 1.76, 0.082, 0.042, white),
      sides.map((t) => block(s * 0.293, 0, t * 2.24, 0.119, 2.39, 0.12, green)),
      beam([-0.29, 0.11, s * 2.26], [0.29, 1.21, s * 2.26], { width: 0.041, color: iron }),
      beam([0.29, 1.21, s * 2.26], [-0.29, 2.39, s * 2.26], { width: 0.041, color: iron }),
    )),
    block(0, 2.529, 0, 0.19, 0.168, 4.8, green),
    sides.map((s) => block(0, 0, s * 1.407, 0.088, 0.643, 0.085, green)),
    block(0, 0.633, 0, 0.101, 0.063, 2.916, green),
    bicycle("port.sea").translate([-1, 0, 1.15]),
    bicycle("coast.red").rotateY(Math.PI).translate([1, 0, -0.88]),
  );
}

function studyTable() {
  const timber = "trunk";
  return merge(
    repeat(5, (i) => block(0, 0.725, (i - 2) * 0.145, 1.928, 0.052, 0.136, timber)),
    sides.map((s) => merge(
      block(0, 0.426, s * 0.643, 1.934, 0.055, 0.272, timber),
      block(s * 0.693, 0.323, 0, 0.107, 0.105, 1.53, wood),
      block(s * 0.693, 0.64, 0, 0.126, 0.089, 0.675, wood),
      sides.map((t) => beam([s * 0.693, 0.023, t * 0.519], [s * 0.693, 0.705, t * 0.166],
        { width: 0.098, color: wood, ends: wood })),
    )),
    block(-0.29, 0.777, 0.166, 0.36, 0.021, 0.239, zinc),
    merge(
      block(0, 0, 0, 0.364, 0.241, 0.019, iron),
      panel(0, 0.019, 0.012, 0.329, 0.206, "glazing"),
      panel(-0.038, 0.06, 0.015, 0.147, 0.13, white),
      repeat(3, (i) => panel(-0.047, 0.092 + i * 0.025, 0.019, 0.081 + i * 0.014, 0.009, zinc)),
    ).map(([x, y, z]) => [x - 0.29, 0.789 + y, z + 0.049 - 0.28 * y]),
    block(0.363, 0.777, -0.096, 0.321, 0.052, 0.222, blue),
    block(0.365, 0.829, -0.096, 0.308, 0.043, 0.212, white),
    block(0, 0, 0, 0.27, 0.049, 0.203, gold).rotateY(-0.28).translate([0.394, 0.872, -0.084]),
    cylinder({ at: [-0.638, 0.777, 0.062], radius: 0.04, radiusTop: 0.054, height: 0.119, color: "coast.red", top: wood }),
  );
}

export const solboschSquare = [
  { id: "wayfinder", name: "Borne du Solbosch", build: wayfinder },
  { id: "group-g", name: "Square Groupe G", build: memorial },
  { id: "cycle-shelter", name: "Abri à vélos du Solbosch", build: cycleShelter },
  { id: "study-table", name: "Table d’étude en plein air", build: studyTable },
];

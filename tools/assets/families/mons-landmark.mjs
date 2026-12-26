// Street elevations face +z. These are separate flight meshes: keep the
// outlines of the gallery studies and draw masonry details as flat panels.
import { Mesh, beam, box, cylinder, lathe, merge, prism, repeat } from "../modeling/index.mjs";
import {
  arcade, block, brick, copper, cream, glass, gold, hippedDormer, iron, lancet, limestone,
  panel, pediment, saddle, sides, slate, stone, wine, zinc,
} from "../belgium/masonry.mjs";

export const DEFAULTS = { kind: "station" };
const white = "chrome.light";
const quarter = Math.PI / 2;

// The ends of the bridge use the same section as its straight part. The
// ring of glass over the stairs extends beyond the deck like a spread fan.
function stationBridge() {
  const section = [
    [0, 10, slate], [17, 10, "chrome"], [20, 13, glass], [25, 24, white],
    [25, 25.5, white], [5, 33, "port.rib"], [0, 35],
  ];
  const wall = new Mesh(), end = new Mesh();
  const radial = (i, r, y) => [r * Math.cos(i * Math.PI / 8), y, 62 + r * Math.sin(i * Math.PI / 8)];
  for (let k = 1; k < section.length; k++) {
    const [r, y, color] = section[k - 1], [t, h] = section[k];
    wall.quad([r, y, -62], [t, h, -62], [t, h, 62], [r, y, 62], color);
    for (let i = 0; i < 8; i++) {
      end.quad(radial(i, r, y), radial(i, t, h), radial(i + 1, t, h), radial(i + 1, r, y), color);
    }
  }
  for (let i = 0; i < 10; i++) {
    const z = (i - 4.5) * 12.4;
    for (const sign of sides) {
      const tip = z + sign * 6;
      wall.quad([20.2, 13, z - 0.6], [25.2, 24, tip - 0.6],
        [25.2, 24, tip + 0.6], [20.2, 13, z + 0.6], white);
    }
    wall.quad([5, 33.25, z + 0.44], [5, 33.25, z - 0.44], [0, 35.25, z - 0.44], [0, 35.25, z + 0.44], white);
  }
  const rim = (i) => {
    const [x, y, z] = radial(i, 30, 25);
    return [x, y + (z - 62) * 0.12, 62 + (z - 62) * 1.53];
  };
  const lower = ([x, y, z]) => [x, y - 1.45, z];
  for (let i = 0; i < 8; i++) {
    const a = radial(i, 25, 24), b = radial(i + 1, 25, 24), c = rim(i + 1), d = rim(i);
    end.quad(a, b, c, d, "chaser.canopy").quad(d, c, b, a, glass)
      .quad(lower(d), d, c, lower(c), white);
  }
  const entrance = merge(
    end,
    repeat(9, (i) => beam(radial(i, 25, 24), rim(i), { width: 1.5, color: white })),
    block(0, 0, 74, 20, 13.2, 15, iron),
    panel(0, 12, 82.4, 18, 10, glass),
    prism([[80, 0], [106, 0], [84, 13], [80, 13]], { length: 22, color: limestone })
      .rotateY(-quarter),
    repeat(5, (i) => panel(0, 2.3 * i + 1, 0, 20, 0.62, "chrome")
      .map(([x, y]) => [x, y, 106.3 - y * 22 / 13])),
    [-10, 0, 10].map((x) => beam([x, 13, 84], [x, 0, 106], { width: 1.1, color: white })),
  );
  return merge(wall, wall.scale([-1, 1, 1]), entrance, entrance.rotateY(Math.PI));
}

function station() {
  const platform = merge(
    block(0, 0, 0, 184, 1.3, 10, stone),
    block(0, 8, 0, 184, 0.94, 10.8, white),
    block(0, 1.3, 0, 28, 9.3, 4, "chrome"),
    sides.map((s) => box({ size: [1.6, 6.8, 2], at: [s * 68, 1.3, 0], color: zinc, top: false })),
  );
  const train = merge(
    block(0, 0, 0, 184, 0.47, 5.5, slate),
    block(0, 0.5, 0, 127, 6.5, 4.8, white),
    block(0, 2.85, 0, 128, 2.95, 4.92, iron),
    sides.map((s) => [
      block(s * 64, 0.84, 0, 3.2, 5.18, 4.8, "obstacle.yellow"),
      panel(0, 3.2, 65.8, 4, 2.44, glass).rotateY(s * quarter),
      repeat(6, (i) => panel((i - 2.5) * 20, 0.9, 2.53, 2.4, 5.15, "coast.red")).scale([1, 1, s]),
    ]),
  );
  return merge(
    stationBridge(),
    repeat(5, (i) => platform.translate([0, 0, (i - 2) * 23])),
    train.translate([0, 0, 34.5]),
  );
}

function windows(columns, rows, pitch, floor, color = glass) {
  return repeat(columns, (i) => repeat(rows, (level) =>
    panel((i - (columns - 1) / 2) * pitch, (level + 0.19) * floor, 0.18, pitch * 0.54, floor * 0.62, color)));
}

function belfry() {
  const clock = cylinder({ radius: 3.08, height: 0.18, sides: 12, color: iron, top: cream })
    .map(([x, y, z]) => [x, 35.7 - z, y + 6.53]);
  const face = merge(
    clock,
    panel(0, 35.7, 6.81, 0.4, 2.4, iron),
    panel(0.86, 35.5, 6.83, 1.88, 0.4, iron),
    lancet(0, 43.5, 6.66, 6.3, 7.7, iron),
    [0.2, 9, 24].map((y) => lancet(0, y, 6.65, 3.56, 6.91, iron)),
    panel(5.41, 0, 6.75, 1.56, 52.56, cream),
    panel(-5.41, 0, 6.75, 1.56, 52.56, cream),
    lathe([[1.25, 53], [1.73, 56.6], [0, 60.5]], { at: [5.26, 0, 5.26], sides: 5, color: slate }),
  );
  const tower = merge(
    block(0, 0, 0, 13, 53, 13, stone),
    [1, 19.8, 40.3, 52.5].map((y) => block(0, y - 1, 0, 15.4, 1.28, 15.4, limestone)),
    repeat(4, (i) => face.rotateY(i * quarter)),
    box({ at: [0, 52.7, 0], size: [15.3, 7, 15.3], topScale: 0.35, color: slate }),
    lathe([[2.6, 59], [3.3, 61], [4.23, 64.5], [4.1, 67], [2.4, 73],
      [2, 76.5], [3, 77], [0.4, 82], [0, 87]], {
      sides: 8, color: (_, band) => band === 7 ? gold : band === 4 ? iron : slate,
    }),
    panel(0.98, 84, 0, 3.2, 1.4, gold), panel(-0.98, 84, 0, 3.2, 1.4, gold).rotateY(Math.PI),
  );
  const hall = merge(
    block(0, 0, -7.5, 33, 19.5, 15, stone),
    saddle(33.3, 15.6, 9.25, brick).translate([0, 19.5, -7.5]),
    repeat(10, (i) => [
      lancet((i - 4.5) * 3.31, 10, 0.14, 2.38, 6.7, iron),
      Math.abs(i - 4.5) > 1 && lancet((i - 4.5) * 3.31, 1.6, 0.14, 2.38, 6.05, glass),
    ]),
    lancet(0, 0, 0.15, 5.96, 8.3, iron),
    repeat(4, (i) => hippedDormer((i - 1.5) * 7.7, 19.5, 0.3, 2.4, zinc)),
    panel(0, 9.38, 0.15, 33, 0.47, cream),
    repeat(11, (i) => panel((i - 5) * 3.24, 10, 0.19, 0.4, 9, cream)),
    [iron, gold, "coast.red"].map((color, i) => panel(i - 1, 7.54, 1.86, 1, 2.1, color)),
    block(0, 8.61, 0.7, 8.2, 1.26, 2, limestone),
    lathe([[3, 24], [3, 34], [4, 35], [2.6, 35.7], [2.6, 40], [4, 41], [0, 44]], {
      at: [0, 0, -7.5], sides: 6, color: (_, band) => band === 3 ? iron : copper,
    }),
    cylinder({ at: [0, 43.6, -7.5], height: 5, radius: 0.41, radiusTop: 0, color: gold, sides: 4 }),
  );
  return merge(
    tower.translate([-28, 0, 1]), hall.translate([5, 0, 0]),
    house(16, brick, true).translate([-46, 0, 0]),
    sides.map((s) => windows(4, 3, 3.3, 5, glass).rotateY(s * quarter).translate([s * 51 - 1.5, 0, -8])),
    house(14, cream, false).translate([29, 0, 0]),
    house(16, wine, true).translate([43, 0, 0]),
  ).scale(1.5);
}

function house(h, color, gable) {
  return merge(
    block(0, 0, -8, 13, h, 16, color),
    gable ? [
      pediment(13, 8.65, slate, 16).translate([0, h, -8]),
      prism([[-6.5, 0], [-6.5, 3], [-3.5, 5], [-2.4, 8], [0, 10],
        [2.4, 8], [3.5, 5], [6.5, 3], [6.5, 0]], { length: 0.7, at: [0, h, 0], color }),
      lancet(0, h + 1.1, 0.48, 2, 4.2, iron),
    ] : [
      saddle(13, 16.5, 6, brick).translate([0, h, -8]),
      sides.map((s) => hippedDormer(s * 3.4, h, 0.08, 2.1, zinc)),
    ],
    windows(3, 3, 4.17, h / 3, iron),
    [1, 2, 3].map((i) => panel(0, i * h / 3 - 0.35, 0.43, 12.9, 0.42, color === cream ? stone : cream)),
    block(0, 3.92, 0.86, 12.9, 0.51, 2.21, color === cream ? wine : gold),
    panel(0, 0, 0.33, 2.85, 3.91, iron),
  );
}

function houses() {
  return merge(
    [brick, "farm.straw", wine, cream, "port.faded", stone, "facade.blue", brick].map((color, i) =>
      merge(
        house(15 + i * 7 % 4, color, i % 3 !== 1),
        windows(3, 3, 4, 4.9).rotateY(Math.PI).translate([0, 0, -16]),
        block(0, 19, -8, 1.6, 6, 1.6, wine),
      ).translate([i * 13.12, 0, i % 2])),
    sides.map((s) => windows(4, 3, 3.7, 5).rotateY(s * quarter).translate([45.92 + s * 52.42, 0, -7.5])),
  ).scale(1.79);
}

// Rue de Houdain: the nine openings in the college lead under the ivy.
// Leave the central lawn clear from the street up to the entrance door.
function polytech() {
  const ivy = "belgium.ivy";
  const wing = (levels, wall, end) => {
    const h = 4.1 * levels;
    const bays = windows(13, levels, 3.2, 4.1, iron);
    return merge(
      block(0, 0, -6.5, 43, h, 11, wall),
      saddle(43.5, 12.35, 5, brick).translate([0, h, -6.5]),
      bays.rotateY(Math.PI).translate([0, 0, -12]),
      windows(3, levels, 3.55, 4.1, iron).rotateY(end * quarter).translate([end * 21.6, 0, -6]),
    );
  };
  const courtWindows = merge(
    windows(9, 3, 3.3, 4.1, glass),
    repeat(3, (i) => panel(0, i * 4.1 + 0.55, 0.26, 29.7, 0.31, cream)),
  );
  const left = merge(
    wing(4, brick, -1), arcade(9, 3.34, 4.1, 0.67, 1, limestone),
    block(0, 4.1, -0.5, 30, 12.3, 1.4, ivy),
    courtWindows.translate([0, 4.1, 0.2]),
    sides.map((s) => block(s * 18.24, 0, -0.5, 6.43, 16.4, 1.46, brick)),
    panel(0, 0, -0.85, 30, 4.1, iron),
    repeat(5, (i) => hippedDormer((i - 2) * 7.5, 16.4, -0.2, 2.12, zinc)),
    block(0, 19.8, -6.5, 3.5, 2.8, 3.5, limestone),
    lathe([[2.3, 22.4], [1.73, 23.2], [1.73, 26], [2.26, 26.4], [0, 31.4]],
      { sides: 6, color: (_, band) => band === 1 ? copper : "farm.fir", at: [0, 0, -6.5] }),
  );
  const right = merge(
    wing(2, wine, 1), windows(7, 2, 3.6, 4.1, glass).translate([0, 0, -1]),
    windows(3, 1, 3.55, 4.1, iron).rotateY(quarter).translate([21.6, 8.2, -6]),
    sides.map((s) => [
      block(s * 17.45, 0, -5.8, 8.19, 12.4, 12.7, brick),
      saddle(8.43, 13, 4.09, wine).translate([s * 17.45, 12.4, -5.8]),
      windows(2, 3, 3.85, 4.1, iron).translate([s * 17.45, 0, 0.55]),
      windows(2, 2, 3.85, 4.1, glass).rotateY(Math.PI).translate([s * 17.45, 4.1, -12.15]),
    ]),
  );
  return merge(
    left.rotateY(quarter).translate([-15.5, 0, 21.5]),
    right.rotateY(-quarter).translate([15.5, 0, 21.5]),
    block(0, 0, -5.25, 55, 12.3, 10.5, brick),
    saddle(55.2, 11.1, 4.67, wine).translate([0, 12.3, -5.25]),
    panel(0, 0, 0.1, 30.7, 12, ivy), courtWindows.translate([0, 0, 0.1]),
    block(0, 0, 0.7, 3.64, 15.3, 1.2, brick),
    panel(0, 0, 1.42, 2.52, 4.1, iron),
    pediment(4.5, 1.62, stone, 2.1).translate([0, 15.3, 0.69]),
    sides.map((s) => [12, 28].map((z) => block(s * 7, 0, z, 10, 0.45, 13, "farm.grass"))),
    block(0, 0, 47, 4, 2.5, 3, limestone),
    sides.map((s) => cylinder({ radius: 0.84, height: 2.6, sides: 4, at: [s * 0.89, 2.5, 47], color: copper })),
  ).scale(2);
}

// The two residential slabs of the cité Houzeau are joined by a narrower
// stairwell. Step the twelve balcony bays out towards the middle of each.
function housingWing() {
  const edge = (i) => 17.45 - 0.06 * (i - 5.5) ** 2;
  const facade = new Mesh();
  for (let i = 0; i < 12; i++) {
    const a = (i - 6) * 3.2, b = a + 3.2, z = edge(i);
    facade.quad([a, 3.8, z], [b, 3.8, z], [b, 37.4, z], [a, 37.4, z], i % 4 ? glass : "glazing");
    facade.quad([a, 37.4, z], [b, 37.4, z], [b, 37.4, 15], [a, 37.4, 15], zinc);
  }
  return merge(
    block(0, 0, 11.4, 38.4, 37.4, 7.2, iron),
    repeat(13, (i) => {
      const depth = Math.max(edge(i), edge(i - 1)) + 0.34 - 14.8;
      return box({ at: [(i - 6) * 3.2, 0, 14.8 + depth / 2], size: [0.61, 37.6, depth], color: wine });
    }),
    repeat(12, (i) => sides.map((s) => {
      const y = 3.8 + i * 2.8;
      return new Mesh()
        .quad([-19.2, y, 16.26], [-9.6, y, 17.32], [-9.6, y + 0.74, 17.32], [-19.2, y + 0.74, 16.26], white)
        .quad([-9.6, y, 17.32], [0, y, 17.78], [0, y + 0.74, 17.78], [-9.6, y + 0.74, 17.32], white)
        .scale([s, 1, 1]);
    })),
    sides.map((s) => merge(
      panel(0, 3.8, 19.28, 4.3, 32, glass),
      repeat(12, (i) => panel(0, 3.8 + i * 2.8, 19.38, 4.3, 0.42, "glazing")),
    ).rotateY(s * quarter).translate([0, 0, 10.53])),
    repeat(12, (i) => panel(0, 3.8 + i * 2.8, -7.68, 38.3, 0.42, zinc).rotateY(Math.PI)),
    block(0, 37.38, 11.4, 38.75, 0.36, 7.9, limestone),
    cylinder({ at: [0, 37.4, 11.35], radius: 4, height: 2.9, sides: 8, color: glass, top: white })
      .scale([2, 1, 1]),
  );
}

function houzeau() {
  const wing = housingWing();
  const canteen = merge(
    block(0, 0, 0, 17, 1.4, 23, wine),
    block(0, 1.4, 0, 17.1, 3.6, 23.5, glass),
    block(0, 5, 0, 18, 0.8, 24.5, cream),
    block(-1, 5.8, 0, 1.4, 1.3, 14.4, zinc),
    repeat(7, (i) => panel((i - 3) * 2.64, 1.4, 11.85, 0.34, 3.58, iron)),
  );
  return merge(
    wing, wing.rotateY(Math.PI).translate([2.84, 0, 0]),
    block(1.48, 0, 0, 6.5, 39.16, 16.4, glass),
    block(4.63, 0, 0, 3.26, 44, 5.41, brick),
    repeat(12, (i) => block(1.48, 3.8 + i * 2.8, 0, 6.79, 0.4, 15.9, zinc)),
    block(17.88, 0, -6.3, 7.26, 37.8, 4.32, wine),
    block(-27.9, 0, 10.91, 18.45, 5.07, 8.52, brick),
    canteen.rotateY(-0.29).translate([-29.8, 0, 23.53]),
    block(-41.58, 0, 3.7, 11.9, 5, 9.02, glass),
    block(-47, 4.9, 3.8, 22, 0.67, 9.5, cream),
    block(-53, 5.47, 4.7, 9.5, 4.15, 5.5, brick),
    panel(-53, 6.35, 7.65, 6.1, 2.13, iron),
    sides.map((s) => panel(-41.58 + s * 2.19, 0.7, 8.38, 3.77, 3.25, iron)),
    block(-57.4, 0, 3.8, 0.7, 5.1, 8.4, stone),
  ).scale(1.72);
}

// Sainte-Waudru in profile, with projecting chapel roofs and flying buttresses.
function church() {
  const aisle = merge(
    lancet(0, 2.1, 14.7, 4.1, 9.6, iron), lancet(0, 17.7, 6.7, 4.4, 8.7, glass),
    pediment(6.5, 3.9, slate, 8.7).translate([0, 13.35, 10.67]),
  );
  const bay = merge(
    aisle, aisle.scale([1, 1, -1]),
    panel(0, 2.1, 14.82, 0.4, 8.6, stone),
    box({ size: [1, 18, 2.5], at: [3.25, 0, 14.66], color: stone }),
    beam([3.25, 24.3, 6.4], [3.25, 17.2, 14.9], { width: 0.94, depth: 2.1, color: stone }),
  );
  const transept = merge(
    lancet(0, 8, 16.23, 8.75, 16.8, glass),
    [-2, 0, 2].map((x) => panel(x, 8, 16.41, 0.47, 14, limestone)),
    lancet(0, 0, 16.21, 4.8, 7, iron),
    sides.map((s) => [
      block(s * 6.3, 0, 16.1, 1.72, 30, 2.3, stone),
      box({ size: [2, 5, 2], at: [s * 6.3, 30, 16.1], color: zinc, topScale: 0 }),
    ]),
  );
  const portal = merge(
    block(0, 0, 0, 21, 30.25, 9, stone),
    saddle(21.3, 9.5, 4.8, limestone).translate([0, 30.25, 0]),
    lancet(0, 13.4, 4.64, 7.1, 14.2, iron), lancet(0, 0, 4.59, 9.62, 11.5, glass),
    sides.map((s) => block(s * 6.1, 0, 4.4, 2.8, 32, 3.8, limestone)),
  );
  return merge(
    block(3, 0, 0, 84, 13.35, 29, limestone),
    block(3, 0, 0, 84, 27.1, 13, limestone),
    saddle(84.6, 13.8, 10, stone).translate([3, 27.1, 0]),
    block(0, 0, 0, 13, 27.15, 32, limestone),
    pediment(13.45, 9.85, slate, 32.6).translate([0, 27.15, 0]),
    lathe([[2.41, 33.65], [2.2, 38], [1.56, 40.2], [0, 48.51]], { sides: 6, color: slate }),
    transept, transept.rotateY(Math.PI),
    repeat(5, (i) => bay.translate([-9.75 - i * 6.5, 0, 0])),
    repeat(6, (i) => bay.translate([9.75 + i * 6.5, 0, 0])),
    repeat(5, (i) => merge(
      lancet(0, 2.1, 14.25, 4.1, 9.6, iron),
      pediment(6.5, 3.9, slate, 8.6).translate([0, 13.52, 10.4]),
    ).rotateY(-i * Math.PI / 4).translate([-39, 0, 0])),
    portal.rotateY(quarter).translate([48.5, 0, 0]),
    cylinder({ at: [-39, 0, 0], radius: 14.56, height: 13.52, color: limestone, top: slate }),
    cylinder({ at: [-39, 0, 0], radius: 6.65, height: 27.1, color: stone }),
    cylinder({ at: [-39, 27.1, 0], radius: 6.97, height: 10, radiusTop: 0, color: slate }),
  ).scale(1.58);
}

export function build(params) {
  const { kind } = { ...DEFAULTS, ...params };
  const make = { station, belfry, houses, polytech, houzeau, church };
  if (!Object.hasOwn(make, kind)) throw new Error(`mons-landmark: unknown kind ${kind}`);
  const model = make[kind]();
  const { min, max } = model.bounds();
  return model.translate([-(min[0] + max[0]) / 2, -min[1], -(min[2] + max[2]) / 2]);
}

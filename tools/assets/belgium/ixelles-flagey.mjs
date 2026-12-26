// The long windows run continuously round the two bows facing the ponds.
// Stack the brick and glass courses edge to edge to keep the silhouette clean.
import { box, cylinder, extrude, lathe, merge, repeat } from "../modeling/index.mjs";
import { block, clock, cream, glass, iron, limestone, panel, stone, zinc } from "./masonry.mjs";

const ochre = "scaffold.plank";

export function footprint(overhang, sections = 4) {
  const corner = (sign) => Array.from({ length: sections + 1 }, (_, i) => {
    const a = i * Math.PI / (2 * sections);
    return [sign * (27 + (6 + overhang) * Math.cos(a)), 29 + (6 + overhang) * Math.sin(a)];
  });
  return [
    [-33 - overhang, -35 - overhang], ...corner(-1), ...corner(1).reverse(), [33 + overhang, -35 - overhang],
  ];
}

function mullions(count, span, y, height, z, split = false) {
  return merge(
    repeat(count + 1, (i) => panel((i / count - 0.5) * span, y, z + 0.05, 0.34, height, y ? iron : stone)),
    split && repeat(count, (i) => panel(((i + 0.5) / count - 0.5) * span, y, z + 0.05, 0.1, height, iron)),
    panel(0, y + height * 0.69, z + 0.08, span, 0.1, iron),
  );
}

function ribbon(y, height, color) {
  return merge(
    extrude(footprint(0), { at: [0, y, 0], height, color, top: false }),
    mullions(14, 54, y, height, 35, true),
    [-1, 1].map((s) => mullions(16, 64, y, height, 33).rotateY(s * Math.PI / 2).translate([0, 0, -3])),
    mullions(12, 65, y, height, 35).rotateY(Math.PI),
  );
}

// The highest three glazed storeys recede. The staff rises at the inside
// edge of the stack, with the last drum tucked up against it.
export function turret(storeys, sides = 16) {
  const profile = [[4.8, 0]];
  for (let i = 0; i < storeys; ++i) {
    const radius = 4.8 - 0.31 * i;
    profile.push([radius, i * 3.55 + 1.94], [radius, (i + 1) * 3.55]);
  }
  profile.push([0, storeys * 3.55]);
  return lathe(profile, {
    sides: 16,
    color: (i, band) => band === 2 * storeys ? zinc : band % 2 ? ochre : i % 4 === 0 ? iron : glass,
  });
}

function entrance() {
  const bow = [[-3.5, 0], [-3, 1.4], [0, 2], [3, 1.4], [3.5, 0]];
  return merge(
    block(0, 0, 0.15, 7.6, 4.5, 1.3, iron),
    extrude(bow, { height: 20.5, at: [0, 4, 0], color: glass, top: zinc }),
    repeat(5, (i) => extrude(bow, { height: 1.45, at: [0, 6.9 + 3.7 * i, 0.14], color: ochre })),
    [-1, 1].map((s) => [
      block(s * 3.26, 4, 0.6, 0.64, 21, 1.8, stone),
      block(s * 1.22, 4, 1.79, 0.41, 20.3, 0.6, cream),
    ]),
    extrude(bow, { height: 0.58, at: [0, 3.68, -0.07], color: limestone, bottom: zinc }).scale([1.3, 1, 2]),
    cylinder({ at: [2.4, 24.36, 0.31], height: 6.6, radius: 0.12, color: zinc }),
    [iron, "farm.wheat", "port.ship"].map((color, i) =>
      block(1.92 - 0.96 * i, 29.04, 0.31, 0.96, 1.91, 0.09, color)),
  );
}

export function flagey() {
  const courses = footprint(0);
  return merge(
    ribbon(0, 4.2, "cimes.darkglass"),
    extrude(footprint(1.28), { at: [0, 3.63, 0], height: 0.44, color: zinc, top: limestone, bottom: stone }),
    repeat(5, (i) => {
      const y = 4.2 + i * 3.76;
      return [
        extrude(courses, { at: [0, y, 0], height: 1.57, color: ochre, top: false }),
        ribbon(y + 1.57, 2.19, glass),
      ];
    }),
    extrude(footprint(0.54), { at: [0, 19.13, 0], height: 0.45, color: limestone, bottom: zinc }),
    extrude(courses, { at: [0, 23, 0], height: 1.65, color: ochre, top: zinc }),
    clock(0.97, cream, iron, iron).translate([-21.2, 23.86, 35.05]),
    // Main doors under the two-storey portico. Red café screens follow the canopy.
    block(-3.2, 0, 35.18, 8, 11.6, 0.56, glass),
    [-1, 1].map((s) => [
      block(-3.2 + s * 4.25, 0, 35.91, 0.88, 12.35, 2.4, stone),
      block(-3.2 + s * 1.46, 0, 35.56, 0.3, 11.7, 0.32, iron),
      block(16 * s, 0, 35.42, 12, 1.18, 1.1, "port.ship"),
    ]),
    block(-3.2, 3.62, 36.32, 11.3, 0.63, 3.6, limestone),
    block(-3.2, 11.62, 36.1, 10.1, 0.76, 2.83, stone),
    entrance().rotateY(-Math.PI / 2).translate([-33, 0, 17]),
    turret(4).translate([-27, 24.65, 29]), turret(1).translate([27, 24.65, 29]),
    lathe([[1.09, 24.65], [1.09, 45], [1.52, 45], [1.52, 45.52], [0.24, 45.52], [0.24, 53], [0, 53]], {
      at: [-23.14, 0, 26.6], sides: 8, color: (i, band) => band ? zinc : i % 2 ? stone : iron,
    }),
    // Raised studio volume and recessed top floor along the square.
    box({ size: [32, 4.1, 42], at: [0, 24.65, -1.5], topScale: 0.86, color: iron, top: "cimes.graphite" }),
    block(-25, 24.65, -5, 14, 2.45, 50, glass),
    block(-25, 27.1, -5, 14.5, 1.4, 50.55, ochre),
    mullions(12, 49, 24.65, 2.45, 32).rotateY(-Math.PI / 2).translate([0, 0, -5]),
    repeat(4, (i) => block(23.8, 24.65, -24 + 11 * i, 8.6, 1.25, 5, "rooftop")),
  );
}

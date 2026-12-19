/**
 * Pieces the crafts of the hangar share (C33): rounded sections for a
 * fuselage, wheels, bars and drums along x or z, a part's blade. Not a
 * family: the craft families (craft-biplane, craft-helicopter,
 * craft-flying-wing, craft-sketch) build from them.
 *
 * Metres, y up, nose towards +z.
 */
import { box, cylinder, lathe } from "../modeling/index.mjs";

/**
 * A rounded section of a fuselage at `z` for loft(): `sides` points round an
 * ellipse of width `w` and height `h` centred at height `y`, a flat side
 * (not a corner) on top.
 */
export function round(z, w, h, y, sides = 10) {
  return {
    z,
    points: Array.from({ length: sides }, (_, k) => {
      const a = Math.PI / 2 + Math.PI / sides + (2 * Math.PI * k) / sides;
      return [(w / 2) * Math.cos(a), y + (h / 2) * Math.sin(a)];
    }),
  };
}

/** A section shrunk to a point at `z`, height `y` (a nose, a tail), for loft(). */
export const tip = (z, y, sides = 10) => ({ z, points: Array.from({ length: sides }, () => [0, y]) });

/** The side 0 … sides - 1 of a round() section is on top (above its centre). */
export const upper = (k, sides = 10) => Math.sin(Math.PI / 2 + Math.PI / sides + (2 * Math.PI * k) / sides) > 0.05;

/** An upright mesh (built along +y from y = 0) turned to lie along +z, then moved to `at`. */
export const alongZ = (mesh, at = [0, 0, 0]) => mesh.map(([x, y, z]) => [x + at[0], -z + at[1], y + at[2]]);

/** An upright mesh (built along +y from y = 0) turned to lie along +x, then moved to `at`. */
export const alongX = (mesh, at = [0, 0, 0]) => mesh.map(([x, y, z]) => [y + at[0], -x + at[1], z + at[2]]);

/** A drum along z from z0 to z1 (an engine, a float, a pod), centred on x, y. */
export function drumZ({ x = 0, y, z0, z1, radius, radiusEnd = radius, sides = 8, color, ends = color }) {
  return alongZ(cylinder({ radius, radiusTop: radiusEnd, height: z1 - z0, sides, color, top: ends, bottom: ends }), [x, y, z0]);
}

/** A wheel: a tyre (dark drum along x) and a hub in `hub`, its bottom on y = 0 unless `y` says. */
export function wheel({ x, z, radius, width, y = radius, hub = "metal" }) {
  return [
    alongX(cylinder({ radius, height: width, sides: 10, color: "chaser.dark", top: "chaser.dark", bottom: "chaser.dark" }), [x - width / 2, y, z]),
    alongX(cylinder({ radius: radius * 0.45, height: width + 0.12, sides: 6, color: hub, top: hub, bottom: hub }), [x - width / 2 - 0.06, y, z]),
  ];
}

/**
 * A blade of a spinning part from its root (`from` metres out) to its tip
 * (`to`), along +x, `chord` wide (along z), `thickness` thick (along y),
 * centred on y = 0; the last `tipLength` metres in `tipColor`.
 */
export function blade({ from, to, chord, thickness, color, tipColor = color, tipLength = 0 }) {
  const split = to - tipLength;
  const piece = (a, b, c) => box({ size: [b - a, thickness, chord], at: [(a + b) / 2, -thickness / 2, 0], color: c, bottom: c });
  return tipLength > 0 ? [piece(from, split, color), piece(split, to, tipColor)] : [piece(from, to, color)];
}

/** A pointed spinner (a cone along +z from z = 0), on the axis. */
export function spinner({ radius, length, color, sides = 8 }) {
  return alongZ(lathe([[0, -0.01], [radius, 0], [radius * 0.75, length * 0.55], [0, length]], { sides, color }), [0, 0, 0]);
}

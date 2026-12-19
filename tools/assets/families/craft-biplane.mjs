/**
 * craft-biplane — the hangar's biplane (C33): an invented, cartoon
 * barnstormer at the airliner's scale (it must fill the same collision
 * box, decision 2): a round fuselage with an open cockpit, two stacked
 * wings braced by struts and wires, a big cowling, two fat wheels, a
 * rudder with stripes. No real aircraft, air force or marking.
 *
 * `piece` picks what is built:
 *   - "body": the biplane without its propeller;
 *   - "propeller": the propeller and its spinner, spun by the game
 *     (decision 5), built round its axis (+z) through the origin.
 *
 * Livery colours (sRGB hex, crafts.mjs): `body` (fuselage, cowling's
 * back, wheel hubs), `main` (wings, tailplane), `accent` (cowling ring,
 * wing bands, rudder stripes, struts).
 *
 * rig() gives the points the game needs (crafts.mjs turns them into final
 * coordinates): the wing tips for the trails, the hub of the propeller.
 *
 * Metres, wheels on y = 0 (body), nose towards +z.
 */
import { beam, box, extrude, loft, merge, repeat } from "../modeling/index.mjs";
import { blade, drumZ, round, spinner, tip, upper, wheel } from "./craft-shapes.mjs";

export const DEFAULTS = {
  piece: "body", // "body" or "propeller"
  body: "#D7263D", // fuselage
  main: "#F3E9D2", // wings and tailplane
  accent: "#1B2A41", // cowling ring, bands, rudder stripes, struts
};

const AXIS_Y = 6.2; // the fuselage's and the propeller's axis height
const NOSE = 20.4; // the cowling's front
const UPPER = { y: 12.6, span: 44, front: 13.2, back: 5.2, thick: 0.8 }; // upper wing
const LOWER = { y: 3.2, span: 40, front: 12.4, back: 5.2, thick: 0.8 }; // lower wing
const PROP = { radius: 4.9, hubZ: NOSE + 0.25 }; // blade tip radius, hub in front of the cowling

/** A wing of planform half-span `span / 2`, its tips rounded off, in colour bands along x. */
function wing({ y, span, front, back, thick }, p) {
  const half = span / 2, cut = 1.6; // the tips' corners cut off
  const slice = (x0, x1, color) => {
    const corner = (x) => Math.abs(x) > half - cut + 1e-6;
    const f = (x) => (corner(x) ? front - (Math.abs(x) - (half - cut)) : front);
    const b = (x) => (corner(x) ? back + (Math.abs(x) - (half - cut)) * 0.6 : back);
    const xs = [x0, x1];
    const contour = [[xs[0], b(xs[0])], [xs[1], b(xs[1])], [xs[1], f(xs[1])], [xs[0], f(xs[0])]];
    return extrude(contour, { height: thick, at: [0, y, 0], color, top: color, bottom: color });
  };
  // Pieces from the root out; the band near each tip in the accent.
  const stops = [0, half - 6.5, half - 4.5, half - cut, half];
  const colors = [p.main, p.accent, p.main, p.main];
  const right = stops.slice(0, -1).map((x0, i) => slice(x0, stops[i + 1], colors[i]));
  const left = stops.slice(0, -1).map((x0, i) => slice(-stops[i + 1], -x0, colors[i]));
  return merge(right, left);
}

function fuselage(p) {
  const S = 12;
  const sections = [
    tip(-22.6, AXIS_Y + 1.6, S),
    round(-21, 1.6, 2.0, AXIS_Y + 1.3, S),
    round(-12, 3.8, 4.0, AXIS_Y + 0.6, S),
    round(-2, 5.6, 5.6, AXIS_Y + 0.1, S),
    round(8, 6.2, 6.0, AXIS_Y, S),
    round(16.5, 6.4, 6.2, AXIS_Y, S),
    round(17.2, 7.2, 7.0, AXIS_Y, S), // the cowling ring
    round(19.4, 7.0, 6.8, AXIS_Y, S),
    round(NOSE, 4.6, 4.4, AXIS_Y, S),
  ];
  // Body colour, the cowling in the accent; a band of the main colour
  // along the top behind the cockpit.
  const color = (k, j) => (j >= 5 ? p.accent : j === 2 && upper(k, S) ? p.main : p.body);
  return loft(sections, { color, back: p.body, front: "chaser.dark" });
}

function cockpit(p) {
  return merge(
    // The open seat (a dark hole) with a padded rim, the windscreen ahead.
    box({ size: [3.4, 0.5, 4.6], at: [0, AXIS_Y + 2.75, 5.4], color: "chaser.dark", top: "chaser.dark" }),
    box({ size: [4.2, 0.35, 5.4], at: [0, AXIS_Y + 2.6, 5.4], color: p.accent, top: p.accent }),
    extrude([[-1.8, 0], [1.8, 0], [1.4, 0.5], [-1.4, 0.5]], { height: 1.5, at: [0, AXIS_Y + 2.9, 8.4], color: "chaser.canopy", top: "chaser.canopy" }),
    // A pilot's head and goggles (a cartoon touch seen from behind).
    box({ size: [1.5, 1.5, 1.5], at: [0, AXIS_Y + 2.9, 5.0], color: "#6B4A33", top: "#6B4A33", topScale: 0.8 }),
    box({ size: [1.6, 0.4, 0.3], at: [0, AXIS_Y + 3.7, 5.85], color: "obstacle.white" }),
  );
}

function struts(p) {
  const top = UPPER.y, bottom = LOWER.y + LOWER.thick;
  const pairs = [-1, 1].flatMap((s) => [
    // Interplane struts, front and back, and crossed wires between them.
    beam([s * 14, bottom, 11.4], [s * 14.6, top, 12.2], { width: 0.45, color: p.accent }),
    beam([s * 14, bottom, 6.4], [s * 14.6, top, 6.6], { width: 0.45, color: p.accent }),
    beam([s * 14, bottom, 11.2], [s * 14.6, top, 6.8], { width: 0.12, color: "metal" }),
    beam([s * 14, bottom, 6.6], [s * 14.6, top, 12.0], { width: 0.12, color: "metal" }),
    // Flying wires from the fuselage to the struts' tops.
    beam([s * 2.8, AXIS_Y - 1.6, 9.4], [s * 14.3, top, 9.4], { width: 0.12, color: "metal" }),
    // The cabane struts holding the upper wing over the fuselage.
    beam([s * 2.2, AXIS_Y + 2.4, 11.4], [s * 2.8, top, 11.8], { width: 0.4, color: p.accent }),
    beam([s * 2.2, AXIS_Y + 2.4, 7.0], [s * 2.8, top, 6.8], { width: 0.4, color: p.accent }),
  ]);
  return merge(pairs);
}

function tail(p) {
  const fin = extrude([[0, -22.6], [0, -16.4], [5.4, -18.2], [6.6, -21.0], [5.6, -23.4]], { height: 0.5 });
  // Stand the profile up: (x, y, z) of extrude → (thickness, height, z).
  const stand = (mesh) => mesh.map(([u, h, z]) => [0.25 - h, u + AXIS_Y + 1.6, z]);
  const front = (u) => -16.4 - u / 3 - 0.3, back = (u) => -22.6 - u / 7 + 0.3; // inside the fin's edges
  const band = (u0, u1) => [[u0, back(u0)], [u0, front(u0)], [u1, front(u1)], [u1, back(u1)]];
  const stripes = repeat(3, (i) => extrude(band(1.2 + i * 1.6, 2.0 + i * 1.6), { height: 0.6 }));
  return merge(
    stand(fin.paint(p.body)),
    stand(stripes.paint(p.accent)).map(([x, y, z]) => [x + 0.05, y, z]),
    extrude([[-8.4, -22.6], [8.4, -22.6], [8.8, -20.6], [7.2, -17.4], [-7.2, -17.4], [-8.8, -20.6]], {
      height: 0.6, at: [0, AXIS_Y + 1.2, 0], color: p.main, top: p.main, bottom: p.main,
    }),
    // The tail skid.
    beam([0, AXIS_Y + 0.2, -20], [0, 2.2, -21.2], { width: 0.4, color: "metal" }),
  );
}

function gear(p) {
  const axle = 1.9, z = 12.4;
  return merge(
    [-1, 1].map((s) => [
      beam([s * 2.4, AXIS_Y - 2.6, 15.2], [s * 4.6, axle, z], { width: 0.45, color: p.accent }),
      beam([s * 2.4, AXIS_Y - 2.6, 9.6], [s * 4.6, axle, z], { width: 0.45, color: p.accent }),
      wheel({ x: s * 5.2, z, radius: axle, width: 1.1, hub: p.body }),
    ]),
    beam([-4.6, axle, z], [4.6, axle, z], { width: 0.3, color: "metal" }),
  );
}

/** The radial engine's cylinder heads showing in the cowling's mouth. */
const cylinders = () =>
  repeat(7, (i) => {
    const a = Math.PI / 2 + (i * 2 * Math.PI) / 7;
    return drumZ({ x: 2.0 * Math.cos(a), y: AXIS_Y + 2.0 * Math.sin(a), z0: NOSE - 0.5, z1: NOSE + 0.25, radius: 0.55, sides: 6, color: "metal" });
  });

/** Exhaust stubs along the cowling's sides. */
const exhausts = () =>
  [-1, 1].map((s) => repeat(3, (i) => box({ size: [0.5, 0.5, 1.4], at: [s * 3.4, AXIS_Y - 1.6 + i * 0.9, 15.4], color: "chaser.dark", top: "chaser.dark" })));

function body(p) {
  return merge(fuselage(p), cockpit(p), wing(UPPER, p), wing(LOWER, p), struts(p), tail(p), gear(p), cylinders(), exhausts());
}

/** The propeller: two wooden blades with painted tips and a spinner, round +z through the origin. */
function propeller(p) {
  // A blade is built along +x, flat (chord along z): stood up in the disc (chord along y), then turned about z.
  const stand = ([x, y, z]) => [x, z, -y];
  const blades = repeat(2, (i) =>
    merge(blade({ from: 0.6, to: PROP.radius, chord: 0.95, thickness: 0.32, color: "#8B5A2B", tipColor: p.accent, tipLength: 0.7 }))
      .map(stand)
      .map(([x, y, z]) => (i ? [-x, -y, z] : [x, y, z])));
  return merge(blades, spinner({ radius: 1.3, length: 2.4, color: p.body }).translate([0, 0, -0.6]));
}

/** The biplane for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  const p = { ...DEFAULTS, ...params };
  if (p.piece === "body") return body(p);
  if (p.piece === "propeller") return propeller(p);
  throw new Error(`craft-biplane: unknown piece "${p.piece}" (body, propeller)`);
}

/**
 * The points the game needs, in the body's built coordinates: the upper
 * wing's tips (trails: left +x, then right), the explosion's centre, the
 * afterburner's nozzles (left, then right), and
 * per spinning part where its axis goes through the body, the axis
 * (unit), and how fast it turns (radians a second, right-hand rule about
 * the axis: + is clockwise seen from behind for an axis towards +z).
 */
export function rig() {
  const tipAt = (s) => [s * (UPPER.span / 2 - 0.4), UPPER.y + UPPER.thick / 2, (UPPER.front + UPPER.back) / 2 - 1];
  return {
    trails: [tipAt(1), tipAt(-1)],
    explosion: [0, AXIS_Y, 4],
    // The afterburner's flames: out of the cowling's back, low on its sides.
    nozzles: [[3.3, AXIS_Y - 1.5, 16.5], [-3.3, AXIS_Y - 1.5, 16.5]],
    parts: { propeller: { at: [0, AXIS_Y, PROP.hubZ], axis: [0, 0, 1], speed: 16 } },
  };
}

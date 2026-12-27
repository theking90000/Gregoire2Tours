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
import { beam, box, lathe, loft, merge, repeat, tube } from "../modeling/index.mjs";
import { alongZ, blade, drumZ, round, tip, wheel } from "./craft-shapes.mjs";
import { decoratedWing, paintedHalf } from "./craft-paint.mjs";

export const DEFAULTS = {
  pattern: "stripes",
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

function wing({ y, span, front, back, thick }, p) {
  const edge = span / 2;
  const station = (x, cut, h) => [x, y + thick / 2, back + cut * 0.8, front - cut, h];
  return decoratedWing(p, [
    station(0, 0, 1.05), station(edge - 2.4, 0, 0.85),
    station(edge - 1, 0.32, 0.74), station(edge - 0.3, 0.96, 0.6), station(edge, 1.92, 0.25),
  ]);
}

function fuselage(p) {
  const S = 32;
  const sections = [
    tip(-22.6, AXIS_Y + 1.6, S),
    round(-21, 1.6, 2.0, AXIS_Y + 1.3, S),
    round(-12, 3.8, 4.0, AXIS_Y + 0.6, S),
    round(-2, 5.6, 5.6, AXIS_Y + 0.1, S),
    round(8, 6.2, 6.0, AXIS_Y, S),
    round(16.5, 6.4, 6.2, AXIS_Y, S),
    round(17.2, 7.2, 7.0, AXIS_Y, S), // the cowling ring
    round(19.4, 7.0, 6.8, AXIS_Y, S),
    round(20.1, 6.1, 6.0, AXIS_Y, S),
    round(NOSE, 4.6, 4.4, AXIS_Y, S),
  ];
  const color = (k, j) => {
    if (j >= 7) return "chrome";
    if (j >= 5) return p.accent;
    const distance = Math.min(k + 1, S - 1 - k);
    if (j < 4 && distance === 8 - j) return p.main;
    return j === 2 && distance < 3 ? p.accent : p.body;
  };
  return loft(sections, { color, back: p.body, front: "chaser.dark" });
}

function cockpit(p) {
  const rim = Array.from({ length: 25 }, (_, i) => {
    const a = i * Math.PI / 12;
    return [1.73 * Math.cos(a), 8.97, 5 + 2.42 * Math.sin(a)];
  });
  const glass = loft([round(6.6, 3.5, 3.4, 8.9, 20), round(7, 3.3, 2.9, 8.9, 20), tip(7.85, 8.9, 20)],
    { color: "chaser.canopy", back: "glazing.dark" });
  return merge(
    tube(rim, { radius: 0.19, sides: 8, color: p.accent, up: [0, 1, 0] }),
    lathe([[1, 8.82], [0.93, 9.18], [0, 9.18]], { sides: 24, color: "intake.dark" })
      .scale([1.7, 1, 2.36]).translate([0, 0, 5]),
    glass,
    lathe([[0.7, 9], [0.96, 9.5], [0.94, 10.1], [0.81, 10.55], [0.54, 10.8], [0, 10.95]],
      { sides: 20, at: [0, 0, 4.65], color: (k, j) => j === 1 ? p.accent : "#75452D" }),
    [-1, 1].map((s) => drumZ({ x: s * 0.4, y: 9.9, z0: 5.26, z1: 5.62, radius: 0.36, sides: 12, color: "chrome", ends: "chaser.canopy" })),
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
  const rudder = paintedHalf({ ...p, main: p.body, body: p.accent }, [
    [7.6, 0, -22.6, -16.4, 0.72], [11.4, 0, -23.4, -17.3, 0.62],
    [13.2, 0, -23.17, -18.1, 0.54], [14, 0, -22.46, -19.1, 0.48],
    [14.4, 0, -21.46, -20.4, 0.26],
  ]).map(([x, y, z]) => [-y, x, z]);
  return merge(
    rudder,
    decoratedWing({ ...p, pattern: "stripes" }, [
      [0, 7.7, -22.6, -16.9, 0.84], [6.8, 7.7, -22.3, -17.5, 0.72],
      [8.2, 7.7, -21.9, -18.6, 0.51], [8.8, 7.7, -21, -19.8, 0.3],
    ]),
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
    return drumZ({ x: 2.0 * Math.cos(a), y: AXIS_Y + 2.0 * Math.sin(a), z0: NOSE - 0.5, z1: NOSE + 0.25, radius: 0.55, sides: 12, color: "metal" });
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
  // Keep the original eight-sided spinner’s extents and its published pivot.
  const radial = Math.cos(Math.PI / 8) / Math.cos(Math.PI / 16);
  return merge(blades, alongZ(lathe([
    [0, -0.61], [1.3, -0.6], [1.3, -0.1], [1.25, 0.52], [1.08, 1.04], [0.7, 1.54], [0, 1.8],
  ], { sides: 16, color: (k, j) => j === 1 ? "chrome" : p.body }).scale([radial, 1, radial])));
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

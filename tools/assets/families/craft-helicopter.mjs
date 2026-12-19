/**
 * craft-helicopter — the hangar's helicopter (C33): an invented, sleek
 * "dragonfly" at the airliner's scale, as unlike the peaks' obstacle
 * helicopter (helicopter.mjs: a boxy coral or amber cabin, four dark
 * blades, a load hanging under it) as can be: a long bubble cabin glazed
 * all over its front half, a slim tail boom ending in a ducted fan, stub
 * wings with a pod at each tip (they fill the plane's box seen from
 * behind, and the trails leave from them), three slim blades with painted
 * tips, cool colours only. No real aircraft or marking.
 *
 * `piece` picks what is built:
 *   - "body": the helicopter without its rotors;
 *   - "rotor": the main rotor (three blades and the hub), round +y
 *     through the origin;
 *   - "fan": the tail's ducted fan, round +x through the origin.
 * Both rotors are spun by the game (decision 5).
 *
 * Livery colours (sRGB hex, crafts.mjs): `body` (cabin's lower half, boom,
 * pods), `main` (the band along the cabin, stub wings, fan's ring, fin),
 * `accent` (blade tips, pod tips, the fan's blades).
 *
 * Metres, skids on y = 0 (body), nose towards +z.
 */
import { beam, box, cylinder, extrude, loft, merge, repeat, tube } from "../modeling/index.mjs";
import { alongX, blade, drumZ, round, tip, upper } from "./craft-shapes.mjs";

export const DEFAULTS = {
  piece: "body", // "body", "rotor" or "fan"
  body: "#2B7BD6", // cabin, boom, pods
  main: "#F4F6F8", // band, stub wings, fan's ring, fin
  accent: "#FFB400", // blade tips, pod tips, fan blades
};

const CABIN_Y = 5.8; // the cabin's axis height
const ROTOR = { radius: 17.5, y: 12.6, z: 1.5 }; // main rotor: blade tip radius, hub
const FAN = { radius: 2.3, y: 7.0, z: -24.4 }; // the ducted fan's centre
const STUB = { y: 4.0, span: 8.2, z: 1.6 }; // stub wings: height, half-span to the pods' axis, chord's centre

function cabin(p) {
  const S = 12;
  const sections = [
    round(-6.5, 4.0, 4.2, CABIN_Y + 0.8, S),
    round(-3, 6.8, 6.6, CABIN_Y + 0.3, S),
    round(3, 7.8, 7.2, CABIN_Y, S),
    round(9, 7.6, 7.0, CABIN_Y, S),
    round(14, 6.2, 5.8, CABIN_Y - 0.3, S),
    round(17.2, 3.8, 3.6, CABIN_Y - 0.6, S),
    tip(18.6, CABIN_Y - 0.6, S),
  ];
  // The front half glazed above the band; the band in `main` round the waist.
  const waist = (k) => {
    const a = Math.PI / 2 + Math.PI / S + (2 * Math.PI * k) / S;
    return Math.abs(Math.sin(a)) < 0.3;
  };
  const color = (k, j) => (j >= 3 && upper(k, S) && !waist(k) ? "chaser.canopy" : j >= 2 && upper(k, S) && !waist(k) ? p.body : waist(k) ? p.main : p.body);
  return loft(sections, { color, back: p.body });
}

function boom(p) {
  return merge(
    // Fat for a boom (cartoon), low enough to fill the plane's box seen from the side.
    loft([round(-25.4, 1.6, 2.0, FAN.y, 8), round(-14, 2.4, 3.0, CABIN_Y + 0.6, 8), round(-5.5, 3.6, 4.4, CABIN_Y + 0.5, 8)], {
      color: p.body, back: p.body,
    }),
    // The ducted fan's ring (the fan spins in it), a fin over it, a small tailplane.
    tube(Array.from({ length: 13 }, (_, i) => {
      const a = (i * 2 * Math.PI) / 12;
      return [0, FAN.y + (FAN.radius + 0.5) * Math.cos(a), FAN.z + (FAN.radius + 0.5) * Math.sin(a)];
    }), { radius: 0.55, sides: 6, color: p.main, up: [1, 0, 0] }),
    extrude([[0, -22.6], [0, -26.2], [3.6, -27.0], [4.2, -25.0]], { height: 0.5 }).paint(p.main)
      .map(([u, h, z]) => [0.25 - h, u + FAN.y + FAN.radius + 0.6, z]),
    extrude([[-3.6, -18.4], [3.6, -18.4], [3.4, -16.6], [-3.4, -16.6]], { height: 0.4, at: [0, CABIN_Y + 1.6, 0], color: p.main, top: p.main, bottom: p.main }),
  );
}

function stubWings(p) {
  return merge(
    extrude([[-STUB.span, STUB.z - 1.6], [STUB.span, STUB.z - 1.6], [STUB.span, STUB.z + 1.4], [-STUB.span, STUB.z + 1.6]], {
      height: 0.6, at: [0, STUB.y, 0], color: p.main, top: p.main, bottom: p.main,
    }),
    [-1, 1].map((s) => [
      drumZ({ x: s * STUB.span, y: STUB.y + 0.3, z0: STUB.z - 3.4, z1: STUB.z + 2.6, radius: 1.15, sides: 8, color: p.body }),
      drumZ({ x: s * STUB.span, y: STUB.y + 0.3, z0: STUB.z + 2.6, z1: STUB.z + 4.0, radius: 1.15, radiusEnd: 0.3, sides: 8, color: p.accent }),
      drumZ({ x: s * STUB.span, y: STUB.y + 0.3, z0: STUB.z - 4.2, z1: STUB.z - 3.4, radius: 0.5, radiusEnd: 1.15, sides: 8, color: "chaser.dark" }),
    ]),
  );
}

function top(p) {
  return merge(
    // The engine fairing on the roof, its intakes, the mast.
    loft([round(-5, 2.6, 1.4, CABIN_Y + 3.6, 8), round(-1, 4.0, 2.6, CABIN_Y + 3.9, 8), round(5, 3.6, 2.4, CABIN_Y + 3.8, 8), round(7.5, 1.6, 1.0, CABIN_Y + 3.6, 8)], {
      color: p.body, back: "chaser.dark", front: p.body,
    }),
    [-1, 1].map((s) => box({ size: [0.4, 1.0, 1.6], at: [s * 1.95, CABIN_Y + 3.9, 4.0], color: "chaser.dark" })),
    cylinder({ radius: 0.55, height: ROTOR.y - CABIN_Y - 4.6, sides: 6, at: [0, CABIN_Y + 4.6, ROTOR.z], color: "metal" }),
  );
}

function skids() {
  const y = 0.35;
  return merge([-1, 1].map((s) => [
    tube([[s * 3.8, y, -4.4], [s * 3.8, y, 10.5], [s * 3.8, y + 0.5, 12.2], [s * 3.8, y + 1.5, 13.2]], { radius: 0.35, sides: 6, color: "metal", up: [0, 1, 0] }),
    beam([s * 3.8, y, -1.4], [s * 2.6, CABIN_Y - 2.6, -0.6], { width: 0.4, color: "metal" }),
    beam([s * 3.8, y, 7.4], [s * 2.8, CABIN_Y - 2.8, 6.6], { width: 0.4, color: "metal" }),
  ]));
}

function body(p) {
  return merge(cabin(p), boom(p), stubWings(p), top(p), skids());
}

/** The main rotor: three slim blades with painted tips round a hub, in the plane y = 0. */
function rotor(p) {
  return merge(
    cylinder({ radius: 1.1, height: 0.8, sides: 6, at: [0, -0.4, 0], color: "metal", bottom: "metal" }),
    cylinder({ radius: 0.7, height: 0.5, sides: 6, at: [0, 0.4, 0], radiusTop: 0.3, color: p.body }),
    // Dark blades (they read against the sky), wide for a cartoon, their tips painted.
    repeat(3, (i) => merge(blade({ from: 0.8, to: ROTOR.radius, chord: 1.6, thickness: 0.4, color: "chaser.dark", tipColor: p.accent, tipLength: 2.2 }))
      .rotateY((i * 2 * Math.PI) / 3)),
  );
}

/** The tail's fan: seven short blades round a hub, in the plane x = 0. */
function fan(p) {
  const blades = repeat(7, (i) => merge(blade({ from: 0.4, to: FAN.radius, chord: 0.55, thickness: 0.18, color: p.accent })).rotateY((i * 2 * Math.PI) / 7));
  // Built flat (in the plane y = 0, round +y): stood up round +x.
  return alongX(merge(blades, cylinder({ radius: 0.5, height: 0.5, sides: 6, at: [0, -0.25, 0], color: "metal", bottom: "metal" })));
}

/** The helicopter for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  const p = { ...DEFAULTS, ...params };
  if (p.piece === "body") return body(p);
  if (p.piece === "rotor") return rotor(p);
  if (p.piece === "fan") return fan(p);
  throw new Error(`craft-helicopter: unknown piece "${p.piece}" (body, rotor, fan)`);
}

/**
 * The points the game needs, in the body's built coordinates (see
 * craft-biplane.mjs, rig): the trails leave from the stub wings' pods (no
 * trail from the spinning blades), the explosion from the cabin.
 */
export function rig() {
  const pod = (s) => [s * (STUB.span + 1.1), STUB.y + 0.3, STUB.z - 1];
  return {
    trails: [pod(1), pod(-1)],
    explosion: [0, CABIN_Y, 4],
    // The afterburner's flames: out of the pods' dark backs.
    nozzles: [1, -1].map((s) => [s * STUB.span, STUB.y + 0.3, STUB.z - 4.2]),
    parts: {
      // Counter-clockwise seen from above.
      rotor: { at: [0, ROTOR.y, ROTOR.z], axis: [0, 1, 0], speed: 9 },
      // Blades seen from the left side (+x) turning clockwise.
      fan: { at: [0, FAN.y, FAN.z], axis: [1, 0, 0], speed: -30 },
    },
  };
}

/**
 * cimes-hangar — the shop's hangar (C15, decision 11): an invented hangar
 * for one airliner, its doors slid open, on a deck of its own at the
 * runway's height, on a tower of the peaks like the runway's. The plane
 * waits in its door, tail under the roof and nose out (parked, pushed back
 * out of the hangar), while the player picks a livery.
 *
 * - The deck: tarmac CIMES.runway-like, an apron in front of the door with
 *   an amber lead-in line into the hangar, white wing-tip lines and a stop
 *   bar inside, amber edge lights.
 * - The hangar at the deck's back: a barrel vault with two skylight bands
 *   (`roof: "vault"`) or a box with a saw-tooth roof (`roof: "sheds"`); the
 *   door across its front, amber and graphite stripes on the lintel, the
 *   door leaves stacked in two pockets on its sides.
 * - Inside: warm dark walls and ceiling, rows of warm lamps, a warm floor:
 *   the open door reads as a lit room, darker than the sunny apron.
 * - Under the deck, the runway's crown and shaft (cimes-runway.mjs), down
 *   into the height fog.
 *
 * Like every tower of the peaks it has no base: its y = 0 is the cut, in
 * the fog. Metres, base centred at the origin; the door faces +z. door()
 * says where the door is, for the shop's scene.
 */
import { Mesh, box, merge, prism, repeat } from "../modeling/index.mjs";
import { CIMES, fromFloor } from "../cimes.mjs";
import { DEFAULTS as RUNWAY, crown, shaft } from "./cimes-runway.mjs";

export const DEFAULTS = {
  roof: "vault", // vault | sheds
  deck: [78, 130], // the deck's width (x) and length (z): the hangar at its back, the apron in front
  hangar: [66, 52], // the hangar's width (x) and depth (z)
  wall: 11, // the side walls' height (vault), or the walls' (sheds: the roof's teeth on top)
  rise: 16, // the vault's rise over the walls (vault)
  door: [54, 18], // the door's opening, width and height: the airliner is 46.4 × 15.5 m
  teeth: 4, // the saw-tooth roof's teeth along the depth (sheds)
  shaft: [40, 84], // the tower's section under the deck's crown
  crown: 22, // the flared crown's height, from the shaft up to the deck
  facade: "cimes.concrete",
  roofColor: "cimes.slate",
  glazing: "cimes.glass",
  trim: "cimes.trim",
  pockets: "cimes.slate",
  inside: "hangar.inside",
  floor: "hangar.floor",
  lamp: "hangar.lamp",
  tarmac: "cimes.graphite",
  paint: "obstacle.white",
  line: "cimes.marking",
};

const DECK = 3; // the deck's thickness
const LIFT = 0.08; // paint over the tarmac
const FRONT = 1.6; // the front wall's thickness
const INSET = 1; // the walls' thickness: the inner shell is this far inside
const SIDES = 10; // segments of the vault's arch

/**
 * The hangar's section seen from the front (+z), an open profile from the
 * right foot up and over to the left foot (counter-clockwise), `inset`
 * metres inside: [[x, y], …] over the floor, and which edges are walls.
 */
function section(p, inset = 0) {
  const a = p.hangar[0] / 2 - inset;
  if (p.roof === "vault") {
    const r = p.rise - inset, points = [[a, 0], [a, p.wall]];
    for (let k = 1; k < SIDES; k++) {
      const t = (Math.PI * k) / SIDES;
      points.push([a * Math.cos(t), p.wall + r * Math.sin(t)]);
    }
    return points.concat([[-a, p.wall], [-a, 0]]);
  }
  const h = p.wall - inset;
  return [[a, 0], [a, h], [-a, h], [-a, 0]];
}

const vertical = (a, b) => Math.abs(a[0] - b[0]) < 1e-9;

/**
 * The section swept along z from z0 to z1 at height y: the shell's faces,
 * outward, or inward (`inward`) for the inside. `paint(i, wall)` colours
 * edge i (wall: an upright edge).
 */
function sweep(points, y, z0, z1, paint, inward = false) {
  const mesh = new Mesh();
  for (let i = 0; i + 1 < points.length; i++) {
    const [p, q] = [points[i], points[i + 1]];
    const a = [p[0], y + p[1], z0], b = [q[0], y + q[1], z0], c = [q[0], y + q[1], z1], d = [p[0], y + p[1], z1];
    const color = paint(i, vertical(p, q));
    if (inward) mesh.quad(a, d, c, b, color);
    else mesh.quad(a, b, c, d, color);
  }
  return mesh;
}

/** Every triangle facing `towards` (a unit axis vector, within ~25°) repainted `color`. */
function repaint(mesh, towards, color) {
  return new Mesh(mesh.triangles.map((t) => {
    const [a, b, c] = t.p;
    const u = [b[0] - a[0], b[1] - a[1], b[2] - a[2]], v = [c[0] - a[0], c[1] - a[1], c[2] - a[2]];
    const n = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]];
    const dot = (n[0] * towards[0] + n[1] * towards[1] + n[2] * towards[2]) / Math.hypot(...n);
    return dot > 0.9 ? { p: t.p, color } : t;
  }));
}

/** Where things are, from the settings: the deck's top, the hangar's back and front (z), the door. */
function layout(p) {
  const [W, L] = p.deck, [w, d] = p.hangar, [dw, dh] = p.door;
  if (!(w + 10 <= W)) throw new Error(`hangar ${w} m wide leaves no room for its door pockets on a ${W} m deck`);
  if (!(d + 40 <= L)) throw new Error(`hangar ${d} m deep leaves less than 40 m of apron on a ${L} m deck`);
  if (!(dw <= w - 8)) throw new Error(`door ${dw} m wide leaves no wall beside it in a ${w} m hangar`);
  const top = fromFloor(CIMES.runway.top);
  const back = -L / 2 + 2, front = back + d;
  // The door must fit under the roof's section at its corners (vault: under the arch's chords).
  const under = section(p, 0);
  for (let i = 0; i + 1 < under.length; i++) {
    const [[x0, y0], [x1, y1]] = [under[i], under[i + 1]];
    if (x1 < dw / 2 && dw / 2 <= x0 && !vertical(under[i], under[i + 1])) {
      const y = y0 + ((y1 - y0) * (x0 - dw / 2)) / (x0 - x1);
      if (!(dh + 1.2 <= y)) throw new Error(`door ${dh} m tall does not fit under the roof (${y.toFixed(1)} m at its corner)`);
    }
  }
  if (p.roof !== "vault" && !(dh + 3 <= p.wall)) throw new Error(`door ${dh} m tall does not fit under walls of ${p.wall} m`);
  return { W, L, w, d, dw, dh, top, back, front };
}

/** The front wall: the section closed at the bottom, the door cut out of it, FRONT thick. */
function frontWall(p, { dw, dh, top, front }) {
  const outer = section(p, 0);
  const a = p.hangar[0] / 2;
  // From the left foot along the floor to the door, round the opening, on to the right foot, then the section back.
  const profile = [[-a, 0], [-dw / 2, 0], [-dw / 2, dh], [dw / 2, dh], [dw / 2, 0], ...outer.slice(0, -1)];
  const wall = prism(profile, { length: FRONT, at: [0, top, front - FRONT / 2], color: p.trim, ends: p.facade });
  // Its back face is inside the hangar.
  return repaint(wall, [0, 0, -1], p.inside);
}

/** The back wall: the whole section, outside and inside. */
function backWall(p, { top, back }) {
  const wall = prism(section(p, 0), { length: INSET, at: [0, top, back + INSET / 2], color: p.facade, ends: p.facade });
  return repaint(wall, [0, 0, 1], p.inside);
}

/** The shell over the walls: outer walls and roof, then the same inside, facing in. */
function shell(p, { top, back, front }) {
  const outer = section(p, 0), inner = section(p, INSET);
  const n = outer.length - 1;
  // Vault: two skylight bands a little off the crown.
  const sky = (i) => p.roof === "vault" && (i === 3 || i === n - 4);
  const parts = [
    // Between the back wall and the front wall, which frame its ends.
    sweep(outer, top, back + INSET, front - FRONT, (i, wall) => (wall ? p.facade : sky(i) ? p.glazing : p.roofColor)),
    sweep(inner, top, back + INSET, front - FRONT, () => p.inside, true),
  ];
  if (p.roof === "sheds") parts.push(teeth(p, { top, back, front }));
  return merge(parts);
}

/** The saw-tooth roof over a flat-topped box: teeth rising towards the back, glass facing the door (+z). */
function teeth(p, { top, back, front }) {
  const a = p.hangar[0] / 2, step = (front - back) / p.teeth, h = 5;
  return repeat(p.teeth, (i) => {
    const z0 = back + i * step;
    // Profile [z, y] seen from +x pushed along x: the slope from the front up to the back, glass upright at the back.
    const tooth = prism([[0, 0], [step, 0], [0, h]], { length: 2 * a, color: p.roofColor, ends: p.facade })
      .rotateY(-Math.PI / 2) // its first coordinate along z, pushed along x
      .scale([1, 1, -1]) // the upright face at the back, the slope down towards the door
      .translate([0, top + p.wall, z0 + step]);
    return repaint(tooth, [0, 0, 1], p.glazing);
  });
}

/** The door: stripes on its lintel, a track over it, the leaves stacked in a pocket each side. */
function door(p, { w, dw, dh, top, front }) {
  const a = w / 2, parts = [];
  // Amber and graphite stripes across the lintel, over the opening.
  const n = 9, sw = dw / n;
  parts.push(repeat(n, (i) => box({
    size: [sw, 1, 0.3], at: [-dw / 2 + (i + 0.5) * sw, top + dh + 0.2, front + 0.15], color: i % 2 ? p.tarmac : p.line, bottom: false,
  })));
  // The pockets: the leaves slid out of the door, beside the walls.
  for (const s of [-1, 1]) {
    const x = s * (a + 2.5), height = dh + 4;
    parts.push(box({ size: [5, height, 9], at: [x, top, front - 3.5], color: p.pockets, top: p.trim }));
    // The leaves' edges on the pocket's front.
    for (let k = 0; k < 3; k++)
      parts.push(box({ size: [0.5, height - 1, 0.4], at: [x - s * (1.8 - k * 1.6), top, front + 1.1], color: p.trim, top: false }));
  }
  return merge(parts);
}

/** Inside: the floor, rows of lamps under the roof. */
function interior(p, { w, top, back, front }) {
  const inner = w - 2 * INSET, depth = front - FRONT - back - INSET;
  // Under the deck's paint (LIFT), which runs on inside.
  const parts = [box({ size: [inner, LIFT / 2, depth], at: [0, top, back + INSET + depth / 2], color: p.floor })];
  // Hung just under the door's top, so that they show through it.
  const y = top + p.door[1] - 2.5;
  for (const x of [-15, -5, 5, 15])
    parts.push(box({ size: [1.4, 0.5, depth - 8], at: [x, y, back + INSET + depth / 2], color: p.lamp, top: false, bottom: p.lamp }));
  // Light panels along the back wall, seen past the plane.
  parts.push(repeat(3, (i) => box({ size: [inner * 0.24, 2.4, 0.3], at: [(i - 1) * inner * 0.3, top + p.door[1] * 0.45, back + INSET], color: p.lamp, bottom: false })));
  return merge(parts);
}

/** The deck: slab, amber lip, paint, lights; `top` is its surface. */
function deck(p, { W, L, dw, top, back, front }) {
  const paint = (w, l, x, z, color = p.paint) => box({ size: [w, LIFT, l], at: [x, top, z], color });
  const apron = L / 2 - front;
  const parts = [
    box({ size: [W, DECK, L], at: [0, top - DECK, 0], color: p.trim, top: p.tarmac, bottom: "cimes.slate" }),
    box({ size: [W + 0.2, 0.5, L + 0.2], at: [0, top - DECK * 0.55, 0], color: "cimes.marking", top: false }),
    // The lead-in line, from the apron's front into the hangar, to the stop bar.
    paint(1, apron - 3 + (front - back) * 0.55, 0, L / 2 - 3 - (apron - 3 + (front - back) * 0.55) / 2, p.line),
    // The stop bar inside, the wing tips' clearance lines from the door's sides out over the apron.
    paint(10, 1.2, 0, front - (front - back) * 0.55 + 0.2, p.paint),
    ...[-1, 1].map((s) => paint(0.8, apron - 6, s * (dw / 2 - 1), front + apron / 2 - 1)),
    // Edge lines along the apron.
    ...[-1, 1].map((s) => paint(0.8, apron - 4, s * (W / 2 - 2.5), front + apron / 2)),
  ];
  // Amber lights along the apron's edges.
  const n = 4;
  for (const s of [-1, 1])
    parts.push(repeat(n, (i) => box({ size: [0.8, 0.5, 0.8], at: [s * (W / 2 - 1), top, front + 4 + (i * (apron - 8)) / (n - 1)], color: "cimes.marking" })));
  return merge(parts);
}

/** The hangar for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  const p = { ...DEFAULTS, ...params };
  if (!["vault", "sheds"].includes(p.roof)) throw new Error(`roof must be vault or sheds, got ${p.roof}`);
  const at = layout(p);
  const tower = { ...RUNWAY, shaft: p.shaft, crown: p.crown };
  if (!(p.shaft[0] < at.W - 8 && p.shaft[1] < at.L - 12)) throw new Error(`shaft must be narrower than the deck (${at.W} × ${at.L} m), got ${p.shaft}`);
  const crownFrom = at.top - DECK - p.crown;
  // Red lights on the door pockets.
  const beacons = [-1, 1].map((s) => box({ size: [1, 1, 1], at: [s * (at.w / 2 + 2.5), at.top + at.dh + 4, at.front - 1], color: "beacon" }));
  return merge(
    shaft(tower, crownFrom - 1.2), crown(tower, crownFrom, at.top - DECK, at.W, at.L), deck(p, at),
    frontWall(p, at), backWall(p, at), shell(p, at), door(p, at), interior(p, at), beacons,
  );
}

/**
 * Where the door is, in the model's final coordinates (the base centred at
 * the origin, as `just assets` writes it): its plane `z` (the front wall's
 * face), the floor's height `y`, its `width` and `height`; the hangar's
 * `depth` behind it. A plane `inside` metres under the roof, tail first
 * (parked, its nose out), has its tail at z - inside.
 */
export function doorway(params = {}) {
  const p = { ...DEFAULTS, ...params };
  const at = layout(p);
  const { min, max } = build(params).bounds();
  return { z: at.front - (min[2] + max[2]) / 2, y: at.top - min[1], width: at.dw, height: at.dh, depth: at.d };
}

/** The collision box: the deck alone (no obstacle: the plane only waits on it, in the shop). */
export function collision(params = {}) {
  const p = { ...DEFAULTS, ...params };
  const at = layout(p);
  return { min: [-at.W / 2, at.top - DECK, -at.L / 2], max: [at.W / 2, at.top, at.L / 2] };
}

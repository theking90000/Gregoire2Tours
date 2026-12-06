/**
 * Low-poly Boeing 767 rebuilt from measurements of the Sketchfab source
 * (assets-src/models/boeing767, CC-BY-4.0 "1883").
 *
 * Why rebuild instead of simplify: the source is 395 loose pieces, its skin is
 * doubled by an "inverted hull" (a slightly inflated, back-facing black copy
 * that draws the cartoon outline), and its livery is a palette texture with
 * hundreds of tiny window/letter faces. Simplifying that mixes the outline and
 * the skin, opens holes and smears colours. Here every part is a clean closed
 * surface whose dimensions were measured on the source (slices and ray casts,
 * in the source's world space), coloured with the source palette through
 * vertex colours.
 *
 * Coordinates are the source's world space (x = span, y = up, z = length,
 * nose towards +z), so the model keeps the source bounding box and the game's
 * Entity3D.normalize() places it exactly like the original.
 *
 * Everything is plain arithmetic on constants: the output is deterministic.
 */

/* ---------------------------------------------------------------- palette */

// Colours picked from PaletteBaseColor.png (cell index in comments), as seen
// from outside (front faces only), plus the two greys of the small textures.
export const COLORS = {
  white: "#F5F5F5", // cell 1: upper fuselage
  red: "#D96666", // cell 22: cheatline, fin
  lightGrey: "#E1E1E1", // cell 3: lower fuselage, nacelles
  wing: "#C9C9C9", // cell 18: wings, stabilisers
  lip: "#FEFEFE", // cell 6: engine intake lip
  core: "#908C8B", // cell 27: engine core cowl
  black: "#000000", // cell 2: exhausts
  strut: "#D4D4D4", // cell 0: landing gear legs
  window: "#26282B", // cell 20 (translucent black) over the skin: cockpit windows
  windows: "#5C2B2B", // passenger windows: black dots on the red cheatline, averaged
  charcoal: "#4A4A4A", // 0136_Charcoal texture (~52/255, lighter blades): engine fan
  spinner: "#6E6B7C", // cell 29: fan spinner
  tyre: "#161616", // Color_009 texture (~22/255): tyres
};

/* ------------------------------------------------------------ dimensions */

const CX = 929.18; // plane of symmetry

/** Fuselage stations: z, bottom, top, y of max width, half-width. */
const FUSELAGE = [
  [-81.16, 164.3, 164.3, 164.3, 0], // nose tip
  [-82, 157.8, 170.6, 164.2, 4.4],
  [-85, 151.0, 176.8, 163.9, 10.1],
  [-90, 145.0, 183.0, 164.5, 17.0],
  [-97, 139.8, 189.1, 165.5, 23.4],
  [-105, 134.5, 195.3, 166, 29.6],
  [-115, 129.2, 202.4, 166, 36.5],
  [-130, 122.0, 213.6, 166, 45.5],
  [-150, 113.2, 232.0, 166, 56.4],
  [-175, 103.4, 248.5, 166.5, 66.9],
  [-205, 93.9, 262.1, 168, 79.0],
  [-240, 86.5, 272.1, 174, 88.7],
  [-280, 80.4, 279.6, 177, 95.2],
  [-330, 75.8, 283.8, 178, 99.6],
  [-380, 73.5, 284.8, 178, 101.3],
  [-1380, 74.8, 284.8, 178, 100.7],
  [-1420, 77.4, 284.8, 179, 99.7],
  [-1460, 82.4, 284.8, 182, 98.0],
  [-1500, 88.6, 284.6, 185, 95.7],
  [-1550, 97.7, 283.8, 189, 92.0],
  [-1600, 107.6, 281.4, 193, 87.1],
  [-1650, 118.6, 275.9, 196, 79.6],
  [-1700, 129.8, 268.5, 198, 70.1],
  [-1750, 141.0, 261.1, 200, 60.6],
  [-1800, 152.2, 253.6, 202, 51.1],
  [-1850, 163.4, 245.8, 204, 41.5],
  [-1900, 174.9, 238.2, 206, 31.7],
  [-1920, 180.4, 232.8, 206, 26.3],
  [-1935, 185.5, 227.3, 206, 20.9],
  [-1945, 190.8, 222.1, 206.4, 15.7],
  [-1952, 195.0, 218.0, 206.5, 10.5], // tail cone, closed by the APU exhaust
];
const FUSELAGE_SEGMENTS = 24;
/** Livery bands, by height: white above, red cheatline, white pinstripe, grey belly. */
const CHEATLINE = { top: 220, bottom: 172, pinstripe: 164 };
const COCKPIT = { z: [-205, -148], y: [206, 234] };
/** Passenger windows: one dark strip laid over the cheatline (see windowStrips). */
const WINDOWS = { z: [-1560, -235], y: [199, 207] };

/** Right wing stations: x, leading edge [z, y], trailing edge [z, y], thickness ratio. */
const WING = [
  [1000, [-680, 126], [-1150, 98], 0.1], // root, hidden in the fuselage
  [1083, [-757, 140], [-1120, 122], 0.1],
  [1250, [-869, 158], [-1143, 149], 0.085],
  [1560, [-1077, 190], [-1247, 184], 0.075],
  [1863.52, [-1281, 221], [-1369, 217], 0.06], // tip = source bounding box
];

/** Right horizontal stabiliser stations, same layout as WING. */
const STABILISER = [
  [955, [-1664, 204], [-1904, 204], 0.09], // root, hidden in the tail cone
  [1000, [-1698, 208], [-1915, 208], 0.09],
  [1296, [-1922, 248], [-1985, 248], 0.1],
];

/** Fin stations: y, leading edge z, trailing edge z, half thickness. */
const FIN = [
  [236, -1470, -1858, 13], // root, hidden in the fuselage
  [286, -1545, -1875, 12.5], // dorsal fillet
  [338, -1633, -1895, 11.5],
  [624, -1916, -2013.5, 6], // tip = source bounding box
];
/** Roundel on the fin: white disc with a red maple leaf, centre [z, y] and radii. */
const ROUNDEL = { z: -1812, y: 410, disc: 58, leaf: 42 };

/** Engine (left, x < CX): axis and profile [z, radius, colour of the band ending here]. */
const ENGINE = {
  x: 621.5,
  y: 88,
  profile: [
    [-708, 0, null], // spinner tip
    [-728, 13, "spinner"],
    [-728, 44, "charcoal"], // fan
    [-700, 45, "charcoal"],
    [-694, 49, "lip"],
    [-697, 53, "lip"],
    [-712, 56, "lightGrey"],
    [-760, 56.5, "lightGrey"],
    [-805, 54, "lightGrey"],
    [-833, 49.5, "lightGrey"],
    [-833, 45, "black"], // fan nozzle
    [-845, 44, "core"],
    [-895, 37, "core"],
    [-932, 26, "core"],
    [-932, 14, "black"], // core nozzle
    [-942, 0, "core"], // exhaust plug
  ],
  segments: 16,
};
/** Pylon side outline [z, y] (convex), extruded over x ± 8 around the engine axis. */
const PYLON = [[-748, 138], [-800, 153], [-870, 162], [-1080, 152], [-1000, 128], [-900, 122], [-835, 136]];

/** Landing gear (right side; mirrored). Tyres: [x, y, z, radius, half width]. */
const NOSE_TYRES = [[918.5, 18.7, -258, 18.5, 7.5], [939.86, 18.7, -258, 18.5, 7.5]];
const MAIN_TYRES = [];
for (const x of [1089, 1133.5]) for (const z of [-1058, -1001]) MAIN_TYRES.push([x, 24.25, z, 24, 9]);
/** Boxes: [centre, half extents] */
const GEAR_BOXES = [
  [[CX, 55, -258], [4, 37, 4]], // nose leg
  [[CX, 18.7, -258], [14, 3, 3]], // nose axle
  [[1111.25, 78, -1030], [6, 54, 6]], // main leg
  [[1111.25, 24.25, -1030], [5, 5, 40]], // bogie beam
  [[1111.25, 24.25, -1058], [26, 3, 3]], // axles
  [[1111.25, 24.25, -1001], [26, 3, 3]],
];

/* --------------------------------------------------------------- builder */

const sub = (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]];
const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
const mirror = (p) => [2 * CX - p[0], p[1], p[2]];

/**
 * A part is a closed (or explicitly oriented) triangle soup with one colour
 * per triangle and its own normal smoothing.
 */
class Part {
  constructor(name, { crease = 40, oriented = false } = {}) {
    Object.assign(this, { name, crease, oriented, tris: [] });
  }
  tri(a, b, c, color) {
    this.tris.push({ p: [a, b, c], color });
  }
  quad(a, b, c, d, color) {
    this.tri(a, b, c, color);
    this.tri(a, c, d, color);
  }
  /** Bands of quads between consecutive closed rings of equal length. */
  loft(rings, colorOf = () => null, { closed = true } = {}) {
    for (let i = 0; i + 1 < rings.length; i++) {
      const A = rings[i], B = rings[i + 1], n = A.length;
      for (let k = 0; k < (closed ? n : n - 1); k++) {
        const k1 = (k + 1) % n;
        this.quad(A[k], A[k1], B[k1], B[k], colorOf(i, k));
      }
    }
  }
  /** Fan from the centroid of a closed ring. */
  cap(ring, color) {
    const c = [0, 1, 2].map((a) => ring.reduce((s, p) => s + p[a], 0) / ring.length);
    for (let k = 0; k < ring.length; k++) this.tri(c, ring[k], ring[(k + 1) % ring.length], color);
  }
  /** Split every triangle crossing the plane `axis = value` (keeps edges shared). */
  split(axis, value) {
    const cut = (a, b) => {
      // canonical order so both triangles sharing an edge get the same point
      if (a[0] > b[0] || (a[0] === b[0] && (a[1] > b[1] || (a[1] === b[1] && a[2] > b[2])))) [a, b] = [b, a];
      const s = (value - a[axis]) / (b[axis] - a[axis]);
      const p = [0, 1, 2].map((k) => a[k] + s * (b[k] - a[k]));
      p[axis] = value;
      return p;
    };
    const out = [];
    for (const t of this.tris) {
      const side = t.p.map((p) => Math.sign(p[axis] - value));
      const lone = [0, 1, 2].find((i) => side[i] !== 0 && side[(i + 1) % 3] === -side[i] && side[(i + 2) % 3] === -side[i]);
      if (lone !== undefined) {
        // one vertex alone on its side: one triangle + one quad
        const a = t.p[lone], b = t.p[(lone + 1) % 3], c = t.p[(lone + 2) % 3];
        const ab = cut(a, b), ac = cut(a, c);
        out.push({ ...t, p: [a, ab, ac] }, { ...t, p: [ab, b, c] }, { ...t, p: [ab, c, ac] });
        continue;
      }
      const on = [0, 1, 2].find((i) => side[i] === 0 && side[(i + 1) % 3] * side[(i + 2) % 3] < 0);
      if (on !== undefined) {
        // the plane goes through a vertex and the opposite edge
        const a = t.p[on], b = t.p[(on + 1) % 3], c = t.p[(on + 2) % 3];
        const m = cut(b, c);
        out.push({ ...t, p: [a, b, m] }, { ...t, p: [a, m, c] });
        continue;
      }
      out.push(t);
    }
    this.tris = out;
  }
  paint(fn) {
    for (const t of this.tris) {
      const c = [0, 1, 2].map((a) => (t.p[0][a] + t.p[1][a] + t.p[2][a]) / 3);
      t.color = fn(c, t.color);
    }
  }
  clean() {
    this.tris = this.tris.filter((t) => {
      const n = cross(sub(t.p[1], t.p[0]), sub(t.p[2], t.p[0]));
      return Math.hypot(...n) > 1e-6;
    });
  }
  /** Flip the whole part if it is inside out (negative signed volume). */
  orient() {
    let v = 0;
    for (const { p } of this.tris) v += dot(p[0], cross(p[1], p[2]));
    if (v < 0) for (const t of this.tris) t.p = [t.p[0], t.p[2], t.p[1]];
    return Math.abs(v);
  }
  /** Throw unless every edge is shared by exactly two faces, in opposite directions. */
  checkClosed() {
    const key = (p) => p.map((v) => v.toFixed(4)).join(",");
    const edges = new Map();
    for (const { p } of this.tris)
      for (let k = 0; k < 3; k++) {
        const e = `${key(p[k])}>${key(p[(k + 1) % 3])}`;
        edges.set(e, (edges.get(e) ?? 0) + 1);
      }
    for (const [e, n] of edges) {
      const [a, b] = e.split(">");
      if (n !== 1 || edges.get(`${b}>${a}`) !== 1) throw new Error(`${this.name}: open or non-manifold at ${e}`);
    }
  }
  mirrored(name) {
    const m = new Part(name, this);
    m.tris = this.tris.map((t) => ({ ...t, p: [mirror(t.p[0]), mirror(t.p[2]), mirror(t.p[1])] }));
    return m;
  }
}

/** Surface from cross sections given by a function (station, profile point) -> position. */
function sectionRings(stations, profile, place) {
  return stations.map((s) => profile.map((q) => place(s, q)));
}

/** Airfoil around the chord: [chord fraction, side] from trailing edge, over the top, back under. */
function airfoil(points = [0.7, 0.45, 0.25, 0.1, 0.025]) {
  return [[1, 0], ...points.map((c) => [c, 1]), [0, 0], ...[...points].reverse().map((c) => [c, -1])];
}
const naca = (c) => 5 * (0.2969 * Math.sqrt(c) - 0.126 * c - 0.3516 * c ** 2 + 0.2843 * c ** 3 - 0.1036 * c ** 4);

/** Wing-like part: sections across x, chord along z, thickness along y. */
function liftingSurface(name, stations) {
  const part = new Part(name, { crease: 75 });
  const rings = sectionRings(stations, airfoil(), ([x, le, te, t], [c, side]) => {
    const chord = Math.hypot(te[0] - le[0], te[1] - le[1]);
    return [x, le[1] + c * (te[1] - le[1]) + side * naca(c) * t * chord, le[0] + c * (te[0] - le[0])];
  });
  part.loft(rings, () => "wing");
  part.cap([...rings[0]].reverse(), "wing");
  part.cap(rings.at(-1), "wing");
  return part;
}

/**
 * Fuselage stations plus extra ones where the livery changes along z.
 * Interpolating the section parameters lands exactly on the ruled surface
 * between two stations, so the shape is unchanged and no triangle has to be
 * cut across.
 */
function fuselageStations(cuts) {
  const stations = [...FUSELAGE];
  for (const z of cuts) {
    const i = stations.findIndex((s) => s[0] < z);
    if (stations[i - 1][0] === z) continue;
    const [a, b] = [stations[i - 1], stations[i]];
    const t = (z - a[0]) / (b[0] - a[0]);
    stations.splice(i, 0, a.map((v, k) => v + t * (b[k] - v)));
  }
  return stations;
}

function fuselage() {
  const part = new Part("fuselage", { crease: 50 });
  const N = FUSELAGE_SEGMENTS;
  const rings = fuselageStations(COCKPIT.z).map(([z, bot, top, yw, w]) =>
    Array.from({ length: N }, (_, k) => {
      const a = (2 * Math.PI * k) / N; // 0 = top
      const cy = Math.cos(a);
      return [CX + w * Math.sin(a), yw + cy * (cy >= 0 ? top - yw : yw - bot), z];
    }),
  );
  part.loft(rings);
  part.cap(rings.at(-1), "black"); // APU exhaust
  for (const y of [CHEATLINE.top, CHEATLINE.bottom, CHEATLINE.pinstripe, ...COCKPIT.y]) part.split(1, y);
  const inside = (v, [lo, hi]) => v > lo && v < hi;
  part.paint(([, y, z], color) => {
    if (color) return color;
    if (inside(z, COCKPIT.z) && inside(y, COCKPIT.y)) return "window";
    if (y > CHEATLINE.top) return "white";
    if (y > CHEATLINE.bottom) return "red";
    if (y > CHEATLINE.pinstripe) return "white";
    return "lightGrey";
  });
  return part;
}

/**
 * Passenger windows: a thin strip on each side, just outside the fuselage.
 * Points sit on the exact section curve, which the 24-gon is inscribed in,
 * so the strip can never sink into the skin. Cheaper than cutting the whole
 * fuselage along two more planes.
 */
function windowStrips() {
  const part = new Part("windows", { oriented: true });
  const stations = fuselageStations(WINDOWS.z).filter(([z]) => z <= WINDOWS.z[1] && z >= WINDOWS.z[0]);
  const at = ([z, , top, yw, w], y, side) => {
    const c = (y - yw) / (top - yw); // the band is above the widest point
    return [CX + side * (w * Math.sqrt(1 - c * c) + 0.3), y, z];
  };
  for (const side of [1, -1])
    for (let i = 0; i + 1 < stations.length; i++) {
      const [s, t] = [stations[i], stations[i + 1]];
      const quad = [at(s, WINDOWS.y[0], side), at(t, WINDOWS.y[0], side), at(t, WINDOWS.y[1], side), at(s, WINDOWS.y[1], side)];
      // face outwards
      if (cross(sub(quad[1], quad[0]), sub(quad[2], quad[0]))[0] * side > 0) part.quad(...quad, "windows");
      else part.quad(quad[3], quad[2], quad[1], quad[0], "windows");
    }
  return part;
}

function fin() {
  const part = new Part("fin", { crease: 75 });
  // flat sides between 20% and 75% chord, so the roundel decal lies on a plane
  const profile = [[1, 0], [0.9, 0.55], [0.75, 1], [0.2, 1], [0.12, 0.92], [0.04, 0.55], [0, 0]];
  const loop = [...profile, ...profile.slice(1, -1).reverse().map(([c, s]) => [c, -s])];
  const rings = sectionRings(FIN, loop, ([y, le, te, h], [c, s]) => [CX + s * h, y, le + c * (te - le)]);
  part.loft(rings, () => "red");
  part.cap([...rings[0]].reverse(), "red");
  part.cap(rings.at(-1), "red");
  return part;
}

/** Stylised maple leaf (unit size, stem down), star-shaped around (0, 0.1). */
const LEAF_SHAPE = (() => {
  const half = [
    [0, 1], [0.13, 0.66], [0.36, 0.78], [0.3, 0.36], [0.78, 0.5], [0.62, 0.24],
    [0.84, 0.1], [0.38, -0.2], [0.45, -0.44], [0.06, -0.36], [0.05, -0.8],
  ];
  return [...half, ...half.slice(1).reverse().map(([u, v]) => [-u, v])];
})();
const DISC_SHAPE = Array.from({ length: 20 }, (_, k) => [Math.sin((k * Math.PI) / 10), Math.cos((k * Math.PI) / 10)]);

/**
 * Roundel painted on both sides of the fin. The fin's sides are flat between
 * 20% and 75% chord and at their thickest there, so a decal on the plane
 * `half thickness + offset` never sinks into the fin.
 */
function roundel() {
  const part = new Part("roundel", { crease: 10, oriented: true });
  const [s0, s1] = [FIN[2], FIN[3]];
  const half = (y) => s0[3] + ((y - s0[0]) / (s1[0] - s0[0])) * (s1[3] - s0[3]);
  const decal = (shape, r, centreV, offset, color) => {
    for (const side of [1, -1]) {
      const at = (u, v) => {
        const y = ROUNDEL.y + v * r;
        return [CX + side * (half(y) + offset), y, ROUNDEL.z + u * r];
      };
      const centre = at(0, centreV);
      const pts = shape.map(([u, v]) => at(u, v));
      for (let k = 0; k < pts.length; k++) {
        const a = pts[k], b = pts[(k + 1) % pts.length];
        const n = cross(sub(a, centre), sub(b, centre)); // face outwards
        if (n[0] * side > 0) part.tri(centre, a, b, color);
        else part.tri(centre, b, a, color);
      }
    }
  };
  decal(DISC_SHAPE, ROUNDEL.disc, 0, 0.6, "white");
  decal(LEAF_SHAPE, ROUNDEL.leaf, 0.1, 1.2, "red");
  return part;
}

function engine() {
  const part = new Part("engine", { crease: 40 });
  const N = ENGINE.segments;
  const rings = ENGINE.profile.map(([z, r]) =>
    Array.from({ length: N }, (_, k) => {
      const a = (2 * Math.PI * (k + 0.5)) / N;
      return [ENGINE.x + r * Math.sin(a), ENGINE.y + r * Math.cos(a), z];
    }),
  );
  part.loft(rings, (i) => ENGINE.profile[i + 1][2]);
  return part;
}

function pylon() {
  const part = new Part("pylon", { crease: 40 });
  const ring = (x) => PYLON.map(([z, y]) => [x, y, z]);
  const a = ring(ENGINE.x - 8), b = ring(ENGINE.x + 8);
  part.loft([a, b], () => "lightGrey");
  part.cap([...a].reverse(), "lightGrey");
  part.cap(b, "lightGrey");
  return part;
}

function box(name, [cx, cy, cz], [hx, hy, hz], color) {
  const part = new Part(name, { crease: 40 });
  const c = (i, j, k) => [cx + i * hx, cy + j * hy, cz + k * hz];
  const faces = [
    [c(1, -1, -1), c(1, 1, -1), c(1, 1, 1), c(1, -1, 1)],
    [c(-1, -1, 1), c(-1, 1, 1), c(-1, 1, -1), c(-1, -1, -1)],
    [c(-1, 1, -1), c(-1, 1, 1), c(1, 1, 1), c(1, 1, -1)],
    [c(-1, -1, 1), c(-1, -1, -1), c(1, -1, -1), c(1, -1, 1)],
    [c(-1, -1, 1), c(1, -1, 1), c(1, 1, 1), c(-1, 1, 1)],
    [c(1, -1, -1), c(-1, -1, -1), c(-1, 1, -1), c(1, 1, -1)],
  ];
  for (const f of faces) part.quad(...f, color);
  return part;
}

/** Octagonal tyre around an x axis (a vertex at the very bottom), light hubs. */
function tyre(name, [x, y, z, r, hw]) {
  const part = new Part(name, { crease: 50 });
  const ring = (xx, rr) => Array.from({ length: 8 }, (_, k) => {
    const a = (2 * Math.PI * k) / 8;
    return [xx, y - rr * Math.cos(a), z + rr * Math.sin(a)];
  });
  const rings = [ring(x - hw, 0.55 * r), ring(x - hw, r), ring(x + hw, r), ring(x + hw, 0.55 * r)];
  part.loft(rings, () => "tyre");
  part.cap([...rings[0]].reverse(), "strut");
  part.cap(rings[3], "strut");
  return part;
}

/** All parts of the plane, oriented outwards, colours resolved to sRGB hex. */
export function buildPlaneParts() {
  const wing = liftingSurface("wingR", WING);
  const stab = liftingSurface("stabR", STABILISER);
  const eng = engine(), pyl = pylon();
  const parts = [
    fuselage(), windowStrips(),
    wing, wing.mirrored("wingL"),
    stab, stab.mirrored("stabL"),
    fin(), roundel(),
    eng, eng.mirrored("engineR"), pyl, pyl.mirrored("pylonR"),
    ...NOSE_TYRES.map((t, i) => tyre(`noseTyre${i}`, t)),
  ];
  MAIN_TYRES.forEach((t, i) => {
    const p = tyre(`mainTyre${i}`, t);
    parts.push(p, p.mirrored(`mainTyreL${i}`));
  });
  GEAR_BOXES.forEach(([c, h], i) => {
    const p = box(`gear${i}`, c, h, "strut");
    parts.push(p);
    if (Math.abs(c[0] - CX) > 1) parts.push(p.mirrored(`gearL${i}`));
  });
  for (const p of parts) {
    p.clean();
    if (!p.oriented) {
      if (p.orient() <= 0) throw new Error(`${p.name}: empty`);
      p.checkClosed();
    }
    for (const t of p.tris) {
      if (!COLORS[t.color]) throw new Error(`${p.name}: no colour (${t.color})`);
      t.hex = COLORS[t.color];
    }
  }
  return parts;
}

/* -------------------------------------------------------- mesh assembly */

const srgbToLinear = (c) => (c <= 0.04045 ? c / 12.92 : Math.pow((c + 0.055) / 1.055, 2.4));
const hexToLinear = (hex) => [1, 3, 5].map((i) => srgbToLinear(parseInt(hex.slice(i, i + 2), 16) / 255));

/**
 * Indexed arrays (positions, crease-angle normals, linear vertex colours).
 * Normals are smoothed within a part across faces closer than its crease
 * angle; adjacency is by position, so colour borders do not crease lighting.
 */
export function buildPlaneMesh() {
  const parts = buildPlaneParts();
  const P = [], N = [], C = [], I = [];
  const index = new Map();
  for (const part of parts) {
    const key = (p) => p.map((v) => v.toFixed(4)).join(",");
    const faceN = part.tris.map(({ p }) => cross(sub(p[1], p[0]), sub(p[2], p[0])));
    const unit = faceN.map((n) => n.map((v) => v / Math.hypot(...n)));
    const around = new Map();
    part.tris.forEach(({ p }, f) => p.forEach((v) => {
      const k = key(v);
      if (!around.has(k)) around.set(k, []);
      around.get(k).push(f);
    }));
    const cos = Math.cos((part.crease * Math.PI) / 180);
    part.tris.forEach(({ p, hex }, f) => {
      const color = hexToLinear(hex);
      for (const v of p) {
        let n = [0, 0, 0];
        for (const g of around.get(key(v)))
          if (dot(unit[f], unit[g]) >= cos) n = [0, 1, 2].map((a) => n[a] + faceN[g][a]);
        const l = Math.hypot(...n);
        n = n.map((x) => x / l);
        const k = `${key(v)}|${n.map((x) => x.toFixed(4)).join(",")}|${hex}`;
        if (!index.has(k)) {
          index.set(k, P.length / 3);
          P.push(...v);
          N.push(...n);
          C.push(...color);
        }
        I.push(index.get(k));
      }
    });
  }
  return {
    positions: new Float32Array(P),
    normals: new Float32Array(N),
    colors: new Float32Array(C),
    indices: P.length / 3 > 65535 ? new Uint32Array(I) : new Uint16Array(I),
    parts: parts.map((p) => [p.name, p.tris.length]),
  };
}

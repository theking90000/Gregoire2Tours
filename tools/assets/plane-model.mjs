/**
 * Low-poly Boeing 767 rebuilt from measurements of the Sketchfab source
 * (assets-src/models/boeing767, CC-BY-4.0 "1883"), with a parametric
 * invented livery (see LIVERY and buildPlaneMesh(livery)).
 *
 * Why rebuild instead of simplify: the source is 395 loose pieces, its skin is
 * doubled by an "inverted hull" (a slightly inflated, back-facing black copy
 * that draws the cartoon outline), and its livery is a palette texture with
 * hundreds of tiny window/letter faces. Simplifying that mixes the outline and
 * the skin, opens holes and smears colours. Here every part is a clean closed
 * surface whose dimensions were measured on the source (slices and ray casts,
 * in the source's world space), coloured through vertex colours.
 *
 * Coordinates are the source's world space (x = span, y = up, z = length,
 * nose towards +z), so the model keeps the source bounding box and the game's
 * Entity3D.normalize() places it exactly like the original.
 *
 * Everything is plain arithmetic on constants: the output is deterministic.
 */

/* ---------------------------------------------------------------- livery */

/**
 * Livery parameters. Only `text` and `color` are needed; the rest is derived.
 * - text: airline name painted above the windows (A-Z, 0-9, space, - . ').
 * - color: main colour (title, upper cheatline over the windows, 2nd tail letter).
 * - accent: lower cheatline and 1st tail letter; default: opposite hue of `color`, kept vivid.
 * - monogram: letters on the fin; default: initials of `text` (or its first letter).
 * - body: fuselage, fin and nacelles (polished metal by default).
 * - tail: the fin's paint (C15, decision 2: the common liveries paint it in
 *   their main colour, which reads from behind in play); default: `body`.
 *   On a painted fin the monogram is lettered in the body's colour, then the
 *   accent: the main colour would vanish into it.
 */
export const LIVERY = { text: "Aerolis", color: "#0E7C86" };

const FIXED_COLORS = {
  separator: "#F4F4F4", // white line between the two cheatlines
  wing: "#B4B9C0", // wings and stabilisers
  lip: "#E8EAEE", // engine intake lip
  core: "#8E8C8A", // engine core cowl
  black: "#000000", // exhausts
  strut: "#D4D4D4", // landing gear legs
  window: "#26282B", // cockpit windows
  charcoal: "#4A4A4A", // engine fan
  spinner: "#6E6B7C", // fan spinner
  tyre: "#161616", // tyres
};

const hexToRgb = (hex) => [1, 3, 5].map((i) => parseInt(hex.slice(i, i + 2), 16) / 255);
const rgbToHex = (rgb) => "#" + rgb.map((v) => Math.round(Math.min(1, Math.max(0, v)) * 255).toString(16).padStart(2, "0")).join("").toUpperCase();
const mix = (a, b, t) => rgbToHex(hexToRgb(a).map((v, i) => v + t * (hexToRgb(b)[i] - v)));

/** Rotate the hue; lightness is clamped to [lMin, lMax] so the result stays vivid. */
function rotateHue(hex, degrees, lMin = 0, lMax = 1) {
  const [r, g, b] = hexToRgb(hex);
  const max = Math.max(r, g, b), min = Math.min(r, g, b), d = max - min;
  let l = (max + min) / 2;
  let h = 0, s = 0;
  if (d) {
    s = d / (1 - Math.abs(2 * l - 1));
    h = max === r ? ((g - b) / d) % 6 : max === g ? (b - r) / d + 2 : (r - g) / d + 4;
  }
  h = (((h * 60 + degrees) % 360) + 360) % 360;
  l = Math.min(lMax, Math.max(lMin, l));
  const c = (1 - Math.abs(2 * l - 1)) * s, x = c * (1 - Math.abs(((h / 60) % 2) - 1)), m = l - c / 2;
  const [r1, g1, b1] = h < 60 ? [c, x, 0] : h < 120 ? [x, c, 0] : h < 180 ? [0, c, x] : h < 240 ? [0, x, c] : h < 300 ? [x, 0, c] : [c, 0, x];
  return rgbToHex([r1 + m, g1 + m, b1 + m]);
}

const isHex = (v) => typeof v === "string" && /^#[0-9a-fA-F]{6}$/.test(v);

/** Text the stroke font can draw: upper case, no accents, unknown characters dropped. */
export function cleanText(text) {
  return String(text).normalize("NFD").replace(/[̀-ͯ]/g, "").toUpperCase()
    .split("").filter((ch) => ch in FONT).join("").replace(/\s+/g, " ").trim();
}

/** Complete a livery and turn it into the palette used by the parts. */
export function resolveLivery(livery = LIVERY) {
  const { text = LIVERY.text, color = LIVERY.color } = livery;
  if (!isHex(color)) throw new Error(`livery color must be #RRGGBB, got ${color}`);
  const accent = livery.accent ?? rotateHue(color, 180, 0.42, 0.6);
  const body = livery.body ?? "#C8CCD2";
  const tail = livery.tail ?? body;
  for (const [k, v] of Object.entries({ accent, body, tail })) if (!isHex(v)) throw new Error(`livery ${k} must be #RRGGBB, got ${v}`);
  const painted = tail.toUpperCase() !== body.toUpperCase();
  const title = cleanText(text);
  const words = title.split(" ").filter(Boolean);
  const monogram = cleanText(livery.monogram ?? (words.length > 1 ? words.slice(0, 2).map((w) => w[0]).join("") : (words[0] ?? "").slice(0, 1)));
  return {
    title,
    monogram,
    colors: {
      ...FIXED_COLORS,
      body,
      nacelle: body,
      tail,
      stripe: color,
      title: color,
      mono2: painted ? accent : color,
      accent,
      mono1: painted ? body : accent,
      windows: mix(color, body, 0.45), // windows on the main cheatline
    },
  };
}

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
/** Cheatlines, by height: main colour over the windows, white line, accent below. */
const CHEATLINE = { top: 211, separator: 197, accent: 189, bottom: 181 };
const COCKPIT = { z: [-205, -148], y: [211, 234] };
/** Passenger windows: one strip laid over the main cheatline (see windowStrips). */
const WINDOWS = { z: [-1560, -235], y: [199, 207] };
/** Airline name above the windows: front of the text, longest run, baseline, cap height. */
const TITLE = { z: -330, length: 560, y: 222, height: 34 };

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
/** Fin monogram: baseline, cap height, chord span it may use (fractions). */
const MONOGRAM = { y: 420, height: 100, chord: [0.14, 0.84] };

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
    [-712, 56, "nacelle"],
    [-760, 56.5, "nacelle"],
    [-805, 54, "nacelle"],
    [-833, 49.5, "nacelle"],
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

/* ------------------------------------------------------------ stroke font */

/**
 * Bold stroke font on a 4 x 6 grid (cap height 6): each glyph is a list of
 * polylines, thickened into quads when painted. Small, readable at a distance,
 * and pure geometry, so no texture is needed.
 */
const O = [[1, 0], [0, 1], [0, 5], [1, 6], [3, 6], [4, 5], [4, 1], [3, 0], [1, 0]];
const P = [[0, 0], [0, 6], [3, 6], [4, 5], [4, 4], [3, 3], [0, 3]];
const FONT = {
  " ": [],
  A: [[[0, 0], [2, 6], [4, 0]], [[0.8, 2.2], [3.2, 2.2]]],
  B: [[[0, 0], [0, 6], [3, 6], [4, 5], [4, 4], [3, 3], [0, 3]], [[3, 3], [4, 2], [4, 1], [3, 0], [0, 0]]],
  C: [[[4, 6], [1, 6], [0, 5], [0, 1], [1, 0], [4, 0]]],
  D: [[[0, 0], [0, 6], [3, 6], [4, 5], [4, 1], [3, 0], [0, 0]]],
  E: [[[4, 6], [0, 6], [0, 0], [4, 0]], [[0, 3], [3, 3]]],
  F: [[[4, 6], [0, 6], [0, 0]], [[0, 3], [3, 3]]],
  G: [[[4, 6], [1, 6], [0, 5], [0, 1], [1, 0], [4, 0], [4, 3], [2, 3]]],
  H: [[[0, 0], [0, 6]], [[4, 0], [4, 6]], [[0, 3], [4, 3]]],
  I: [[[2, 0], [2, 6]], [[1, 6], [3, 6]], [[1, 0], [3, 0]]],
  J: [[[4, 6], [4, 1], [3, 0], [1, 0], [0, 1]]],
  K: [[[0, 0], [0, 6]], [[4, 6], [0, 2]], [[1, 3], [4, 0]]],
  L: [[[0, 6], [0, 0], [4, 0]]],
  M: [[[0, 0], [0, 6], [2, 3], [4, 6], [4, 0]]],
  N: [[[0, 0], [0, 6], [4, 0], [4, 6]]],
  O: [O],
  P: [P],
  Q: [O, [[2, 2], [4, 0]]],
  R: [P, [[2, 3], [4, 0]]],
  S: [[[4, 6], [1, 6], [0, 5], [0, 4], [1, 3], [3, 3], [4, 2], [4, 1], [3, 0], [0, 0]]],
  T: [[[0, 6], [4, 6]], [[2, 6], [2, 0]]],
  U: [[[0, 6], [0, 1], [1, 0], [3, 0], [4, 1], [4, 6]]],
  V: [[[0, 6], [2, 0], [4, 6]]],
  W: [[[0, 6], [1, 0], [2, 4], [3, 0], [4, 6]]],
  X: [[[0, 0], [4, 6]], [[0, 6], [4, 0]]],
  Y: [[[0, 6], [2, 3], [4, 6]], [[2, 3], [2, 0]]],
  Z: [[[0, 6], [4, 6], [0, 0], [4, 0]]],
  0: [O, [[1, 1.5], [3, 4.5]]],
  1: [[[1, 5], [2, 6], [2, 0]], [[1, 0], [3, 0]]],
  2: [[[0, 5], [1, 6], [3, 6], [4, 5], [4, 4], [0, 0], [4, 0]]],
  3: [[[0, 6], [4, 6], [2, 3], [3, 3], [4, 2], [4, 1], [3, 0], [0, 0]]],
  4: [[[3, 0], [3, 6], [0, 2], [4, 2]]],
  5: [[[4, 6], [0, 6], [0, 3], [3, 3], [4, 2], [4, 1], [3, 0], [0, 0]]],
  6: [[[3, 6], [1, 6], [0, 5], [0, 1], [1, 0], [3, 0], [4, 1], [4, 2], [3, 3], [0, 3]]],
  7: [[[0, 6], [4, 6], [1, 0]]],
  8: [[[1, 3], [0, 4], [0, 5], [1, 6], [3, 6], [4, 5], [4, 4], [3, 3], [1, 3], [0, 2], [0, 1], [1, 0], [3, 0], [4, 1], [4, 2], [3, 3]]],
  9: [[[4, 3], [1, 3], [0, 4], [0, 5], [1, 6], [3, 6], [4, 5], [4, 1], [3, 0], [1, 0]]],
  "-": [[[1, 3], [3, 3]]],
  ".": [[[1.7, 0], [2.3, 0]]],
  "'": [[[2, 6], [2, 4.5]]],
};
const GLYPH_ADVANCE = 5.6, SPACE_ADVANCE = 3.6, STROKE = 0.55, SLANT = 0.16;

/**
 * Lay out a text as quads in a flat (u, v) space, u along the reading
 * direction, v up, cap height 6. Returns { quads: [[p0..p3], letterIndex], width }.
 */
function layoutText(text) {
  const quads = [];
  let u = 0, letter = 0;
  for (const ch of text) {
    for (const line of FONT[ch])
      for (let i = 0; i + 1 < line.length; i++) {
        const [a, b] = [line[i], line[i + 1]];
        const len = Math.hypot(b[0] - a[0], b[1] - a[1]) || 1;
        const d = [(b[0] - a[0]) / len, (b[1] - a[1]) / len], n = [-d[1], d[0]];
        const at = (p, s, t) => {
          const x = p[0] + s * d[0] * STROKE + t * n[0] * STROKE, y = p[1] + s * d[1] * STROKE + t * n[1] * STROKE;
          return [u + x + SLANT * y, y];
        };
        quads.push([[at(a, -1, -1), at(b, 1, -1), at(b, 1, 1), at(a, -1, 1)], letter]);
      }
    u += ch === " " ? SPACE_ADVANCE : GLYPH_ADVANCE;
    if (ch !== " ") letter++;
  }
  return { quads, width: Math.max(0, u - (GLYPH_ADVANCE - 4)) };
}

/** Cut a stroke quad [a0, b0, b1, a1] (a -> b along the stroke) into pieces at most `max` long once scaled by `s`. */
function alongStroke(q, s, max) {
  const n = Math.max(1, Math.ceil((Math.hypot(q[1][0] - q[0][0], q[1][1] - q[0][1]) * s) / max));
  const lerp = (p, r, t) => [p[0] + t * (r[0] - p[0]), p[1] + t * (r[1] - p[1])];
  return Array.from({ length: n }, (_, i) => [
    lerp(q[0], q[1], i / n), lerp(q[0], q[1], (i + 1) / n), lerp(q[3], q[2], (i + 1) / n), lerp(q[3], q[2], i / n),
  ]);
}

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
  /** Quad on the outside of a surface whose outward normal points to `side` along x. */
  decal(q, side, color) {
    if (cross(sub(q[1], q[0]), sub(q[2], q[0]))[0] * side > 0) this.quad(q[0], q[1], q[2], q[3], color);
    else this.quad(q[3], q[2], q[1], q[0], color);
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

/** Fuselage section parameters at any z, interpolated between stations. */
function fuselageAt(z) {
  const i = FUSELAGE.findIndex((s) => s[0] <= z);
  if (i === 0) return FUSELAGE[0];
  if (i < 0) return FUSELAGE.at(-1);
  const [a, b] = [FUSELAGE[i - 1], FUSELAGE[i]];
  const t = (z - a[0]) / (b[0] - a[0]);
  return a.map((v, k) => v + t * (b[k] - v));
}

/**
 * Point on the exact section curve at height y, pushed `offset` outwards along x.
 * The 24-gon is inscribed in that curve (and interpolated stations land on the
 * ruled surface between stations), so a decal there can never sink into the skin.
 */
function onFuselage(z, y, side, offset = 0.3) {
  const [, bot, top, yw, w] = fuselageAt(z);
  const c = Math.min(1, y >= yw ? (y - yw) / (top - yw) : (yw - y) / (yw - bot));
  return [CX + side * (w * Math.sqrt(1 - c * c) + offset), y, z];
}

/**
 * Fuselage stations plus extra ones where the livery changes along z.
 * Interpolating the section parameters lands exactly on the ruled surface
 * between two stations, so the shape is unchanged and no triangle has to be
 * cut across.
 */
function fuselageStations(cuts) {
  const stations = [...FUSELAGE];
  for (const z of cuts) if (!stations.some((s) => s[0] === z)) {
    const i = stations.findIndex((s) => s[0] < z);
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
  for (const y of [...Object.values(CHEATLINE), ...COCKPIT.y]) part.split(1, y);
  const inside = (v, [lo, hi]) => v > lo && v < hi;
  part.paint(([, y, z], color) => {
    if (color) return color;
    if (inside(z, COCKPIT.z) && inside(y, COCKPIT.y)) return "window";
    if (y > CHEATLINE.top) return "body";
    if (y > CHEATLINE.separator) return "stripe";
    if (y > CHEATLINE.accent) return "separator";
    if (y > CHEATLINE.bottom) return "accent";
    return "body";
  });
  return part;
}

/** Passenger windows: a thin strip on each side, laid over the main cheatline. */
function windowStrips() {
  const part = new Part("windows", { oriented: true });
  const zs = fuselageStations(WINDOWS.z).map(([z]) => z).filter((z) => z <= WINDOWS.z[1] && z >= WINDOWS.z[0]);
  const [y0, y1] = WINDOWS.y;
  for (const side of [1, -1])
    for (let i = 0; i + 1 < zs.length; i++) {
      const [s, t] = [zs[i], zs[i + 1]];
      part.decal([onFuselage(s, y0, side), onFuselage(t, y0, side), onFuselage(t, y1, side), onFuselage(s, y1, side)], side, "windows");
    }
  return part;
}

/**
 * Airline name on both sides, reading front to back on each side (so it is
 * never mirrored). Long names are scaled down to fit TITLE.length.
 */
function titleText(text) {
  const part = new Part("title", { crease: 10, oriented: true });
  const { quads, width } = layoutText(text);
  if (!quads.length) return part;
  const s = Math.min(TITLE.height / 6, TITLE.length / width);
  const z0 = TITLE.z, z1 = TITLE.z - width * s;
  for (const side of [1, -1])
    for (const [q] of quads)
      // A flat quad's middle would cut under the curved skin: cut each stroke
      // along its length into pieces of at most 8 units (sag < 0.1).
      for (const cell of alongStroke(q, s, 8)) {
        // seen from +x the nose is on the left, so reading goes towards -z
        const pts = cell.map(([u, v]) => onFuselage(side > 0 ? z0 - u * s : z1 + u * s, TITLE.y + v * s, side, 0.5));
        part.decal(pts, side, "title");
      }
  return part;
}

/** Half thickness of the fin at height y on its flat panel (between stations 2 and 3). */
function finHalf(y) {
  const [s0, s1] = [FIN[2], FIN[3]];
  return s0[3] + ((y - s0[0]) / (s1[0] - s0[0])) * (s1[3] - s0[3]);
}

/**
 * Monogram on both sides of the fin, following its sweep. The fin's sides
 * are flat between 20% and 75% chord and at their thickest there, so a
 * decal on the plane `half thickness + offset` never sinks into it.
 */
function finMonogram(text) {
  const part = new Part("monogram", { crease: 10, oriented: true });
  const { quads, width } = layoutText(text);
  if (!quads.length) return part;
  const [s0, s1] = [FIN[2], FIN[3]];
  const lerp = (y, k) => s0[k] + ((y - s0[0]) / (s1[0] - s0[0])) * (s1[k] - s0[k]);
  const chordAt = (y, c) => lerp(y, 1) + c * (lerp(y, 2) - lerp(y, 1));
  // fit the letters in the usable chord at their top (the narrowest row)
  const yTop = MONOGRAM.y + MONOGRAM.height;
  const room = Math.abs(chordAt(yTop, MONOGRAM.chord[1]) - chordAt(yTop, MONOGRAM.chord[0]));
  const s = Math.min(MONOGRAM.height / 6, room / width);
  const centre = (y) => (chordAt(y, MONOGRAM.chord[0]) + chordAt(y, MONOGRAM.chord[1])) / 2;
  for (const side of [1, -1])
    for (const [q, letter] of quads) {
      const pts = q.map(([u, v]) => {
        const y = MONOGRAM.y + v * s, du = (u - width / 2) * s;
        return [CX + side * (finHalf(y) + 0.6), y, centre(y) - side * du];
      });
      part.decal(pts, side, letter % 2 ? "mono2" : "mono1");
    }
  return part;
}

function fin() {
  const part = new Part("fin", { crease: 75 });
  // flat sides between 20% and 75% chord, so the monogram lies on a plane
  const profile = [[1, 0], [0.9, 0.55], [0.75, 1], [0.2, 1], [0.12, 0.92], [0.04, 0.55], [0, 0]];
  const loop = [...profile, ...profile.slice(1, -1).reverse().map(([c, s]) => [c, -s])];
  const rings = sectionRings(FIN, loop, ([y, le, te, h], [c, s]) => [CX + s * h, y, le + c * (te - le)]);
  part.loft(rings, () => "tail");
  part.cap([...rings[0]].reverse(), "tail");
  part.cap(rings.at(-1), "tail");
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
  part.loft([a, b], () => "nacelle");
  part.cap([...a].reverse(), "nacelle");
  part.cap(b, "nacelle");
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
export function buildPlaneParts(livery = LIVERY) {
  const { title, monogram, colors } = resolveLivery(livery);
  const wing = liftingSurface("wingR", WING);
  const stab = liftingSurface("stabR", STABILISER);
  const eng = engine(), pyl = pylon();
  const parts = [
    fuselage(), windowStrips(), titleText(title),
    wing, wing.mirrored("wingL"),
    stab, stab.mirrored("stabL"),
    fin(), finMonogram(monogram),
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
      if (!colors[t.color]) throw new Error(`${p.name}: no colour (${t.color})`);
      t.hex = colors[t.color];
    }
  }
  return parts.filter((p) => p.tris.length);
}

/* -------------------------------------------------------- mesh assembly */

const srgbToLinear = (c) => (c <= 0.04045 ? c / 12.92 : Math.pow((c + 0.055) / 1.055, 2.4));
const hexToLinear = (hex) => hexToRgb(hex).map(srgbToLinear);

/**
 * Indexed arrays (positions, crease-angle normals, linear vertex colours).
 * Normals are smoothed within a part across faces closer than its crease
 * angle; adjacency is by position, so colour borders do not crease lighting.
 */
export function buildPlaneMesh(livery = LIVERY) {
  const parts = buildPlaneParts(livery);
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

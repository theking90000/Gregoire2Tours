/** One bank seen from the flight path (looking along +x). The same
 * section at either end lets any two ledges meet, including during
 * streaming. Half a turn puts the bank on the other side. */
import { box, merge } from "../modeling/index.mjs";
import { frustum } from "./cimes-runway.mjs";

export const DEFAULTS = {
  rim: false, // outer plateaus beyond the first bank
  profile: 0, // near-bank cross sections
  summit: 159, // height above the wash
  spread: 1, // breadth of the mesa
};

// [retreat of the foot, height of the ledge, inclination], in metres.
// The low banks open views of the distant terraces between the narrows.
const banks = [
  [[29, 33, 14], [39, 27, 21], [24, 28, 16], [11, 42, 18], [9, 53, 12]],
  [[7, 63, 12], [3, 72, 9], [9, 62, 18], [16, 59, 21], [23, 45, 18]],
  [[29, 29, 24], [55, 20, 33], [64, 18, 30], [51, 24, 28], [29, 33, 17]],
  [[15, 41, 13], [24, 34, 24], [12, 38, 21], [5, 65, 12], [9, 61, 14]],
  [[14, 44, 13], [11, 53, 17], [9, 52, 13], [31, 31, 25], [41, 30, 26]],
];
const join = [19, 39, 16];

function terrace({ rim, profile }, coarse) {
  const width = rim ? 480 : 384;
  const left = -width / 2;
  const mesh = box({ size: [width, 8, 240], color: "canyon.clay", top: false });
  const colors = rim
    ? ["canyon.mauve", "canyon.haze", "canyon.blush", "canyon.haze"]
    : ["canyon.bank", "canyon.clay", "canyon.rust", "canyon.sienna",
      "canyon.red", "canyon.ochre", "canyon.rust", "canyon.mauve"];
  const sections = [join, ...banks[profile], join];
  const rows = [];
  for (const [j, [foot, height, slope]] of sections.entries()) {
    if (coarse && j % 2 !== 0) continue;
    const z = -120 + j * 40;
    const section = rim
      ? [[0, 64], [foot * 2 + 5, 74], [foot * 2 + 25, height * 0.6 + 91],
        [foot * 2 + 60, height * 0.6 + 98], [width, 118]]
      : [[0, 0], [foot, 0], [foot + slope * 0.46, height * 0.32],
        [foot + slope, height * 0.4], [foot + slope * 1.28, height * 0.84],
        [foot + slope * 1.76, height], [foot + slope * 2.5, height * 1.04],
        [foot + slope * 3 + 48, height * 0.62 + 20], [width, 64]];
    rows.push(section.map(([x, y], i) => {
      const seam = j === 0 || j === sections.length - 1 || i === 0 || i === colors.length;
      const tilt = seam ? 0 : ((j * 13 + i * 5) % 15 - 7);
      return [left + x, y + 8, z + tilt];
    }));
  }
  for (const [i, color] of colors.entries()) {
    for (let j = 1; j < rows.length; ++j) {
      const a = rows[j - 1], b = rows[j];
      mesh.quad(a[i], b[i], b[i + 1], a[i + 1], color);
    }
    // The first and last section can face open water or the city.
    for (const row of [rows[0], rows.at(-1)]) {
      const z = row[i][2];
      const a = row[i], b = row[i + 1];
      const face = [[a[0], 8, z], a, b, [b[0], 8, z]];
      if (z > 0) face.reverse();
      mesh.quad(...face, "canyon.mauve");
    }
  }
  return mesh;
}

// Irregular sandstone shelves, a steep cap rock and a flat summit.
// The lower courses enter the terrace, which slopes under the mesa.
function mesa(x, z, foot, summit, width, length, coarse) {
  const outline = [[-1, -0.28], [-0.72, -0.8], [-0.18, -1], [0.76, -0.86],
    [1, 0.04], [0.73, 0.91], [-0.27, 1], [-0.94, 0.61]];
  const rings = [
    [0, 1, "canyon.mauve"], [0.3, 0.77, "canyon.rust"],
    [0.43, 0.72, "canyon.sienna"], [0.52, 0.56, "canyon.red"],
    [0.66, 0.51, "canyon.ochre"], [0.71, 0.42, "canyon.sienna"],
    [0.96, 0.38, "canyon.ochre"], [1, 0.35],
  ];
  const courses = coarse ? [rings[0], rings[3], rings[5], rings[7]] : rings;
  const y = ([t]) => foot + (summit - foot) * t + 8;
  const section = ([t, r]) => outline.map(([u, v]) =>
    [x + (u * r - t * 0.08) * width, z + (v * r + t * 0.07) * length]);
  return merge(courses.slice(1).map((b, i) => {
    const a = courses[i];
    return frustum(section(a), section(b), y(a), y(b), a[2], b[0] === 1 && "canyon.ochre");
  }));
}

function bank(params, coarse) {
  const p = { ...DEFAULTS, ...params };
  const { rim, summit, spread } = p;
  const offset = (p.profile % 3 - 1) * 13;
  return merge(
    terrace(p, coarse),
    mesa(rim ? 23 : 8, offset, rim ? 70 : 14, summit, (rim ? 194 : 155) * spread, 104, coarse),
    !coarse && !rim && spread > 0.7 &&
      mesa(-62, -offset - 36, 12, summit * 0.76, 69, 70, false),
  );
}

export const build = (params) => bank(params, false);
export const silhouette = (params) => bank(params, true);

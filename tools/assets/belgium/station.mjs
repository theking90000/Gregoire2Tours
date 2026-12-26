// The long axis of the gallery points to Place Léopold (+z). The platform
// roofs run across it. Each end of the hall turns into a fan over the steps.
import { Mesh, beam, loft, merge, prism, repeat } from "../modeling/index.mjs";
import { block, glass, iron, limestone, panel, slate, zinc } from "./masonry.mjs";

const white = "chrome.light", shade = "chrome", sky = "chaser.canopy";
const end = 66;
const deck = 8.6;

function rib(a, b, width, depth = width) {
  return beam(a, b, { width, depth, color: white });
}

// Radial section, from the underside up to the ridge of the skylight.
// Using the same section at the straight and rounded parts avoids seams.
const section = [
  [0, 6.7, slate], [11.4, 6.7, shade], [13.6, deck, white],
  [13.9, 9.5, glass], [15.8, 14.4, "glazing"], [16.5, 16, white],
  [16.5, 16.65, shade], [15.5, 18.4, white], [12.4, 20.25, white],
  [8.6, 21.3, white], [4.1, 21.65, "port.rib"], [0, 23.35],
];

function hall() {
  const mesh = new Mesh();
  for (let i = 1; i < section.length; i++) {
    const [x, y, color] = section[i - 1], [u, v] = section[i];
    mesh.quad([x, y, -end], [u, v, -end], [u, v, end], [x, y, end], color);
  }
  const span = 2 * end / 18;
  const side = merge(
    mesh,
    repeat(18, (i) => {
      const z = -end + i * span;
      const foot = [13.7, 9.1, z + span / 2];
      return [
        rib(foot, [16.6, 16.2, z], 0.44, 0.65),
        rib(foot, [16.6, 16.2, z + span], 0.44, 0.65),
        rib([4.1, 21.68, z], [0, 23.4, z], 0.22),
        rib([4.1, 21.68, z + span / 2], [0, 23.4, z + span / 2], 0.22),
      ];
    }),
    block(4.05, 21.53, 0, 0.43, 0.33, 2 * end, white),
    block(13.45, 8.6, 0, 1.12, 0.55, 2 * end, white),
  );
  return merge(side, side.scale([-1, 1, 1]), block(0, 23.2, 0, 0.42, 0.3, 2 * end, white));
}

function fan() {
  const mesh = new Mesh();
  const bars = [];
  const sectors = 20;
  // The canopy flares away from the much shorter radius of the hall.
  // Its inner ring follows the white eaves and the outer rim lifts at the tip.
  function point(i, t, lift = 0) {
    const a = i * Math.PI / sectors;
    const s = Math.sin(a);
    return [(16.5 + t * 3.2) * Math.cos(a), 16.2 + t * (0.45 + 1.3 * s) + lift,
      end + (16.5 + 21 * t) * s];
  }
  for (let i = 0; i < sectors; i++) {
    const radial = (j, r, y) => [r * Math.cos(j * Math.PI / sectors), y, end + r * Math.sin(j * Math.PI / sectors)];
    for (let k = 1; k < section.length; k++) {
      const [x, y, color] = section[k - 1], [u, v] = section[k];
      mesh.quad(radial(i, x, y), radial(i, u, v), radial(i + 1, u, v), radial(i + 1, x, y), color);
    }
    const a = point(i, 0), b = point(i + 1, 0), c = point(i + 1, 1), d = point(i, 1);
    // Alternate clear openings with blue panes. The game has no alpha
    // blending for architecture; open bays let the sun through the fan.
    if (Math.min(i, sectors - i - 1) % 3 !== 1) mesh.quad(a, b, c, d, sky).quad(a, d, c, b, "glazing");
    bars.push(
      rib(a, d, 0.4, 0.56),
      rib(d, c, 0.74, 0.87),
      rib(radial(i, 13.85, 9), a, 0.33),
    );
    for (let ring = 1; ring < 6; ring++) {
      const t = ring / 6;
      // A thin mullion seen from above and from the foot of the stairs.
      for (const h of [-0.09, 0.09]) {
        const p = (j, r) => point(j, r, h);
        const band = [p(i, t), p(i + 1, t), p(i + 1, t + 0.014), p(i, t + 0.014)];
        if (h < 0) band.reverse();
        mesh.quad(...band, white);
      }
    }
  }
  return merge(mesh, bars, rib(point(sectors, 0), point(sectors, 1), 0.4, 0.56));
}

function stairs() {
  const count = 36, rise = deck / count, run = 18 / count;
  const steps = new Mesh();
  for (let i = 0; i < count; i++) {
    const z = 99 - run * i, y = rise * i;
    const a = [-5, y + rise, z], b = [5, y + rise, z];
    steps.quad([-5, y, z], [5, y, z], b, a, i % 2 ? slate : "cimes.graphite")
      .quad(a, b, [5, y + rise, z - run], [-5, y + rise, z - run], limestone);
  }
  const escalator = merge(
    beam([6.2, 0.23, 99], [6.2, 8.55, 80.9], { color: iron, width: 2.4, depth: 0.4 }),
    [5.06, 7.35].map((x) => [
      rib([x, 0.64, 99.3], [x, 8.9, 80.8], 0.46, 1.4),
      beam([x, 1.06, 99.62], [x, 9.61, 81.12], { color: zinc, width: 0.23, ends: zinc }),
    ]),
  );
  return merge(
    steps, escalator, escalator.scale([-1, 1, 1]),
    prism([[-99, 0], [-81, 8.55], [-80, 7.15], [-96, 0]], { length: 14.2, color: shade })
      .rotateY(Math.PI / 2),
    block(0, 0, 73, 9.2, 6.82, 16, glass),
    block(0, 7.77, 80.22, 10, 0.83, 4.7, shade),
    block(0, deck, 81.6, 9.7, 4.65, 1.95, iron),
    repeat(4, (i) => panel((i - 1.5) * 2.22, 8.66, 82.64, 2.05, 2.95, glass)),
    repeat(7, (i) => rib([(i - 3) * 1.5, 12.9, 82.63], [(i - 3) * 2.35, 16.36, 82.6], 0.26)),
    rib([-5, 13, 82.65], [5, 13, 82.65], 0.48),
    [-1, 1].map((s) => [
      rib([s * 4.82, 8.6, 82.6], [s * 2.7, 13, 82.7], 0.37),
      block(s * 9.3, 0, 72, 2.2, 0.6, 2.3, limestone),
      rib([s * 9.3, 0.4, 72], [s * 7.4, 6.92, 72], 1.7),
      rib([s * 9.3, 0.4, 72], [s * 10.7, 6.92, 68], 1.15),
    ]),
    rib([0, 1.16, 98.95], [0, 9.56, 81.15], 0.14),
    repeat(7, (i) => block(0, i * 6 * rise, 98.91 - 2.96 * i, 0.13, 1.16, 0.13, shade)),
  );
}

// A pair of slender leaves rises to the side of the bridge. Over the platform
// they flatten out into a shallow butterfly section with an open centre.
function platformRoof() {
  const sections = [[11, 11.6, 1], [18, 8.7, 1.6], [28, 6.3, 2.8], [46, 5.85, 4], [70, 5.85, 4]];
  const leaf = loft(sections.map(([z, y, width]) => ({
    z, points: [[0, y], [width, y + 0.72], [width, y + 1.06], [0, y + 0.64]],
  })), { color: (side) => side === 0 ? shade : white, front: white, back: white })
    .map(([x, y, z]) => [x + Math.max(0, (46 - z) / 35) * 3, y, z]);
  const side = merge(
    leaf, leaf.scale([-1, 1, 1]),
    [32, 58].map((z) => [
      block(0, 0.8, z, 0.64, 3.4, 0.94, shade),
      rib([0, 3.2, z], [-2.3, 6.72, z - 4.3], 0.72),
      rib([0, 3.2, z], [2.3, 6.49, z + 4.3], 0.72),
    ]),
    block(0, 0.8, 8.8, 2.2, 5.92, 3.8, white),
    rib([0, 3.4, 9], [0, 6.6, 14], 1.75),
  );
  return merge(side, side.scale([1, 1, -1])).rotateY(Math.PI / 2);
}

function platform() {
  return merge(
    block(0, 0, 0, 140, 0.81, 8.5, limestone),
    [-4, 4].map((z) => block(0, 0.81, z, 140, 0.06, 0.47, "trim")),
    platformRoof(),
  );
}

function track(length = 140) {
  return merge(
    block(0, 0, 0, length, 0.12, 3.15, slate),
    [-0.72, 0.72].map((z) => block(0, 0.12, z, length, 0.14, 0.16, zinc)),
  );
}

function stationBridge() {
  const entrance = merge(fan(), stairs());
  const island = platform();
  return merge(
    hall(), entrance, entrance.rotateY(Math.PI),
    // Three rail islands, one shared with buses, then the bus island.
    [-36, -18, 0, 18, 36].map((z) => island.translate([0, 0, z])),
    [-41.95, -30.05, -23.95, -12.05, -5.95, 5.95, 12.05].map((z) => track().translate([0, 0, z])),
    [-54, 54].map((z) => [-8, 8].map((x) => [
      block(x, 0, z, 2.8, 4.1, 2.7, shade),
      rib([x, 3.2, z], [x, 6.7, z - 4.3], 2.15),
      rib([x, 3.2, z], [x, 6.7, z + 4.3], 2.15),
    ])),
  );
}

// Repeat every 24 m, starting 82 m either side of the station centre.
function extension() {
  const shelter = prism([[-4, 6.57], [0, 5.85], [4, 6.57], [4, 6.91], [0, 6.49], [-4, 6.91]],
    { length: 24, color: white });
  return merge(
    block(0, 0, 0, 8.5, 0.81, 24, limestone), shelter,
    block(0, 0.81, 0, 0.64, 3.4, 0.94, shade),
    [-1, 1].map((s) => [
      block(s * 4, 0.81, 0, 0.47, 0.06, 24, "trim"),
      rib([0, 3.2, 0], [s * 2.3, 6.49, s * 4.3], 0.72),
      block(0, 1.22, s * 4, 1.08, 0.15, 6.6, "trunk"),
      block(0, 1.35, s * 4, 0.14, 0.54, 6.6, "trunk"),
      [2, 6].map((z) => block(0, 0.81, s * z, 0.78, 0.41, 0.18, iron)),
    ]),
  );
}

export const station = [
  { id: "station", name: "Gare de Mons", build: stationBridge },
  { id: "platform", name: "Quai et marquise", build: extension },
  { id: "track", name: "Voie ferrée", build: () => merge(
    track(24),
    repeat(32, (i) => block((i - 15.5) * 0.75, 0.12, 0, 0.25, 0.06, 2.65, limestone)),
  ).rotateY(Math.PI / 2) },
];

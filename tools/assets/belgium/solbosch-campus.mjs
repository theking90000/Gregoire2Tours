// Solbosch. The three façades face the square or avenue at +z. The right
// angle of the library, seen from avenue Paul Héger, also looks towards +x.
import { beam, box, cylinder, extrude, merge, prism, repeat } from "../modeling/index.mjs";
import { block, brick, glass, iron, limestone, panel, sides, slate, wine, wood, zinc } from "./masonry.mjs";

const white = "trim";

// White four-light windows, charcoal spandrels between floors, closely
// spaced bars at pavement level and wide brick piers on the two squares.
function laboratory(bays, square = false) {
  const pitch = 5, width = bays * pitch;
  const pier = 1.53;
  return merge(
    repeat(4, (i) => {
      const y = 0.35 + i * 4.52;
      return [
        panel(0, y, 0.045, width, 3.04, i ? "cimes.darkglass" : iron),
        panel(0, y + 2.26, 0.09, width, 0.17, white),
        square && panel(0, y + 2.94, 0.11, width, 0.1, white),
        panel(0, y + 3.05, 0.05, width, 1.46, "port.joint"),
        square && panel(0, y + 3.28, 0.08, width, 0.74, "hangar.inside"),
        square ? block(0, y - 0.18, 0.13, width, 0.21, 0.45, limestone)
          : panel(0, y - 0.19, 0.11, width, 0.22, limestone),
      ];
    }),
    repeat(bays + 1, (i) => {
      const x = (i - bays / 2) * pitch;
      if (!square) return panel(x, 0, 0.17, pier, 18.41, brick);
      return [
        block(x, 0, 0.23, pier, 18.59, 0.56, brick),
        panel(x, 4.48, 0.56, pier, 0.4, limestone),
        panel(x, 0, 0.57, pier, 1.25, slate),
        i % 3 === 0 && block(x + 0.54, 0.12, 0.54, 0.16, 18.51, 0.22, iron),
      ];
    }),
    square && repeat(bays, (i) => {
      const x = (i - (bays - 1) / 2) * pitch;
      return repeat(4, (j) => {
        const bars = j ? 3 : 7;
        return repeat(bars, (k) => panel(x + ((k + 1) / (bars + 1) - 0.5) * (pitch - pier),
          0.35 + j * 4.52, 0.143, j ? 0.128 : 0.086, 3.04, white));
      });
    }),
  );
}

// The blue panels at U have their lower right corner cut off. The larger
// mark hangs beside the door, with a second sign above the transom.
function labSign(letterName) {
  const plaque = prism([[-0.8, 0], [0.27, 0], [0.8, 0.53], [0.8, 1.6], [-0.8, 1.6]],
    { length: 0.14, color: "port.navy" });
  const letter = prism([[-0.38, 1.31], [-0.38, 0.57], [-0.31, 0.39], [-0.15, 0.31], [0.15, 0.31],
    [0.31, 0.39], [0.38, 0.57], [0.38, 1.31], [0.2, 1.31], [0.2, 0.61], [0.14, 0.5], [-0.14, 0.5],
    [-0.2, 0.61], [-0.2, 1.31]], { length: 0.06, color: white });
  if (!letterName) return merge(plaque, letter.translate([0, 0, 0.09]));
  const rightStem = letterName === "d" || letterName === "a";
  const height = letterName === "d" || letterName === "b" ? 0.91 : 0.56;
  return merge(
    plaque, letter.scale([0.75, 0.85, 1]).translate([-0.34, 0.21, 0.09]),
    panel(0.35, 0.48, 0.13, 0.51, 0.52, white),
    panel(0.35, 0.59, 0.18, 0.28, 0.29, "port.navy"),
    letterName === "c" ? panel(0.53, 0.59, 0.19, 0.18, 0.29, "port.navy")
      : panel(rightStem ? 0.53 : 0.16, 0.47, 0.16, 0.15, height, white),
  );
}

function labEntrance(letterName) {
  return merge(
    block(0, 0, 0.26, 3.57, 4.33, 0.54, "port.joint"),
    block(0, 4.28, 0.41, 4.13, 0.26, 1.16, limestone),
    panel(0, 0.04, 0.57, 3.32, 3.09, white),
    sides.map((s) => [
      panel(0.82 * s, 0.03, 0.62, 1.47, 2.21, iron),
      panel(0.82 * s, 2.38, 0.62, 1.47, 0.63, glass),
      block(1.9 * s, 0, 1.32, 0.29, 0.67, 2.84, "port.joint"),
      block(1.9 * s, 0.67, 1.32, 0.39, 0.09, 2.96, limestone),
    ]),
    panel(0, 0.01, 0.67, 1.27, 2.21, "intake.dark"),
    sides.map((s) => panel(s * 0.7, 0.08, 0.71, 0.08, 2.12, zinc)),
    panel(1.18, 1.13, 0.68, 0.37, 0.51, "port.edge"),
    panel(1.18, 1.55, 0.72, 0.37, 0.09, "port.ship"),
    panel(-1.28, 1.09, 0.68, 0.22, 0.59, zinc),
    block(0, 0, 1.44, 3.69, 0.078, 2.63, "port.concrete"),
    labSign().translate([2.5, 2.64, 0.64]),
    labSign(letterName).scale(0.56).translate([0, 3.25, 0.62]),
  );
}

// Alternating safety ladders and small metal landings face Square Groupe G.
function fireEscape(side) {
  return merge(
    repeat(4, (i) => {
      const y = i * 4.52;
      const x = side * (i % 2 ? 1.88 : -1.88);
      return [
        block(0, y + 4.34, 1.08, 4.51, 0.18, 1.43, zinc),
        block(0, y + 5.41, 1.74, 4.49, 0.11, 0.12, limestone),
        repeat(5, (j) => block(j - 2, y + 4.5, 1.73, 0.068, 0.94, 0.075, limestone)),
        sides.map((s) => block(x + s * 0.33, y, 1.82, 0.096, 4.57, 0.16, "chrome")),
        repeat(10, (j) => panel(x, y + 0.18 + j * 0.43, 1.905, 0.61, 0.064, limestone)),
        beam([x, y + 2.76, 0.35], [x, y + 4.38, 1.76], { width: 0.15, color: iron }),
      ];
    }),
    // Utility pipes entering the wall beside the doors.
    block(-side * 2.51, 0, 0.82, 0.12, 3.2, 0.12, "scaffold.plank"),
    block(-side * 2.13, 3.16, 0.82, 0.89, 0.11, 0.13, "scaffold.plank"),
    block(-side * 1.72, 3.14, 0.39, 0.12, 0.11, 0.93, "scaffold.plank"),
  );
}

function labWing() {
  return merge(
    block(0, 0, 0, 14, 18.63, 64, brick),
    block(0, 18.63, 0, 14.56, 0.54, 64.63, limestone),
    block(0, 19.17, 0, 13.62, 0.09, 63.53, slate),
    sides.map((s) => laboratory(12, false).rotateY(s * Math.PI / 2).translate([s * 7, 0, 0])),
    laboratory(2, false).rotateY(Math.PI).translate([0, 0, -32]),
  );
}

// A pair of narrow, open courts, with a steel escape crossing the gap
// between wings. Landings alternate between the centre and the walls.
function escapeStairs() {
  return repeat(4, (i) => {
    const y = 4.52 * i;
    return [
      block(0, y + 2.12, 0, 2.47, 0.26, 2.12, zinc),
      sides.map((s) => [
        block(s * 4.09, y + 4.39, 0, 2.15, 0.24, 2.16, zinc),
        beam([s, y + 2.25, 0.47], [3.27 * s, y + 4.56, 0.47], { width: 1.06, depth: 0.2, color: zinc }),
        beam([s, y + 2.25, -0.47], [3.27 * s, y + 0.08, -0.47], { width: 1.06, depth: 0.2, color: zinc }),
      ]),
    ];
  });
}

function buildingU() {
  const wing = labWing();
  return merge(
    block(0, 0, 0, 140, 18.64, 15, brick),
    block(0, 18.64, 0, 140.6, 0.61, 15.6, limestone),
    block(0, 19.25, 0, 139.6, 0.23, 14.45, slate),
    laboratory(27, true).translate([0, 0, 7.5]),
    laboratory(13, true).rotateY(Math.PI).translate([0, 0, -7.5]),
    sides.map((s) => [
      labEntrance(s > 0 ? "b" : "c").translate([s * 30, 0, 7.5]),
      labEntrance(s > 0 ? "a" : "d").rotateY(Math.PI).translate([s * 25, 0, -7.5]),
      fireEscape(s).rotateY(Math.PI).translate([s * 20, 0, -7.5]),
      laboratory(2, false).rotateY(s * Math.PI / 2).translate([s * 70, 0, 0]),
      wing.translate([s * 63, 0, -39.5]),
      wing.scale([0.85, 1, 0.68]).translate([s * 40, 0, -29.26]),
      block(s * 51, 0, -13.1, 12, 18.44, 11.32, wine),
      escapeStairs().translate([s * 51, 0, -45]),
      block(s * 51, 19.48, 0, 34, 3.33, 12, "cimes.darkglass"),
      block(s * 51, 19.55, 0, 34.17, 0.72, 12.21, white),
      repeat(14, (i) => panel(s * 51 - 16.25 + 2.5 * i, 20.25, 6.08, 0.19, 2.54, white)),
      block(s * 51, 22.81, 0, 34.4, 0.48, 12.48, white),
    ]),
    repeat(12, (i) => box({ size: [10.78, 0.43, 4.45], at: [63, 19.26, -68 + i * 5.18],
      topScale: 0.98, color: zinc, top: "cimes.darkglass" })),
    repeat(5, (i) => block(-62, 19.26, -64 + i * 11.7, 9.91, 1.42, 7.48, "rooftop")),
  );
}

// The tall entrance and the low wing share the same ground-floor glazing.
// Uneven square openings break up the split concrete masonry on the lawn.
function seminarWindows() {
  const panes = [
    [0, 1], [1, 4], [2, 2], [3, 5], [4, 0], [5.4, 2.5, 2.65], [8, 1], [8, 5], [10, 3],
    [11.4, 1], [13, 4], [14, 2], [15.8, 5, 1.74], [17.6, 0.3], [19, 3], [20.6, 4],
    [21.4, 1.5, 2.04], [23.9, 3.5], [25.31, 0.5], [26.71, 5], [28.6, 1.31], [30, 5],
    [30.74, 2.51, 2.09], [33, 0.82], [33, 5],
  ];
  return merge(panes.map(([x, y, size = 0.94]) => [
    block(x, y, 0.04, size, size, 0.18, iron),
    panel(x, y + 0.1, 0.15, size - 0.2, size - 0.2, "cimes.darkglass"),
  ]));
}

function auditorium() {
  const fins = repeat(23, (i) => block(0, 4.62 + i * 0.6, 0.19, 10.83, 0.18, 0.62, iron));
  return merge(
    block(0, 0, 0, 54.41, 4.47, 25.8, "port.joint"),
    panel(-3.65, 0.45, 12.96, 46, 3.94, glass),
    repeat(24, (i) => panel(-26.32 + i * 1.96, 0.45, 13.02, 0.16, 3.94, iron)),
    block(-13.11, 0, 13.16, 10.97, 4.52, 0.76, slate),
    // Raised identification letter on the door under the cantilever.
    prism([[-0.93, 0], [-0.93, 3.34], [-0.46, 3.34], [-0.46, 1.97], [0.35, 3.34],
      [0.97, 3.34], [-0.05, 1.73], [1, 0], [0.34, 0], [-0.46, 1.36], [-0.46, 0]],
      { length: 0.29, color: white }).translate([-19.69, 0.84, 13.02]),
    repeat(5, (i) => block(-15.53, i * 0.16, 14.73 - i * 0.22, 24.62, 0.16, 4.59 - i * 0.44, limestone)),
    block(-17.71, 4.47, -0.27, 21.05, 14, 27.68, white),
    block(-13.13, 4.5, 9.98, 10.54, 14.06, 7.85, glass),
    fins.translate([-13.13, 0, 13.99]),
    fins.scale([0.72, 1, 1]).rotateY(Math.PI / 2).translate([-7.75, 0, 10.22]),
    block(-17.74, 18.47, -0.25, 20.25, 0.28, 26.82, "farm.hedge"),
    repeat(4, (i) => [
      block(-22.77, 18.75, i * 4.2 - 9, 4.21, 0.61, 2.24, "cimes.glass"),
      block(-22.77, 19.36, i * 4.2 - 9, 4.39, 0.09, 2.36, zinc),
    ]),
    block(10.49, 4.47, 0, 35.33, 11.38, 26.31, white),
    block(10.48, 15.85, 0, 34.42, 0.18, 25.47, "farm.clover"),
    seminarWindows().translate([-6.08, 5.43, 13.155]),
    seminarWindows().scale([0.72, 1, 1]).rotateY(Math.PI / 2).translate([28.155, 5.43, 12]),
    seminarWindows().rotateY(Math.PI).translate([27, 5.43, -13.155]),
    sides.map((s) => panel(s * 1.93, 0.77, 27.26, 2.51, 2.23, iron).rotateY(Math.PI / 2)),
    // Service doors on the closed side of the auditorium.
    repeat(3, (i) => merge(
      block(0, 0, 0.12, 3.37, 3.28, 0.61, zinc),
      panel(0, 0.04, 0.46, 3, 3.05, slate),
      panel(0, 0.04, 0.49, 0.12, 3.05, iron),
      block(0, 3.31, 0.27, 4.06, 0.26, 1.53, limestone),
    ).rotateY(-Math.PI / 2).translate([-27.21, 0, i * 7 - 7])),
    block(2.83, 0, -12.91, 13.42, 3.81, 0.19, glass),
    repeat(7, (i) => panel(2.25 * i - 9.58, 0.06, 13.06, 0.13, 3.75, iron).rotateY(Math.PI)),
  );
}

// The two wings of the reading room meet at a glazed stairwell. Its
// opening narrows at each setback, leaving a slit down to the doors.
function readingRoom() {
  const glazing = repeat(6, (i) => repeat(5, (j) => {
    const x = 4.35 * (j - 2), y = 1.3 + i * 4.21;
    return [
      panel(x, y, 0.05, 2.39, 2.36, iron),
      panel(x, y + 0.14, 0.08, 2.07, 2.07, glass),
      panel(x, y, 0.11, 0.16, 2.35, slate),
      panel(x, y + 1.39, 0.14, 2.38, 0.12, slate),
    ];
  }));
  function storey(y, height, reveal) {
    const cut = 24.62 - reveal;
    const footprint = [[-25, 25], [cut, 25], [cut, 24.62], [24.62, 24.62],
      [24.62, cut], [25, cut], [25, -25]];
    const panes = merge(
      panel(-reveal / 2, 0, 0.04, reveal, height, "cimes.darkglass"),
      repeat(Math.round(height), (i) => panel(-reveal / 2, i, 0.08, reveal, 0.24, iron)),
    );
    return merge(
      extrude(footprint, { height, color: "chrome.light", top: zinc, bottom: y ? limestone : false }),
      merge(panes, panes.scale([-1, 1, 1]).rotateY(Math.PI / 2)).translate([24.62, 0, 24.62]),
    ).translate([0, y, 0]);
  }
  const doors = merge(
    panel(21.54, 0.01, 24.75, 4.58, 5.07, wood),
    sides.map((s) => panel(21.54 + s * 1.08, 0.87, 24.81, 1.68, 3.31, glass)),
    block(21.54, 5.11, 24.89, 5.13, 0.31, 1.11, iron),
  );
  const narrow = merge(panel(0, 0.2, 0.04, 2.14, 24.42, iron),
    repeat(22, (i) => panel(0, 0.5 + 1.08 * i, 0.09, 2.09, 0.17, zinc)));
  return merge(
    storey(0, 10.5, 6), storey(10.5, 9.2, 3.17), storey(19.7, 8.8, 1.21),
    extrude([[-23, 24], [18, 24], [24, 18], [24, -23]], { height: 0.46, at: [0, 28.5, 0], color: slate }),
    doors, doors.scale([-1, 1, 1]).rotateY(Math.PI / 2),
    glazing.translate([0, 0, 25]), glazing.rotateY(Math.PI / 2).translate([25, 0, 0]),
    narrow.translate([-15.9, 0, 25]), narrow.rotateY(Math.PI / 2).translate([25, 0, -15.9]),
    // A half-round projection on the hypotenuse.
    cylinder({ at: [0, 0, 0], radius: 9.33, height: 28.58, sides: 16, color: slate, top: limestone }),
    repeat(6, (i) => cylinder({ at: [0, 1.24 + i * 4.19, 0], radius: 9.48, height: 2.33, sides: 16, color: glass })),
    sides.map((s) => repeat(6, (i) => merge(
      panel(0, 0, 0.06, 18.65, 2.42, glass),
      repeat(6, (j) => panel((j - 2.5) * 2.81, 0, 0.11, 0.17, 2.42, iron)),
    ).translate([s * 20.87, 1.33 + i * 4.2, 0]).rotateY(-3 * Math.PI / 4))),
    repeat(2, (i) => block(8 + i * 4.5, 28.96, 12, 3.9, 0.62, 13, zinc)),
  );
}

export const campus = [
  { id: "building-u", name: "Bâtiment U · Square Groupe G", build: buildingU },
  { id: "building-k", name: "Bâtiment K · Auditoire", build: auditorium },
  { id: "building-nb", name: "Bibliothèque Simone Veil · NB", build: readingRoom },
];

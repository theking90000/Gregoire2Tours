// The wall is at z = 0. Keep glazing and painted detail on its outer face,
// reserve depth for the stone reveals, projecting cornices and rooflines.
import { Mesh, box, merge, prism, regularPolygon, repeat } from "../modeling/index.mjs";

export const cream = "belgium.cream", stone = "belgium.stone", limestone = "belgium.limestone";
export const slate = "belgium.slate", zinc = "belgium.zinc", copper = "belgium.copper";
export const glass = "belgium.glass", iron = "belgium.iron", gold = "belgium.gold";
export const brick = "belgium.brick", wine = "belgium.wine", wood = "belgium.wood";

export function block(x, y, z, width, height, depth, color) {
  return box({ at: [x, y, z], size: [width, height, depth], color, bottom: y > 0 && color });
}

export function panel(x, y, z, width, height, color) {
  const a = x - width / 2, b = x + width / 2;
  return new Mesh().quad([a, y, z], [b, y, z], [b, y + height, z], [a, y + height, z], color);
}

export function pediment(width, rise, color, depth = 0.42) {
  return prism([[-width / 2, 0], [width / 2, 0], [0, rise]], { length: depth, color });
}

// From the sill up to the apex. A pointed Gothic arch or a round arcade.
export function arch(width, height, pointed = true) {
  const r = width / 2;
  const spring = height - (pointed ? 1.35 : 1) * r;
  const shoulder = height - (pointed ? 0.54 : 0.29) * r;
  return [
    [-r, 0], [r, 0], [r, spring], [r * 0.7, shoulder], [0, height], [-r * 0.7, shoulder], [-r, spring],
  ];
}

// The frame slopes back into the opening. It and the glass share an edge
// so even a long row of windows needs very few triangles.
export function windowBay(width, height, frame, pane = glass, shape = "square") {
  const rectangular = shape === "square";
  const border = Math.min(0.22, width * 0.09);
  const contour = (w, h) => rectangular
    ? [[-w / 2, 0], [w / 2, 0], [w / 2, h], [-w / 2, h]]
    : arch(w, h, shape === "pointed");
  const outer = contour(width, height).map(([x, y]) => [x, y, 0.15]);
  const inner = contour(width - 2 * border, height - 2 * border).map(([x, y]) => [x, y + border, 0.03]);
  const mesh = new Mesh();
  for (let i = 0; i < outer.length; i++) {
    const j = (i + 1) % outer.length;
    mesh.quad(outer[i], outer[j], inner[j], inner[i], frame);
    if (i > 0 && j !== 0) mesh.triangle(inner[0], inner[i], inner[j], pane);
  }
  return mesh;
}

export function windowCross(width, height, color, pointed = false) {
  const bar = Math.min(width * 0.065, 0.15);
  return merge(
    panel(0, 0.08, 0.07, bar, height - (pointed ? width * 0.18 : 0.16), color),
    panel(0, height * 0.58, 0.08, width * 0.92, bar, color),
  );
}

export function dormer(width, height, color) {
  const rise = width * 0.55;
  return merge(
    block(0, 0, -1.6, width, height, 3.2, color),
    windowBay(width * 0.8, height * 0.95, zinc, iron),
    pediment(width * 1.24, rise, slate, 3.65).translate([0, height, -1.6]),
    pediment(width * 0.95, rise * 0.74, color, 0.1).translate([0, height + 0.04, 0.24]),
  );
}

export function clock(radius, face, rim, hands) {
  const mesh = new Mesh();
  const circle = regularPolygon(16, 1);
  for (const [i, [x, y]] of circle.entries()) {
    const [u, v] = circle[(i + 1) % circle.length];
    mesh.triangle([0, 0, 0.05], [0.72 * x, 0.72 * y, 0.05], [0.72 * u, 0.72 * v, 0.05], face);
    mesh.quad([0.72 * x, 0.72 * y, 0.05], [x, y, 0], [u, v, 0], [0.72 * u, 0.72 * v, 0.05], rim);
  }
  const tick = (angle, start, end, width, z, color) =>
    panel(0, start, z, width, end - start, color).map(([x, y]) => [
      x * Math.cos(angle) - y * Math.sin(angle), x * Math.sin(angle) + y * Math.cos(angle), z,
    ]);
  return merge(
    mesh,
    repeat(12, (i) => tick(i * Math.PI / 6, 0.73, 0.95, 0.09, 0.06, gold)),
    tick(0.94, -0.07, 0.54, 0.1, 0.08, hands),
    tick(-1.06, -0.06, 0.79, 0.07, 0.09, hands),
  ).scale(radius);
}

export const sides = [-1, 1];

export function lancet(x, y, z, width, height, color) {
  const top = y + height, spring = top - width * 0.48;
  return panel(x, y, z, width, spring - y, color)
    .triangle([x - width / 2, spring, z], [x + width / 2, spring, z], [x, top, z], color);
}

// Open arch between two piers. Build only the faces visible from the street
// and under the vault. The piers close both ends, a cornice closes the top.
export function arcade(count, span, height, pier, depth, color) {
  const width = count * span, radius = (span - pier) / 2;
  const spring = height - radius * 0.95;
  const half = depth / 2;
  const vault = new Mesh();
  const profile = [
    [-radius, spring], [-radius * 0.72, spring + radius * 0.46],
    [0, height - 0.12], [radius * 0.72, spring + radius * 0.46], [radius, spring],
  ];
  for (let i = 1; i < profile.length; i++) {
    const [a, low] = profile[i - 1], [b, high] = profile[i];
    vault.quad([a, low, half], [b, high, half], [b, height, half], [a, height, half], color);
    vault.quad([b, high, -half], [a, low, -half], [a, height, -half], [b, height, -half], color);
    vault.quad([a, low, -half], [b, high, -half], [b, high, half], [a, low, half], color);
  }
  return merge(
    repeat(count, (i) => vault.translate([(i + 0.5) * span - width / 2, 0, 0])),
    repeat(count + 1, (i) => box({ size: [pier, height, depth], at: [i * span - width / 2, 0, 0], color, top: false })),
  );
}

// Roof ridge parallel to x. The little hipped dormers are open at the back,
// where they run into the slope.
export function saddle(width, depth, height, ends) {
  return prism([[-depth / 2, 0], [depth / 2, 0], [0, height]], {
    length: width, color: slate, ends,
  }).rotateY(Math.PI / 2);
}

export function hippedDormer(x, y, z, width, color) {
  const r = width / 2;
  const a = [-r, 0, 0], b = [r, 0, 0], c = [r, width, 0], d = [-r, width, 0];
  const tip = [0, width * 1.4, -width], left = [-r, width, -width], right = [r, width, -width];
  return new Mesh()
    .quad(a, b, c, d, iron)
    .triangle(b, right, c, color).triangle(a, d, left, color)
    .triangle(d, c, tip, color).triangle(c, right, tip, zinc).triangle(left, d, tip, zinc)
    .translate([x, y, z]);
}

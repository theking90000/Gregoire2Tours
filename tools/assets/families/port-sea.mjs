/**
 * Water tile with level borders that meet in either direction. A broken,
 * slightly rippled surface, long facets across the view, short white glints
 * on a few crests. The grid follows the curvature of the distant horizon.
 */
import { Mesh } from "../modeling/index.mjs";

export const DEFAULTS = {
  width: 480, // across the view
  length: 120,
  palette: "port", // water colour roles
  phase: 0, // stagger the waves on adjacent tiles
};

export function build(params) {
  const { width, length, phase, palette } = { ...DEFAULTS, ...params };
  const mesh = new Mesh();
  const cols = 12, rows = 16;
  const point = (i, j) => {
    const boundary = !i || !j || i === cols || j === rows;
    const wave = Math.sin(i * 5 + j * 2.4 + phase);
    const x = width * (i / cols - 0.5), z = length * (j / rows - 0.5);
    return boundary ? [x, 1, z] : [x + 9 * wave, 1 + 0.12 * wave, z + Math.sin(i * 8 + j)];
  };
  const colours = [`${palette}.swell`, `${palette}.sea`, `${palette}.sea`, `${palette}.trough`, `${palette}.sea`];
  const shade = (index) => colours[index % colours.length];
  for (let i = 0; i < cols; ++i) {
    for (let j = 0; j < rows; ++j) {
      const a = point(i, j), b = point(i, j + 1), c = point(i + 1, j + 1), d = point(i + 1, j);
      const n = (i + 3) * (j + 7) + j + phase;
      mesh.triangle(a, b, c, shade(n)).triangle(a, c, d, shade(n + 2));
      if (n % 11 === 0) {
        const x = (a[0] + c[0]) / 2, z = (a[2] + c[2]) / 2;
        mesh.triangle([x - 11, 1.22, z], [x, 1.22, z + 1.4], [x + 10, 1.22, z], `${palette}.glint`);
      }
    }
  }
  // Submerged skirts keep the border closed through quantisation.
  for (const [a, b] of [[point(0, 0), point(0, rows)], [point(0, rows), point(cols, rows)],
    [point(cols, rows), point(cols, 0)], [point(cols, 0), point(0, 0)]]) {
    mesh.quad([a[0], 0, a[2]], [b[0], 0, b[2]], b, a, `${palette}.trough`);
  }
  return mesh;
}

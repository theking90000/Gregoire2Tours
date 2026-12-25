/** The exposed rock face below the wash when entering from the peaks.
 * The brow recedes towards +z. One mesh spans 480 metres across. */
import { Mesh } from "../modeling/index.mjs";

export const DEFAULTS = { width: 480 };

export function build(params) {
  const { width } = { ...DEFAULTS, ...params };
  const relief = [0, 7, 4, -11, -7, 6, 12, 3, 5, -12, -6, 8, 0];
  const rows = relief.map((r, i) => {
    const x = width * (i / (relief.length - 1) - 0.5);
    return [[x, 0, -30 + r], [x, 131 + r, -18 + r], [x, 150 + r, -7 + r],
      [x, 202 + r * 0.45, -5 + r * 0.5], [x, 219, 0], [x, 219, 30]];
  });
  const mesh = new Mesh();
  const colors = ["canyon.clay", "canyon.mauve", "canyon.rust", "canyon.red", "canyon.sienna"];
  for (let i = 1; i < rows.length; ++i) {
    const a = rows[i - 1], b = rows[i];
    for (const [j, color] of colors.entries()) mesh.quad(a[j], a[j + 1], b[j + 1], b[j], color);
  }
  return mesh;
}

export const silhouette = build;

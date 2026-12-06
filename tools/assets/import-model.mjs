/**
 * Imports a model made by hand (Blender or any tool exporting glTF: .glb or
 * .gltf) into the workshop's style, so that it goes through the same list,
 * scale and guards as the built ones (C22, decision 1).
 *
 * - Every triangle of the default scene is kept, node transforms applied
 *   (a mirrored node keeps its faces outward). Points, lines and textures
 *   are not: a texture is replaced by its material's base colour, with a
 *   warning.
 * - Each triangle takes one colour (its vertex colours averaged, times its
 *   material's base colour), snapped to the NEAREST PALETTE ROLE
 *   (modeling/palette.mjs): an imported model is painted like the others.
 *   Use the palette's hex codes in the modeling tool to get them exactly.
 * - `turn` (degrees about y, multiple of 90) brings its front to +z (Blender
 *   exports glTF with its front, -y in Blender, towards +z already).
 * - Then written by writeMesh: flat faces, vertex colours, optimised.
 *   Units do not matter when the list gives a `size`.
 */
import { Mesh } from "./modeling/index.mjs";
import { PALETTE, hexToLinear } from "./modeling/palette.mjs";
import { writeMesh } from "./modeling/glb.mjs";

const TRIANGLES = 4;

const linearToSrgb = (c) => (c <= 0.0031308 ? 12.92 * c : 1.055 * Math.pow(c, 1 / 2.4) - 0.055);
const ROLES = Object.entries(PALETTE).map(([role, { hex }]) => [role, hexToLinear(hex).map(linearToSrgb)]);

/** The palette role closest to a linear RGB colour (distance in sRGB). */
export function nearestRole(linear) {
  const srgb = linear.map((c) => linearToSrgb(Math.min(1, Math.max(0, c))));
  let best = null, distance = Infinity;
  for (const [role, rgb] of ROLES) {
    const d = Math.hypot(rgb[0] - srgb[0], rgb[1] - srgb[1], rgb[2] - srgb[2]);
    if (d < distance) [best, distance] = [role, d];
  }
  return best;
}

const apply = (m, [x, y, z]) => [
  m[0] * x + m[4] * y + m[8] * z + m[12],
  m[1] * x + m[5] * y + m[9] * z + m[13],
  m[2] * x + m[6] * y + m[10] * z + m[14],
];
const determinant3 = (m) =>
  m[0] * (m[5] * m[10] - m[6] * m[9]) - m[4] * (m[1] * m[10] - m[2] * m[9]) + m[8] * (m[1] * m[6] - m[2] * m[5]);

/** The triangles of a glTF document's default scene as a Mesh in palette roles. Returns { mesh, warnings, roles }. */
export function documentToMesh(doc, { turn = 0 } = {}) {
  const root = doc.getRoot();
  const scene = root.getDefaultScene() ?? root.listScenes()[0];
  if (!scene) throw new Error("the file has no scene");
  const mesh = new Mesh();
  const warnings = [];
  const roles = new Map(); // "#rrggbb" of the source → role, for the log
  const toHex = (rgb) => "#" + rgb.map((c) => Math.round(linearToSrgb(Math.min(1, Math.max(0, c))) * 255).toString(16).padStart(2, "0")).join("");

  scene.traverse((node) => {
    const source = node.getMesh();
    if (!source) return;
    const m = node.getWorldMatrix();
    const flip = determinant3(m) < 0;
    for (const prim of source.listPrimitives()) {
      if (prim.getMode() !== TRIANGLES) {
        warnings.push(`mesh "${source.getName()}": a primitive that is not triangles was left out`);
        continue;
      }
      const material = prim.getMaterial();
      const base = material ? material.getBaseColorFactor() : [1, 1, 1, 1];
      if (material?.getBaseColorTexture())
        warnings.push(`material "${material.getName()}": texture ignored, its base colour is used`);
      const position = prim.getAttribute("POSITION");
      const color = prim.getAttribute("COLOR_0");
      const indices = prim.getIndices();
      const count = indices ? indices.getCount() : position.getCount();
      const index = (i) => (indices ? indices.getScalar(i) : i);
      const p = [0, 0, 0], c = [0, 0, 0, 1];
      for (let t = 0; t + 2 < count; t += 3) {
        const corners = [], rgb = [0, 0, 0];
        for (let k = 0; k < 3; k++) {
          const v = index(t + k);
          corners.push(apply(m, position.getElement(v, p)));
          const vc = color ? color.getElement(v, c) : [1, 1, 1];
          for (let a = 0; a < 3; a++) rgb[a] += (vc[a] * base[a]) / 3;
        }
        const hex = toHex(rgb);
        if (!roles.has(hex)) roles.set(hex, nearestRole(rgb));
        const [a, b, d] = flip ? [corners[0], corners[2], corners[1]] : corners;
        mesh.triangle(a, b, d, roles.get(hex));
      }
    }
  });
  if (!mesh.triangleCount) throw new Error("the file has no triangles");
  if (turn % 90 !== 0) throw new Error(`turn must be a multiple of 90 degrees, got ${turn}`);
  return { mesh: turn ? mesh.rotateY((turn * Math.PI) / 180) : mesh, warnings, roles };
}

/** Reads `source`, writes it to `out` in the workshop's style. Returns { triangles, bytes, warnings, roles }. */
export async function importModel(io, source, out, { turn = 0, name }) {
  const doc = await io.read(source);
  const { mesh, warnings, roles } = documentToMesh(doc, { turn });
  const { triangles, bytes } = await writeMesh(io, mesh, out, name);
  return { triangles, bytes, warnings, roles };
}

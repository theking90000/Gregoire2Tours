/**
 * The common scale of every model (C02, « Échelle commune »): 1 unit = 1 metre,
 * origin at the centre of the model's base (x and z centred, bottom at y = 0),
 * front towards +z, y up.
 *
 * fitModel() rewrites a model file built in any units so that it follows the
 * rule, given one target dimension. It only changes the transforms of the
 * scene's root nodes, so the geometry, its quantization and its compression
 * stay as the builder made them. Every model goes through it (see
 * optimize-models.mjs), the ones of C22 too.
 *
 * Builders must already put the front towards +z: the plane's nose is at +z
 * in its source coordinates.
 */
import { getBounds } from "@gltf-transform/core";

/** Which axis each target dimension measures. */
const AXES = { width: 0, height: 1, length: 2 };

/**
 * Scales `path` uniformly so that its bounding box measures the one dimension
 * given in `size` (e.g. `{ length: 48 }`, in metres), then moves it so that
 * the box is centred in x and z and rests on y = 0. Without `size`, the file
 * is already in metres and is only moved. Same file in, same bytes out.
 */
export async function fitModel(io, path, size, frame) {
  const entries = Object.entries(size ?? {});
  if (size !== undefined && (entries.length !== 1 || !(entries[0][0] in AXES) || !(entries[0][1] > 0)))
    throw new Error(`${path}: size must be one of { width | height | length: metres }, got ${JSON.stringify(size)}`);

  const doc = await io.read(path);
  const scene = doc.getRoot().getDefaultScene() ?? doc.getRoot().listScenes()[0];
  // Scale articulated meshes as an assembly, but centre each file on
  // its own base. Return that base in the assembly for the joint rig.
  const bounds = getBounds(scene);
  const { min, max } = bounds;
  const whole = frame ?? bounds;
  const axis = size === undefined ? undefined : AXES[entries[0][0]];
  const k = axis === undefined ? 1 : entries[0][1] / (whole.max[axis] - whole.min[axis]);
  const base = (box) => box.min.map((x, i) => i === 1 ? x : (x + box.max[i]) / 2);
  const origin = base(whole);
  const at = base(bounds).map((v, i) => k * (v - origin[i]));
  // New world position: k * old + offset, with the base centre at the origin.
  const offset = [-k * (min[0] + max[0]) / 2, -k * min[1], -k * (min[2] + max[2]) / 2];

  // A root node places its subtree as t + R(s · p): scaling the result by k
  // and moving it by `offset` gives (k t + offset) + R(k s · p).
  for (const node of scene.listChildren()) {
    const t = node.getTranslation();
    node.setTranslation(t.map((v, a) => k * v + offset[a]));
    node.setScale(node.getScale().map((v) => k * v));
  }
  await io.write(path, doc);

  const fitted = getBounds(scene);
  return { scale: k, at, size: fitted.max.map((v, a) => v - fitted.min[a]) };
}

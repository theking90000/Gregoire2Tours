/**
 * Writes what the game reads before any model: the silhouettes file and the
 * catalog (format v2, see docs/chantiers/C02-assets.md, « Interfaces »).
 *
 * Every number is measured on the model files as written, read back the way
 * the game reads them (node transforms applied, quantization decoded).
 *
 * - models/silhouettes.glb: one mesh per model, normally a box in its
 *   average colour. Families with openings can supply a simplified mesh.
 *   Each mesh is a root node named after the model's
 *   `silhouette` in the catalog (id, variant, optional .open): the game
 *   finds it by that name (assets::load_glb_parts).
 * - catalog.json: ids, categories, essential and on-demand (C15) flags, biomes (C16), and per variant its
 *   file, silhouette, bounds, collision boxes (when the list sets them) and
 *   triangle count.
 *
 * Same models in, same bytes out.
 */
import { readFileSync, writeFileSync } from "node:fs";
import { Document, getBounds } from "@gltf-transform/core";
import { dedup, meshopt, prune, quantize } from "@gltf-transform/functions";
import { MeshoptEncoder } from "meshoptimizer";
import { checkMeasures, variantLabel } from "./model-list.mjs";
import { FAMILIES } from "./families/index.mjs";
import { toArrays } from "./modeling/index.mjs";

const CATALOG_VERSION = 2; // 2: collision is a list of boxes (C06)
const SILHOUETTES = "models/silhouettes.glb";

/**
 * Colour of a model without vertex colours whose material is textured: the
 * texture is not averaged (it would need an image decoder), a neutral grey
 * stands in. Linear RGB, like vertex colours.
 */
const TEXTURED_GREY = [0.5, 0.5, 0.5];

/* ------------------------------------------------------------------ measures */

function triangleCount(doc) {
  let n = 0;
  for (const mesh of doc.getRoot().listMeshes())
    for (const prim of mesh.listPrimitives())
      n += (prim.getIndices()?.getCount() ?? prim.getAttribute("POSITION").getCount()) / 3;
  return n;
}

/** Linear RGB of a primitive without vertex colours. */
function materialColor(prim) {
  const material = prim.getMaterial();
  if (!material) return [1, 1, 1];
  if (material.getBaseColorTexture()) return TEXTURED_GREY;
  return material.getBaseColorFactor().slice(0, 3);
}

/**
 * Average colour of a model, weighted by triangle area so that big faces
 * count more than small details. Positions in mesh space are enough: a
 * uniform node scale weights every triangle of a mesh alike.
 */
function averageColor(doc) {
  const sum = [0, 0, 0];
  let total = 0;
  const p = [[0, 0, 0], [0, 0, 0], [0, 0, 0]];
  const c = [0, 0, 0, 0];
  for (const mesh of doc.getRoot().listMeshes()) {
    for (const prim of mesh.listPrimitives()) {
      const position = prim.getAttribute("POSITION");
      const color = prim.getAttribute("COLOR_0");
      const fallback = materialColor(prim);
      const indices = prim.getIndices();
      const count = indices ? indices.getCount() : position.getCount();
      const index = (i) => (indices ? indices.getScalar(i) : i);
      for (let t = 0; t < count; t += 3) {
        const v = [index(t), index(t + 1), index(t + 2)];
        for (let k = 0; k < 3; k++) position.getElement(v[k], p[k]);
        const e1 = p[1].map((x, a) => x - p[0][a]);
        const e2 = p[2].map((x, a) => x - p[0][a]);
        const cross = [
          e1[1] * e2[2] - e1[2] * e2[1],
          e1[2] * e2[0] - e1[0] * e2[2],
          e1[0] * e2[1] - e1[1] * e2[0],
        ];
        const area = Math.hypot(...cross) / 2;
        for (let k = 0; k < 3; k++) {
          const rgb = color ? color.getElement(v[k], c) : fallback;
          for (let a = 0; a < 3; a++) sum[a] += (rgb[a] * area) / 3;
        }
        total += area;
      }
    }
  }
  return total > 0 ? sum.map((x) => x / total) : [1, 1, 1];
}

/** Bounds rounded outwards to 1/1000, so the box still holds the model. */
function roundedBounds({ min, max }) {
  const out = (values, round) => values.map((x) => round(x * 1000) / 1000);
  return { min: out(min, Math.floor), max: out(max, Math.ceil) };
}

/* ------------------------------------------------------------------ silhouettes */

/** A box from `min` to `max`: 6 flat faces, 24 vertices, 12 triangles. */
function boxGeometry({ min, max }) {
  const P = [], N = [], I = [];
  const corner = (x, y, z) => [x ? max[0] : min[0], y ? max[1] : min[1], z ? max[2] : min[2]];
  // Each face: outward normal and its corners, counter-clockwise from outside.
  const faces = [
    [[1, 0, 0], [[1, 0, 1], [1, 0, 0], [1, 1, 0], [1, 1, 1]]],
    [[-1, 0, 0], [[0, 0, 0], [0, 0, 1], [0, 1, 1], [0, 1, 0]]],
    [[0, 1, 0], [[0, 1, 1], [1, 1, 1], [1, 1, 0], [0, 1, 0]]],
    [[0, -1, 0], [[0, 0, 0], [1, 0, 0], [1, 0, 1], [0, 0, 1]]],
    [[0, 0, 1], [[0, 0, 1], [1, 0, 1], [1, 1, 1], [0, 1, 1]]],
    [[0, 0, -1], [[1, 0, 0], [0, 0, 0], [0, 1, 0], [1, 1, 0]]],
  ];
  for (const [normal, corners] of faces) {
    const base = P.length / 3;
    for (const c of corners) {
      P.push(...corner(...c));
      N.push(...normal);
    }
    I.push(base, base + 1, base + 2, base, base + 2, base + 3);
  }
  return { positions: new Float32Array(P), normals: new Float32Array(N), indices: new Uint16Array(I) };
}

// Keep openings, slopes and signs readable before the detailed models arrive.
// Refit to measured bounds, including the final glTF pivot and quantisation.
function silhouetteGeometry(variant, bounds, color) {
  const shape = FAMILIES[variant.family]?.silhouette;
  if (!shape) {
    const arrays = boxGeometry(bounds);
    const colors = new Float32Array(arrays.positions.length);
    for (let i = 0; i < colors.length; i += 3) colors.set(color, i);
    return { ...arrays, colors };
  }
  const mesh = shape(variant.params);
  if (!mesh.triangleCount || mesh.triangleCount > 192)
    throw new Error(`${variant.silhouette}: expected 1 to 192 triangles, got ${mesh.triangleCount}`);
  const { min, max } = mesh.bounds();
  if (min.some((x, i) => !(max[i] > x))) throw new Error(`${variant.silhouette}: flat silhouette`);
  const scale = min.map((x, i) => (bounds.max[i] - bounds.min[i]) / (max[i] - x));
  return toArrays(mesh.map((p) => p.map((x, i) => bounds.min[i] + (x - min[i]) * scale[i])));
}

async function writeSilhouettes(io, silhouettes, out) {
  const doc = new Document();
  const buffer = doc.createBuffer();
  const scene = doc.createScene("Silhouettes");
  const accessor = (type, array) => doc.createAccessor().setType(type).setArray(array).setBuffer(buffer);
  for (const { variant, bounds, color } of silhouettes) {
    const { positions, normals, colors, indices } = silhouetteGeometry(variant, bounds, color);
    const prim = doc.createPrimitive()
      .setIndices(accessor("SCALAR", indices))
      .setAttribute("POSITION", accessor("VEC3", positions))
      .setAttribute("NORMAL", accessor("VEC3", normals))
      .setAttribute("COLOR_0", accessor("VEC3", colors));
    scene.addChild(doc.createNode(variant.silhouette).setMesh(doc.createMesh(variant.silhouette).addPrimitive(prim)));
  }
  await doc.transform(
    prune(),
    dedup(),
    quantize(),
    meshopt({ encoder: MeshoptEncoder, level: "medium" }),
  );
  await io.write(out, doc);
  return doc;
}

/* ------------------------------------------------------------------ catalog */

const kb = (path) => (readFileSync(path).length / 1024).toFixed(1);

/**
 * Measures the variants of `variants` (resolveModels() of model-list.mjs, in
 * list order) under `root`, checks the guards (checkMeasures: an
 * implausible size stops everything, an exceeded triangle budget is printed
 * as a warning), then writes the silhouettes and the catalog there: one
 * entry per id, one catalog variant per variant.
 */
export async function writeCatalog(io, variants, root) {
  const assets = [];
  const silhouettes = [];
  for (const variant of variants) {
    const doc = await io.read(`${root}/${variant.file}`);
    const scene = doc.getRoot().getDefaultScene() ?? doc.getRoot().listScenes()[0];
    const bounds = roundedBounds(getBounds(scene));
    const triangles = Math.round(triangleCount(doc));
    for (const warning of checkMeasures(variant, { triangles, bounds })) console.warn(`warning: ${warning}`);
    const color = averageColor(doc);
    silhouettes.push({ variant, bounds, color });
    let entry = assets.at(-1);
    if (entry?.id !== variant.id) {
      entry = {
        id: variant.id, category: variant.category, essential: variant.essential,
        ...(variant.onDemand ? { on_demand: true } : {}), biomes: variant.biomes, variants: [],
      };
      assets.push(entry);
    }
    entry.variants.push({
      file: variant.file,
      silhouette: variant.silhouette,
      bounds,
      ...(variant.collision ? { collision: variant.collision } : {}),
      triangles,
    });
    const size = bounds.max.map((x, a) => (x - bounds.min[a]).toFixed(1));
    const rgb = color.map((x) => x.toFixed(2)).join(", ");
    console.log(`${variantLabel(variant)}: ${variant.file}, ${triangles} triangles, ${size.join(" x ")} m, ` +
      `colour (${rgb})${variant.essential ? ", essential" : ""}`);
  }

  const silhouettesPath = `${root}/${SILHOUETTES}`;
  const silhouettesDoc = await writeSilhouettes(io, silhouettes, silhouettesPath);
  console.log(`${silhouettesPath}: ${silhouettes.length} silhouettes, ` +
    `${Math.round(triangleCount(silhouettesDoc))} triangles, ${kb(silhouettesPath)} KB`);

  const catalogPath = `${root}/catalog.json`;
  const catalog = { version: CATALOG_VERSION, silhouettes: SILHOUETTES, assets };
  // Indented, but vectors and lists of names on one line:
  // `"min": [-5.146, 0.225, -2013.5]`, `"biomes": ["cimes"]`.
  const json = JSON.stringify(catalog, null, 2)
    .replace(/\[\s*(-?[\d.e+-]+(?:,\s*-?[\d.e+-]+)*)\s*\]/g, (_, list) => `[${list.split(/,\s*/).join(", ")}]`)
    .replace(/\[\s*("[^"\n]*"(?:,\s*"[^"\n]*")*)\s*\]/g, (_, list) => `[${list.split(/,\s*/).join(", ")}]`);
  writeFileSync(catalogPath, json + "\n");
  console.log(`${catalogPath}: ${assets.length} assets, ${kb(catalogPath)} KB`);
}

/**
 * Build the game's web-ready 3D models (run with: just assets).
 *
 * Which models exist is listed in models.mjs (checked and expanded into
 * variants by model-list.mjs). Each variant is made one of three ways:
 *
 * - family (tools/assets/families/): built in metres with the modeling
 *   library (tools/assets/modeling/), written by writeMesh;
 * - source: a model made by hand (assets-src/models/), imported in the
 *   workshop's style by import-model.mjs;
 * - builder: a function below that writes the file itself. The C53 characters
 *   and the Sketchfab Boeing 767 rebuilt as a clean low-poly model from
 *   measurements of its source, with an invented livery in vertex colours
 *   (tools/assets/plane-model.mjs, tools/assets/generate-plane.mjs).
 *
 * Each one is then brought to the common scale (metres, base centred at the
 * origin, see scale.mjs) and, once they are all built, catalog.mjs checks
 * the guards and writes the silhouettes file and assets/catalog.json.
 */
import { NodeIO } from "@gltf-transform/core";
import { ALL_EXTENSIONS } from "@gltf-transform/extensions";
import { MeshoptDecoder, MeshoptEncoder } from "meshoptimizer";
import draco3d from "draco3d";
import { generatePlane } from "./generate-plane.mjs";
import { LIVERIES, liveryCatalog } from "./liveries.mjs";
import { buildCharacter } from "./character.mjs";
import { craftCatalog } from "./crafts.mjs";
import { writeFileSync } from "node:fs";
import { MODELS } from "./models.mjs";
import { writeCatalog } from "./catalog.mjs";
import { fitModel } from "./scale.mjs";
import { writeMesh } from "./modeling/glb.mjs";
import { CRAFT_CREASE } from "./families/craft-paint.mjs";
import { FAMILIES } from "./families/index.mjs";
import { resolveModels, variantLabel } from "./model-list.mjs";
import { importModel } from "./import-model.mjs";

await Promise.all([MeshoptDecoder.ready, MeshoptEncoder.ready]);

// Draco: imported models may come compressed with it.
const io = new NodeIO()
  .registerExtensions(ALL_EXTENSIONS)
  .registerDependencies({
    "meshopt.decoder": MeshoptDecoder,
    "meshopt.encoder": MeshoptEncoder,
    "draco3d.decoder": await draco3d.createDecoderModule(),
  });

const OUT = "assets/models";

/* ------------------------------------------------------------------ builders */

/** The plane in a livery of liveries.mjs (Aerolis by default); other planes: `just plane --text … --color …`. */
async function plane(variant, path) {
  const id = variant.livery ?? LIVERIES[0].id;
  const entry = LIVERIES.find((l) => l.id === id);
  if (!entry) throw new Error(`unknown livery "${id}" (liveries.mjs: ${LIVERIES.map((l) => l.id).join(", ")})`);
  await generatePlane(entry.livery, path);
}

const BUILDERS = {
  plane,
  character: (variant, path) => buildCharacter(io, variant, path),
};

/* ------------------------------------------------------------------ build */

const variants = resolveModels(MODELS);
const origins = new Map();
for (const variant of variants) {
  const label = variantLabel(variant);
  const path = `assets/${variant.file}`;
  let frame;
  try {
    if (variant.builder) {
      const build = BUILDERS[variant.builder];
      if (!build) throw new Error(`unknown builder "${variant.builder}" (known: ${Object.keys(BUILDERS).join(", ")})`);
      frame = await build(variant, path);
    } else if (variant.source) {
      const { triangles, bytes, warnings, roles } = await importModel(io, variant.source, path, { turn: variant.turn, name: variant.silhouette });
      for (const warning of warnings) console.warn(`warning: ${label}: ${warning}`);
      const colours = [...roles].map(([hex, role]) => `${hex} → ${role}`).join(", ");
      console.log(`${path}: ${triangles} triangles, ${(bytes / 1024).toFixed(1)} KB (imported from ${variant.source}; colours ${colours})`);
    } else {
      const mesh = FAMILIES[variant.family].build(variant.params);
      const { triangles, bytes } = await writeMesh(io, mesh, path, variant.silhouette, variant.family.startsWith("craft-") ? CRAFT_CREASE : 0);
      console.log(`${path}: ${triangles} triangles, ${(bytes / 1024).toFixed(1)} KB (${variant.family})`);
    }
  } catch (error) {
    throw new Error(`${label}: ${error.message}`, { cause: error });
  }
  const { scale, size, at } = await fitModel(io, path, variant.size, frame);
  if (frame) origins.set(variant.id, at);
  console.log(`${path}: scaled by ${scale.toPrecision(4)} to ` +
    `${size.map((v) => v.toFixed(1)).join(" x ")} m, base centred at the origin`);
}
await writeCatalog(io, variants, "assets");

// The shop's liveries (C15): names, tiers, prices, models, card colours.
const liveries = liveryCatalog();
writeFileSync("assets/liveries.json", JSON.stringify(liveries, null, 2) + "\n");
console.log(`assets/liveries.json: ${liveries.liveries.length} liveries`);

// The hangar's crafts (C33): prices, attachment points, liveries and their models.
const crafts = craftCatalog(origins);
writeFileSync("assets/crafts.json", JSON.stringify(crafts, null, 2)
  .replace(/\[\s*(-?[\d.e+-]+(?:,\s*-?[\d.e+-]+)*)\s*\]/g, (_, list) => `[${list.split(/,\s*/).join(", ")}]`) + "\n");
console.log(`assets/crafts.json: ${crafts.crafts.length} crafts`);

/**
 * Generate a plane .glb with a given livery.
 *
 *   import { generatePlane } from "./generate-plane.mjs";
 *   await generatePlane({ text: "Aerolis", color: "#0E7C86" }, "assets/models/plane.glb");
 *
 * or from the command line:
 *
 *   just plane --text "Nordwind" --color "#7B2CBF" [--accent "#F2A900"]
 *                             [--monogram "NW"] [--body "#C8CCD2"] [--tail "#7B2CBF"]
 *                             [--out path.glb]
 *
 * Without options it writes the default livery (LIVERY in plane-model.mjs) to
 * assets/models/plane.glb, like `just assets`, at the common scale (scale.mjs).
 * Same livery in, same bytes out.
 */
import { readFileSync } from "node:fs";
import { parseArgs } from "node:util";
import { Document, NodeIO, getBounds } from "@gltf-transform/core";
import { ALL_EXTENSIONS } from "@gltf-transform/extensions";
import { dedup, meshopt, prune, quantize, reorder } from "@gltf-transform/functions";
import { MeshoptDecoder, MeshoptEncoder } from "meshoptimizer";
import { LIVERY, buildPlaneMesh, resolveLivery } from "./plane-model.mjs";
import { MODELS } from "./models.mjs";
import { fitModel } from "./scale.mjs";

export const DEFAULT_OUT = "assets/models/plane.glb";

/**
 * Bounding box of assets-src/models/boeing767 (world space). The game scales
 * and offsets the plane from its bounding box, so every livery must keep it.
 */
const SOURCE_BOX = { min: [-5.16, 0.245, -2013.54], max: [1863.52, 624.0, -81.16] };

await Promise.all([MeshoptDecoder.ready, MeshoptEncoder.ready]);
const io = new NodeIO()
  .registerExtensions(ALL_EXTENSIONS)
  .registerDependencies({ "meshopt.decoder": MeshoptDecoder, "meshopt.encoder": MeshoptEncoder });

/** Build the plane for `livery` and write it to `out`. Returns { triangles, bytes }. */
export async function generatePlane(livery = LIVERY, out = DEFAULT_OUT) {
  const mesh = buildPlaneMesh(livery);
  const doc = new Document();
  const buffer = doc.createBuffer();
  const accessor = (type, array) => doc.createAccessor().setType(type).setArray(array).setBuffer(buffer);
  const material = doc.createMaterial("plane")
    .setBaseColorFactor([1, 1, 1, 1])
    .setMetallicFactor(0)
    .setRoughnessFactor(0.6);
  const prim = doc.createPrimitive()
    .setMaterial(material)
    .setIndices(accessor("SCALAR", mesh.indices))
    .setAttribute("POSITION", accessor("VEC3", mesh.positions))
    .setAttribute("NORMAL", accessor("VEC3", mesh.normals))
    .setAttribute("COLOR_0", accessor("VEC3", mesh.colors));
  const node = doc.createNode("plane").setMesh(doc.createMesh("plane").addPrimitive(prim));
  doc.createScene("Scene").addChild(node);

  const box = getBounds(doc.getRoot().listScenes()[0]);
  for (const k of ["min", "max"])
    for (let a = 0; a < 3; a++)
      if (Math.abs(box[k][a] - SOURCE_BOX[k][a]) > 1)
        throw new Error(`plane bounding box ${k}[${a}] = ${box[k][a]}, source ${SOURCE_BOX[k][a]}`);

  await doc.transform(
    prune(),
    dedup(),
    reorder({ encoder: MeshoptEncoder }),
    quantize(),
    meshopt({ encoder: MeshoptEncoder, level: "medium" }),
  );
  await io.write(out, doc);
  const triangles = mesh.indices.length / 3, bytes = readFileSync(out).length;
  const { title, monogram, colors } = resolveLivery(livery);
  console.log(`${out}: ${triangles} triangles, ${(bytes / 1024).toFixed(1)} KB — "${title}" / ${monogram}, ${colors.stripe} + ${colors.accent}`);
  return { triangles, bytes };
}

if (import.meta.main) {
  const { values } = parseArgs({
    options: {
      text: { type: "string" },
      color: { type: "string" },
      accent: { type: "string" },
      monogram: { type: "string" },
      body: { type: "string" },
      tail: { type: "string" },
      out: { type: "string", default: DEFAULT_OUT },
    },
  });
  const { out, ...given } = values;
  const livery = Object.keys(given).length ? { ...LIVERY, ...given } : LIVERY;
  await generatePlane(livery, out);
  // Same common scale as `just assets` (metres, base centred at the origin).
  const { size } = MODELS.find((model) => model.builder === "plane");
  await fitModel(io, out, size);
}

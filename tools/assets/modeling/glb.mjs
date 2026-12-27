/**
 * Writes a Mesh (mesh.mjs) to a web-ready .glb: flat normals, linear vertex
 * colours, one white material, then the pipeline's usual optimisation
 * (reorder, quantization, meshopt compression), which the game decodes
 * (assets::load_glb). Same mesh in, same bytes out.
 */
import { readFileSync } from "node:fs";
import { Document, NodeIO } from "@gltf-transform/core";
import { ALL_EXTENSIONS } from "@gltf-transform/extensions";
import { dedup, meshopt, prune, quantize, reorder } from "@gltf-transform/functions";
import { MeshoptDecoder, MeshoptEncoder } from "meshoptimizer";
import { toArrays } from "./mesh.mjs";

await Promise.all([MeshoptDecoder.ready, MeshoptEncoder.ready]);

/** A NodeIO that reads and writes meshopt-compressed files. */
export function createIO() {
  return new NodeIO()
    .registerExtensions(ALL_EXTENSIONS)
    .registerDependencies({ "meshopt.decoder": MeshoptDecoder, "meshopt.encoder": MeshoptEncoder });
}

/** A glTF document holding `mesh` as one node named `name`. */
export function meshDocument(mesh, name, crease) {
  if (!mesh.triangleCount) throw new Error(`${name}: the model has no triangles`);
  return arraysDocument(toArrays(mesh, crease), name);
}

/** One draw with the supplied normals and linear colours. */
export function arraysDocument({ positions, normals, colors, indices }, name) {
  const doc = new Document();
  const buffer = doc.createBuffer();
  const accessor = (type, array) => doc.createAccessor().setType(type).setArray(array).setBuffer(buffer);
  const material = doc.createMaterial(name)
    .setBaseColorFactor([1, 1, 1, 1])
    .setMetallicFactor(0)
    .setRoughnessFactor(0.8);
  const prim = doc.createPrimitive()
    .setMaterial(material)
    .setIndices(accessor("SCALAR", indices))
    .setAttribute("POSITION", accessor("VEC3", positions))
    .setAttribute("NORMAL", accessor("VEC3", normals))
    .setAttribute("COLOR_0", accessor("VEC3", colors));
  doc.createScene("Scene").addChild(doc.createNode(name).setMesh(doc.createMesh(name).addPrimitive(prim)));
  return doc;
}

/** Triangles of every primitive of a document. */
export function triangleCount(doc) {
  let n = 0;
  for (const mesh of doc.getRoot().listMeshes())
    for (const prim of mesh.listPrimitives())
      n += (prim.getIndices()?.getCount() ?? prim.getAttribute("POSITION").getCount()) / 3;
  return Math.round(n);
}

/** Optimises `doc` like every model of the game and writes it to `path`. Returns its size in bytes. */
export async function writeGlb(io, doc, path) {
  await doc.transform(
    prune(),
    dedup(),
    reorder({ encoder: MeshoptEncoder }),
    quantize(),
    meshopt({ encoder: MeshoptEncoder, level: "medium" }),
  );
  await io.write(path, doc);
  return readFileSync(path).length;
}

/** Writes `mesh` to `path` as a .glb whose node is `name`. Returns { triangles, bytes }. */
export async function writeMesh(io, mesh, path, name, crease) {
  const doc = meshDocument(mesh, name, crease);
  const bytes = await writeGlb(io, doc, path);
  return { triangles: triangleCount(doc), bytes };
}

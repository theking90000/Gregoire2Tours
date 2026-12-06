/**
 * Build the game's web-ready 3D models.
 *
 * Sources live in assets-src/models/, outputs go to public/assets/models/.
 * Run with: bun run optimize:models   (needs ImageMagick `magick` on PATH)
 *
 * - plane.glb: the Sketchfab Boeing 767 (~198k triangles, 395 loose pieces
 *   with an inverted-hull outline) is rebuilt as a clean low-poly model from
 *   measurements of the source, coloured with its palette through vertex
 *   colours. See scripts/plane-model.mjs.
 * - tower.glb: the source tower is ~25k triangles of loose quads (plus a
 *   plaza and rooftop clutter), which no simplifier can reduce cleanly. It is
 *   rebuilt as a textured box (~60 triangles) using the measured dimensions
 *   and the original facade texture strip cut out of the source atlas.
 *
 * Both outputs keep the source coordinates and bounding box, so the game
 * places them exactly like the original models.
 */
import { execFileSync } from "node:child_process";
import { mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { Document, NodeIO, getBounds } from "@gltf-transform/core";
import { ALL_EXTENSIONS, EXTTextureWebP } from "@gltf-transform/extensions";
import {
  dedup,
  dequantize,
  meshopt,
  prune,
  quantize,
  reorder,
  weldPrimitive,
} from "@gltf-transform/functions";
import { MeshoptDecoder, MeshoptEncoder } from "meshoptimizer";
import draco3d from "draco3d";
import { buildPlaneMesh } from "./plane-model.mjs";

await Promise.all([MeshoptDecoder.ready, MeshoptEncoder.ready]);

const io = new NodeIO()
  .registerExtensions(ALL_EXTENSIONS)
  .registerDependencies({
    "meshopt.decoder": MeshoptDecoder,
    "meshopt.encoder": MeshoptEncoder,
    "draco3d.decoder": await draco3d.createDecoderModule(),
  });

const SRC = "assets-src/models";
const OUT = "public/assets/models";

/* ------------------------------------------------------------------ utils */

function triangleCount(doc) {
  let n = 0;
  for (const mesh of doc.getRoot().listMeshes())
    for (const prim of mesh.listPrimitives())
      n += (prim.getIndices()?.getCount() ?? prim.getAttribute("POSITION").getCount()) / 3;
  return n;
}

async function finish(doc, out) {
  await doc.transform(
    prune(),
    dedup(),
    reorder({ encoder: MeshoptEncoder }),
    quantize(),
    meshopt({ encoder: MeshoptEncoder, level: "medium" }),
  );
  await io.write(out, doc);
  const kb = (readFileSync(out).length / 1024).toFixed(1);
  console.log(`${out}: ${Math.round(triangleCount(doc))} triangles, ${kb} KB`);
}

/* ------------------------------------------------------------------ plane */

async function plane() {
  const src = await io.read(`${SRC}/boeing767/scene.gltf`);
  await src.transform(dequantize());
  const srcBox = getBounds(src.getRoot().listScenes()[0]);
  console.log(`plane source: ${Math.round(triangleCount(src))} triangles`);

  const mesh = buildPlaneMesh();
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

  // The game scales and offsets the model from its bounding box: keep the source's.
  const box = getBounds(doc.getRoot().listScenes()[0]);
  for (const k of ["min", "max"])
    for (let a = 0; a < 3; a++)
      if (Math.abs(box[k][a] - srcBox[k][a]) > 1)
        throw new Error(`plane bounding box ${k}[${a}] = ${box[k][a]}, source ${srcBox[k][a]}`);
  console.log(`  parts: ${mesh.parts.map(([n, t]) => `${n} ${t}`).join(", ")}`);

  await finish(doc, `${OUT}/plane.glb`);
}

/* ------------------------------------------------------------------ tower */

/**
 * Measurements taken from the source model, in its local units: square footprint, three facade segments
 * separated by darker mechanical floors, wall top at ~15493.
 */
const TOWER = {
  x: [12, 2382],
  z: [2047, 4417],
  bands: [
    // [yMin, yMax, kind]; facade bands map the texture strip once vertically,
    // mechanical floors repeat it to read as denser louvres.
    [0, 1199, "facade"],
    [1199, 5612, "facade"],
    [5612, 5978, "louvre"],
    [5978, 10392, "facade"],
    [10392, 10756, "louvre"],
    [10756, 14890, "facade"],
    [14890, 15493, "louvre"],
  ],
  columnsPerFace: 59, // the real towers had 59 perimeter columns per face
  facadeSegment: 4414, // height covered by one vertical repetition of the strip
};

/** Cut the facade column out of the source atlas: 47 px wide strip, shifted so
 * v=0 matches the bottom of a segment, resized to 64x512 WebP. */
function buildFacadeTexture(atlas) {
  const dir = mkdtempSync(join(tmpdir(), "greg-tower-"));
  try {
    writeFileSync(join(dir, "atlas.webp"), atlas);
    execFileSync("magick", [
      join(dir, "atlas.webp"),
      "-crop", "47x1024+31+0", "+repage",
      "-roll", "+0-27",
      "-resize", "64x512!",
      "-quality", "85",
      join(dir, "facade.webp"),
    ]);
    return readFileSync(join(dir, "facade.webp"));
  } finally {
    rmSync(dir, { recursive: true, force: true });
  }
}

async function tower() {
  const src = await io.read(`${SRC}/worldtradecenter/worldtradecenter.glb`);
  const srcNode = src.getRoot().listNodes()[0];
  const atlas = src.getRoot().listMaterials()[0].getBaseColorTexture().getImage();
  const facade = buildFacadeTexture(atlas);

  const P = [], N = [], UV = [];
  const quad = (a, b, c, d, n, uvs) => {
    // a b c d counter-clockwise seen from outside
    for (const [i, p] of [[0, a], [1, b], [2, c], [0, a], [2, c], [3, d]]) {
      P.push(...p);
      N.push(...n);
      UV.push(...uvs[i]);
    }
  };

  const [x0, x1] = TOWER.x, [z0, z1] = TOWER.z;
  const U = TOWER.columnsPerFace;
  const sides = [
    // [start corner, end corner, outward normal]
    [[x0, z1], [x1, z1], [0, 0, 1]],
    [[x1, z1], [x1, z0], [1, 0, 0]],
    [[x1, z0], [x0, z0], [0, 0, -1]],
    [[x0, z0], [x0, z1], [-1, 0, 0]],
  ];
  for (const [y0, y1, kind] of TOWER.bands) {
    const v0 = y0 / TOWER.facadeSegment;
    const v1 = kind === "facade"
      ? v0 + (y1 - y0) / TOWER.facadeSegment
      : v0 + (4 * (y1 - y0)) / TOWER.facadeSegment;
    for (const [[ax, az], [bx, bz], n] of sides)
      quad([ax, y0, az], [bx, y0, bz], [bx, y1, bz], [ax, y1, az], n,
        [[0, v0], [U, v0], [U, v1], [0, v1]]);
  }
  // Roof: one flat quad sampling the light part of the strip.
  const top = TOWER.bands.at(-1)[1];
  const roofUV = [0.6, 0.5];
  quad([x0, top, z1], [x1, top, z1], [x1, top, z0], [x0, top, z0], [0, 1, 0],
    [roofUV, roofUV, roofUV, roofUV]);

  const doc = new Document();
  doc.createExtension(EXTTextureWebP).setRequired(true);
  const buffer = doc.createBuffer();
  const texture = doc.createTexture("facade").setImage(facade).setMimeType("image/webp");
  const material = doc.createMaterial("tower")
    .setBaseColorTexture(texture)
    .setMetallicFactor(0)
    .setRoughnessFactor(0.8);
  // REPEAT wrapping (glTF default) tiles the column across each face.
  const prim = doc.createPrimitive()
    .setMaterial(material)
    .setAttribute("POSITION", doc.createAccessor().setType("VEC3").setArray(new Float32Array(P)).setBuffer(buffer))
    .setAttribute("NORMAL", doc.createAccessor().setType("VEC3").setArray(new Float32Array(N)).setBuffer(buffer))
    .setAttribute("TEXCOORD_0", doc.createAccessor().setType("VEC2").setArray(new Float32Array(UV)).setBuffer(buffer));
  weldPrimitive(prim);
  const node = doc.createNode("tower")
    .setMesh(doc.createMesh("tower").addPrimitive(prim))
    .setTranslation(srcNode.getTranslation())
    .setRotation(srcNode.getRotation())
    .setScale(srcNode.getScale());
  doc.createScene("Scene").addChild(node);

  console.log(`tower source: ${Math.round(triangleCount(src))} triangles, facade texture ${(facade.length / 1024).toFixed(1)} KB`);
  await finish(doc, `${OUT}/tower.glb`);
}

await plane();
await tower();

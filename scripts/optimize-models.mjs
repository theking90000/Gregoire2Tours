/**
 * Build the game's web-ready 3D models.
 *
 * Sources live in assets-src/models/, outputs go to public/assets/models/.
 * Run with: bun run optimize:models   (needs ImageMagick `magick` on PATH)
 *
 * - plane.glb: the Sketchfab Boeing 767 simplified from ~198k to ~10k
 *   triangles. Colours come from a palette texture; they are transferred
 *   from the source faces after simplification so colour borders do not
 *   block the simplifier.
 * - tower.glb: the source tower is ~25k triangles of loose quads (plus a
 *   plaza and rooftop clutter), which no simplifier can reduce cleanly. It is
 *   rebuilt as a textured box (~60 triangles) using the measured dimensions
 *   and the original facade texture strip cut out of the source atlas.
 *
 * Both outputs keep the source node transform and local coordinates, so the
 * game places them exactly like the original models.
 */
import { execFileSync } from "node:child_process";
import { mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { Document, NodeIO } from "@gltf-transform/core";
import { ALL_EXTENSIONS, EXTTextureWebP } from "@gltf-transform/extensions";
import {
  dedup,
  dequantize,
  meshopt,
  prune,
  quantize,
  reorder,
  simplifyPrimitive,
  weldPrimitive,
} from "@gltf-transform/functions";
import { MeshoptDecoder, MeshoptEncoder, MeshoptSimplifier } from "meshoptimizer";
import draco3d from "draco3d";

await Promise.all([MeshoptDecoder.ready, MeshoptEncoder.ready, MeshoptSimplifier.ready]);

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

const srgbToLinear = (c) =>
  c <= 0.04045 ? c / 12.92 : Math.pow((c + 0.055) / 1.055, 2.4);

function triangleCount(doc) {
  let n = 0;
  for (const mesh of doc.getRoot().listMeshes())
    for (const prim of mesh.listPrimitives())
      n += (prim.getIndices()?.getCount() ?? prim.getAttribute("POSITION").getCount()) / 3;
  return n;
}

function faceCentroids(P, I) {
  const C = new Float32Array(I.length);
  for (let f = 0; f < I.length / 3; f++)
    for (let a = 0; a < 3; a++)
      C[3 * f + a] = (P[3 * I[3 * f] + a] + P[3 * I[3 * f + 1] + a] + P[3 * I[3 * f + 2] + a]) / 3;
  return C;
}

/** Nearest-point lookup on a uniform grid. */
function nearestIndex(points) {
  const n = points.length / 3;
  const min = [Infinity, Infinity, Infinity], max = [-Infinity, -Infinity, -Infinity];
  for (let i = 0; i < n; i++)
    for (let a = 0; a < 3; a++) {
      min[a] = Math.min(min[a], points[3 * i + a]);
      max[a] = Math.max(max[a], points[3 * i + a]);
    }
  const size = Math.max(max[0] - min[0], max[1] - min[1], max[2] - min[2]) / 64 || 1;
  const cell = (p, a) => Math.floor((p - min[a]) / size);
  const grid = new Map();
  for (let i = 0; i < n; i++) {
    const k = `${cell(points[3 * i], 0)},${cell(points[3 * i + 1], 1)},${cell(points[3 * i + 2], 2)}`;
    if (!grid.has(k)) grid.set(k, []);
    grid.get(k).push(i);
  }
  return (x, y, z) => {
    const c = [cell(x, 0), cell(y, 1), cell(z, 2)];
    let best = -1, bestD = Infinity;
    for (let r = 0; r < 64 && (best < 0 || (r - 1) * size < Math.sqrt(bestD)); r++) {
      for (let i = -r; i <= r; i++)
        for (let j = -r; j <= r; j++)
          for (let k = -r; k <= r; k++) {
            if (Math.max(Math.abs(i), Math.abs(j), Math.abs(k)) !== r) continue;
            for (const p of grid.get(`${c[0] + i},${c[1] + j},${c[2] + k}`) ?? []) {
              const d = (points[3 * p] - x) ** 2 + (points[3 * p + 1] - y) ** 2 + (points[3 * p + 2] - z) ** 2;
              if (d < bestD) { bestD = d; best = p; }
            }
          }
    }
    return best;
  };
}

/**
 * Rebuild a primitive with crease-angle normals: faces meeting at an angle
 * sharper than `creaseDeg` keep a hard edge, others are smoothed. Adjacency
 * is computed on positions, so UV seams do not create lighting seams.
 * `faceUV` (optional, 2 floats per face) gives each face a flat UV.
 */
function creaseNormals(doc, prim, { creaseDeg = 40, faceUV = null } = {}) {
  const pos = prim.getAttribute("POSITION");
  const uv = prim.getAttribute("TEXCOORD_0");
  const P = pos.getArray();
  const I = prim.getIndices().getArray();
  const UV = uv?.getArray();
  const faces = I.length / 3;
  const cos = Math.cos((creaseDeg * Math.PI) / 180);

  const keyOf = new Map();
  const group = new Uint32Array(pos.getCount());
  for (let v = 0; v < pos.getCount(); v++) {
    const k = `${P[3 * v].toFixed(5)},${P[3 * v + 1].toFixed(5)},${P[3 * v + 2].toFixed(5)}`;
    if (!keyOf.has(k)) keyOf.set(k, keyOf.size);
    group[v] = keyOf.get(k);
  }

  const fn = new Float32Array(faces * 3);
  const fu = new Float32Array(faces * 3);
  for (let f = 0; f < faces; f++) {
    const [a, b, c] = [I[3 * f], I[3 * f + 1], I[3 * f + 2]];
    const e1 = [P[3 * b] - P[3 * a], P[3 * b + 1] - P[3 * a + 1], P[3 * b + 2] - P[3 * a + 2]];
    const e2 = [P[3 * c] - P[3 * a], P[3 * c + 1] - P[3 * a + 1], P[3 * c + 2] - P[3 * a + 2]];
    const n = [e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0]];
    const l = Math.hypot(...n) || 1;
    fn.set(n, 3 * f);
    fu.set([n[0] / l, n[1] / l, n[2] / l], 3 * f);
  }

  const adj = Array.from({ length: keyOf.size }, () => []);
  for (let f = 0; f < faces; f++)
    for (let k = 0; k < 3; k++) adj[group[I[3 * f + k]]].push(f);

  const hasUV = !!(faceUV || UV);
  const outP = new Float32Array(faces * 9);
  const outN = new Float32Array(faces * 9);
  const outUV = hasUV ? new Float32Array(faces * 6) : null;
  for (let f = 0; f < faces; f++) {
    for (let k = 0; k < 3; k++) {
      const v = I[3 * f + k];
      let nx = 0, ny = 0, nz = 0;
      for (const g of adj[group[v]]) {
        const d = fu[3 * f] * fu[3 * g] + fu[3 * f + 1] * fu[3 * g + 1] + fu[3 * f + 2] * fu[3 * g + 2];
        if (d >= cos) { nx += fn[3 * g]; ny += fn[3 * g + 1]; nz += fn[3 * g + 2]; }
      }
      const l = Math.hypot(nx, ny, nz) || 1;
      const o = 3 * (3 * f + k);
      outP.set([P[3 * v], P[3 * v + 1], P[3 * v + 2]], o);
      outN.set([nx / l, ny / l, nz / l], o);
      if (faceUV) outUV.set([faceUV[2 * f], faceUV[2 * f + 1]], 2 * (3 * f + k));
      else if (UV) outUV.set([UV[2 * v], UV[2 * v + 1]], 2 * (3 * f + k));
    }
  }

  const buffer = doc.getRoot().listBuffers()[0];
  prim.setIndices(null);
  prim.setAttribute("POSITION", doc.createAccessor().setType("VEC3").setArray(outP).setBuffer(buffer));
  prim.setAttribute("NORMAL", doc.createAccessor().setType("VEC3").setArray(outN).setBuffer(buffer));
  prim.setAttribute("TEXCOORD_0", hasUV ? doc.createAccessor().setType("VEC2").setArray(outUV).setBuffer(buffer) : null);
  weldPrimitive(prim);
}

/** Simplify a primitive on positions only, towards `targetTris` triangles. */
function simplifyGeometry(prim, targetTris, error) {
  prim.setAttribute("NORMAL", null);
  prim.setAttribute("TEXCOORD_0", null);
  weldPrimitive(prim);
  const before = prim.getIndices().getCount() / 3;
  if (before > targetTris)
    simplifyPrimitive(prim, {
      simplifier: MeshoptSimplifier,
      ratio: targetTris / before,
      error,
      lockBorder: false,
    });
  const after = prim.getIndices().getCount() / 3;
  console.log(`  ${prim.getMaterial()?.getName()}: ${before} -> ${after} triangles`);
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
  const doc = await io.read(`${SRC}/boeing767/scene.gltf`);
  await doc.transform(dequantize());
  console.log(`plane source: ${Math.round(triangleCount(doc))} triangles`);

  // Two small textures are near-uniform greys: replace by their mean colour
  // (measured with ImageMagick: Color_009 ≈ 21.8/255, Charcoal ≈ 51.7/255).
  const flatGrey = { Color_009: 21.8 / 255, "0136_Charcoal_1": 51.7 / 255 };
  for (const mat of doc.getRoot().listMaterials()) {
    const g = flatGrey[mat.getName()];
    if (g === undefined) continue;
    const l = srgbToLinear(g);
    mat.setBaseColorTexture(null).setBaseColorFactor([l, l, l, 1]);
  }

  // Palette texture: 128x4 px, 32 cells of 4 px, one flat colour per cell.
  const PALETTE_CELLS = 32;
  const targets = { Object_0: 6000, Object_14: 700, Object_21: 900, Object_31: 400 };

  for (const mesh of doc.getRoot().listMeshes()) {
    for (const prim of mesh.listPrimitives()) {
      const textured = !!prim.getMaterial()?.getBaseColorTexture();

      // Remember each source face's palette cell, located by its centroid.
      let lookup = null, srcCell = null;
      if (textured) {
        const P = prim.getAttribute("POSITION").getArray();
        const I = prim.getIndices().getArray();
        const UV = prim.getAttribute("TEXCOORD_0").getArray();
        srcCell = new Uint8Array(I.length / 3);
        for (let f = 0; f < I.length / 3; f++) {
          const u = (UV[2 * I[3 * f]] + UV[2 * I[3 * f + 1]] + UV[2 * I[3 * f + 2]]) / 3;
          srcCell[f] = Math.min(PALETTE_CELLS - 1, Math.floor(u * PALETTE_CELLS));
        }
        lookup = nearestIndex(faceCentroids(P, I));
      }

      simplifyGeometry(prim, targets[mesh.getName()] ?? 1000, 0.05);

      // Give each simplified face the colour of the nearest source face.
      let faceUV = null;
      if (textured) {
        const P = prim.getAttribute("POSITION").getArray();
        const I = prim.getIndices().getArray();
        const C = faceCentroids(P, I);
        faceUV = new Float32Array((I.length / 3) * 2);
        for (let f = 0; f < I.length / 3; f++) {
          const src = lookup(C[3 * f], C[3 * f + 1], C[3 * f + 2]);
          faceUV[2 * f] = (srcCell[src] + 0.5) / PALETTE_CELLS;
          faceUV[2 * f + 1] = 0.5;
        }
      }
      creaseNormals(doc, prim, { faceUV });
    }
  }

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

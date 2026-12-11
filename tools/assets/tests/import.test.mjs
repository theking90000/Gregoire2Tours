// Importing a model made by hand (import-model.mjs) and its entries in the list.
import { describe, expect, test } from "bun:test";
import { Document } from "@gltf-transform/core";
import { createIO } from "../modeling/glb.mjs";
import { documentToMesh, nearestRole } from "../import-model.mjs";
import { hexToLinear } from "../modeling/palette.mjs";
import { resolveModels } from "../model-list.mjs";

const SIGN = "assets-src/models/street-sign/street-sign.gltf";
const root = new URL("../../../", import.meta.url).pathname;

/** A document with one triangle, in a node with the given scale, in a material of `color`. */
function triangleDoc(scale, color = [1, 1, 1, 1]) {
  const doc = new Document();
  const buffer = doc.createBuffer();
  const prim = doc.createPrimitive()
    .setAttribute("POSITION", doc.createAccessor().setType("VEC3").setBuffer(buffer)
      .setArray(new Float32Array([0, 0, 0, 1, 0, 0, 0, 1, 0])))
    .setMaterial(doc.createMaterial("m").setBaseColorFactor(color));
  doc.createScene().addChild(doc.createNode().setScale(scale).setMesh(doc.createMesh().addPrimitive(prim)));
  return doc;
}

const normalZ = ({ p }) => (p[1][0] - p[0][0]) * (p[2][1] - p[0][1]) - (p[1][1] - p[0][1]) * (p[2][0] - p[0][0]);

describe("import", () => {
  test("colours snap to the nearest palette role", () => {
    expect(nearestRole(hexToLinear("#F2C24A"))).toBe("obstacle.yellow");
    expect(nearestRole(hexToLinear("#8A9099"))).toBe("metal");
    expect(nearestRole([1, 1, 1])).toBe("obstacle.white");
  });

  test("node transforms apply and a mirroring node keeps faces outward", () => {
    const plain = documentToMesh(triangleDoc([2, 2, 2])).mesh;
    expect(plain.bounds().max).toEqual([2, 2, 0]);
    expect(normalZ(plain.triangles[0])).toBeGreaterThan(0);
    const mirrored = documentToMesh(triangleDoc([-1, 1, 1])).mesh;
    expect(mirrored.bounds().min[0]).toBe(-1);
    expect(normalZ(mirrored.triangles[0])).toBeGreaterThan(0); // still facing +z, as the mirrored source does
  });

  test("turn brings the front round about y, by quarter turns only", () => {
    const turned = documentToMesh(triangleDoc([1, 1, 1]), { turn: 180 }).mesh;
    const { min, max } = turned.bounds();
    expect(min[0]).toBeCloseTo(-1, 9);
    expect(max[0]).toBeCloseTo(0, 9);
    expect(() => documentToMesh(triangleDoc([1, 1, 1]), { turn: 45 })).toThrow(/multiple of 90/);
  });

  test("the hand-made street sign: 36 triangles in palette colours, in metres", async () => {
    const doc = await createIO().read(root + SIGN);
    const { mesh, warnings, roles } = documentToMesh(doc, { turn: 180 });
    expect(mesh.triangleCount).toBe(36);
    expect(warnings).toEqual([]);
    expect(new Set(roles.values())).toEqual(new Set(["rooftop", "metal", "obstacle.yellow"]));
    const { min, max } = mesh.bounds();
    expect(max[1] - min[1]).toBeGreaterThan(2.9); // centimetres scaled by its root node
    expect(max[1] - min[1]).toBeLessThan(3.2);
    // After the turn the yellow face is in front (+z) of the post.
    const yellow = mesh.triangles.filter((t) => t.color === "obstacle.yellow");
    expect(yellow.length).toBe(2);
    const z = yellow.flatMap((t) => t.p.map((v) => v[2]));
    const otherZ = mesh.triangles.filter((t) => t.color === "metal").flatMap((t) => t.p.map((v) => v[2]));
    expect(Math.min(...z)).toBeGreaterThanOrEqual(Math.max(...otherZ) - 1e-6);
  });

  test("the list checks imported entries", () => {
    const entry = { id: "scenery.sign", category: "scenery", biomes: ["*"], source: SIGN };
    expect(resolveModels([entry])[0]).toMatchObject({ file: "models/scenery-sign.glb", source: SIGN, turn: 0 });
    expect(() => resolveModels([{ ...entry, source: "sign.obj" }])).toThrow(/source must be a .glb or .gltf under assets-src\/models\//);
    expect(() => resolveModels([{ ...entry, turn: 45 }])).toThrow(/turn is for imported models/);
    expect(() => resolveModels([{ ...entry, variants: [{ name: "a" }] }])).toThrow(/no file, variants or params/);
  });
});

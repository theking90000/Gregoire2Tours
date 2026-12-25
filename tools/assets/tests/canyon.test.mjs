import { describe, expect, test } from "bun:test";
import { readFileSync } from "node:fs";
import { FAMILIES } from "../families/index.mjs";
import { MODELS } from "../models.mjs";
import { checkMeasures, resolveModels } from "../model-list.mjs";
import { LANES } from "../lanes.mjs";
import { CIMES } from "../cimes.mjs";
import { recentredBoxes } from "../modeling/index.mjs";

const scene = JSON.parse(readFileSync(new URL("../../../assets/world/biomes/canyon.json", import.meta.url), "utf8"));
const variants = resolveModels(MODELS);
const named = (id) => variants.filter((v) => v.id === id);
const build = (v) => FAMILIES[v.family].build(v.params);
const points = (mesh) => mesh.triangles.flatMap((t) => t.p);

function shapes(v) {
  const mesh = build(v);
  const coarse = FAMILIES[v.family].silhouette(v.params);
  expect(coarse.triangleCount).toBeLessThanOrEqual(192);
  expect(coarse.bounds()).toEqual(mesh.bounds());
  const [bounds] = recentredBoxes(mesh, [mesh.bounds()]);
  expect(checkMeasures(v, { bounds, triangles: mesh.triangleCount })).toEqual([]);
  return [mesh, coarse];
}

describe("the canyon", () => {
  test("the wash stays flat and clear across all three lanes, including while streaming", () => {
    const [ground] = scene.layers;
    expect(ground.model).toBe("canyon.wash");
    expect(ground.x).toBe(0);
    for (const v of named(ground.model)) {
      for (const mesh of shapes(v)) {
        const surface = points(mesh).filter(([, y]) => y + ground.y >= 0);
        const inside = surface.filter(([x]) => Math.abs(x) <= 1.5 * LANES.laneSpacing);
        expect(inside.length).toBeGreaterThan(0);
        expect(inside.every(([, y]) => y + ground.y === 0)).toBe(true);
        // No loose stone can project into the wing tips at the outer edges.
        expect(surface.filter(([, y]) => y + ground.y > 0)
          .every(([x]) => Math.abs(x) > 1.5 * LANES.laneSpacing + 4)).toBe(true);
      }
    }
  });

  test("every tile and silhouette has the same end profile as its neighbours", () => {
    for (const layer of [...scene.layers, ...scene.departure]) {
      const tiles = named(layer.model);
      expect(tiles.length).toBeGreaterThan(0);
      expect(layer.spacing).toBe(240);
      expect(layer.phase).toBe(layer.spacing / 2);
      const seam = (mesh, z) => [...new Set(points(mesh)
        .filter((p) => p[2] === z).map(([x, y]) => [x, y].join(",")))].sort();
      const reference = seam(build(tiles[0]), layer.phase);
      expect(reference.length).toBeGreaterThan(0);
      for (const v of tiles) {
        expect(v.biomes).toContain(scene.models);
        for (const mesh of shapes(v)) {
          const { min, max } = mesh.bounds();
          expect([min[2], max[2]]).toEqual([-layer.phase, layer.phase]);
          for (const z of [min[2], max[2]]) expect(seam(mesh, z)).toEqual(reference);
        }
      }
    }
  });

  test("the two banks meet the floor and rim with no horizontal or vertical gap", () => {
    for (const layers of [scene.layers, scene.departure]) {
      const strips = layers.map(({ model, x, y, turn }) => {
        const [v] = named(model);
        const mesh = build(v).scale([turn === 2 ? -1 : 1, 1, 1]).translate([x, y, 0]);
        const { min, max } = mesh.bounds();
        const edge = (u) => [u, Math.max(...points(mesh).filter((p) => p[0] === u).map((p) => p[1]))];
        return { left: edge(min[0]), right: edge(max[0]) };
      }).sort((a, b) => a.left[0] - b.left[0]);
      for (let i = 1; i < strips.length; ++i) {
        const a = strips[i - 1].right, b = strips[i].left;
        if (layers === scene.layers && (i === 2 || i === 3)) {
          // The gravel berm straddles the floor joint and finishes below it.
          expect(a[0] - b[0]).toBe(1);
          expect(Math.max(a[1], b[1])).toBe(0);
          expect(Math.min(a[1], b[1])).toBeLessThan(-0.2);
        } else {
          expect(a).toEqual(b);
        }
      }
    }
  });

  test("the dirt strip shares the takeoff deck and the apron clears the hangar", () => {
    expect(named(scene.runway)[0].collision).toEqual(named("runway.cimes")[0].collision);
    expect(scene.runwayLift).toBe(100);
    // HangarSettings: the roof and the orbit need clear space to either side.
    const left = 220 - 65.1 - 60, right = 220 + 65.1 + 60;
    for (const { model, x, y } of scene.departure) {
      for (const v of named(model)) {
        const { min, max } = build(v).bounds();
        if (x + min[0] <= right && x + max[0] >= left) expect(y + max[1]).toBeLessThan(0);
      }
    }
  });

  test("the sandstone edge screens the entire exposed section beneath the wash", () => {
    const { edge } = scene;
    const [v] = named(edge.model);
    const { min, max } = build(v).bounds();
    expect(max[0] - min[0]).toBe(edge.spacing);
    expect(edge.y + max[1]).toBeLessThan(0);
    expect(edge.y + max[1]).toBeGreaterThanOrEqual(scene.layers[0].y);
    for (const { x, model } of scene.layers) {
      const tile = build(named(model)[0]).bounds();
      expect(x + tile.min[0]).toBeGreaterThanOrEqual(edge.x + min[0]);
      expect(x + tile.max[0]).toBeLessThanOrEqual(edge.x + (edge.count - 1) * edge.spacing + max[0]);
    }
  });
});

// Check the size and direction of the arrow that is actually exposed
// to the camera. Some obstacles are approached from either end.
function checkDodge(mesh, x, depth, up) {
  const signs = points({ triangles: mesh.triangles.filter((t) => t.color === "dodge") });
  for (const side of [-1, 1]) {
    const face = signs.filter(([u, , w]) => Math.abs(u - x) < 9 && w * side > depth / 2);
    const ys = face.map((p) => p[1]);
    expect(Math.max(...ys) - Math.min(...ys)).toBeGreaterThan(8);
    const tip = face.find(([u]) => Math.abs(u - x) < 0.001);
    expect(tip[1]).toBe(up ? Math.max(...ys) : Math.min(...ys));
  }
}

describe("the canyon grid", () => {
  test("the grid uses only canyon models and the shared balloons", () => {
    const port = JSON.parse(readFileSync(new URL("../../../assets/world/biomes/port.json", import.meta.url), "utf8"));
    for (const [role, id] of Object.entries(scene.pieces)) {
      const models = named(id);
      const reference = named(port.pieces[role]);
      expect(models.length).toBe(reference.length);
      expect(models[0].category).toBe(reference[0].category);
      expect(models[0].biomes).toContain("canyon");
      if (role === "helicopter" || role === "loaded-helicopter") {
        expect(models[0].biomes).toContain("campagne");
        expect(models[0].family).toBe("farm-aerostat");
      } else {
        expect(id.startsWith("canyon.")).toBe(true);
      }
    }
  });

  test("arches and rope bridges leave room for the wings and the next lane", () => {
    for (const id of ["canyon.arch", "canyon.shelf", "canyon.bridge", "canyon.scree"]) {
      const low = id === "canyon.scree";
      for (const [index, v] of named(id).entries()) {
        const [box] = v.collision;
        const span = (index + 1) * LANES.laneSpacing - (index === 2 ? 0 : 1);
        expect(box.max[0] - box.min[0]).toBeCloseTo(span, 4);
        expect([box.min[1], box.max[1]]).toEqual(low ? [262, 274.5] : [274.5, 304]);
        for (const mesh of shapes(v)) {
          const { min, max } = mesh.bounds();
          // The generator aligns the centred box's +x face with the grid edge.
          expect(box.max[0] + (min[0] + max[0]) / 2).toBeCloseTo(0, 4);
          if (index < 2) expect(min[0]).toBe(-span);
          const under = mesh.triangles.filter(({ p }) => p.some((u) => u[0] < 0) && p.some((u) => u[0] > -span));
          const ys = under.flatMap(({ p }) => p.map(([, y]) => y));
          expect(Math.min(...ys)).toBeCloseTo(box.min[1], 3);
          expect(Math.max(...ys)).toBeLessThanOrEqual(box.max[1]);
          expect(max[1]).toBeCloseTo(box.max[1], 3);
          for (let lane = 0; lane <= index; ++lane)
            checkDodge(mesh, -(lane + 0.5) * LANES.laneSpacing, box.max[2] - box.min[2], low);
        }
      }
    }
  });

  test("stone footholds retain their jump cues and landable tops", () => {
    for (const [id, source] of [
      ["canyon.fall", "port.stack"], ["canyon.slab", "port.roof-stack"], ["canyon.boulder", "port.pallet"],
    ]) {
      for (const [i, v] of named(id).entries()) {
        expect(v.collision).toEqual(named(source)[i].collision);
        const [box] = v.collision;
        for (const mesh of shapes(v)) {
          expect(mesh.bounds().max[1]).toBe(box.max[1]);
          checkDodge(mesh, 0, box.max[2] - box.min[2], true);
        }
      }
    }
    expect(named("canyon.boom").map((v) => v.collision)).toEqual(named("port.jib").map((v) => v.collision));
  });

  test("upper paths keep their pitches and even a boosted jump cannot clear a pillar", () => {
    for (const [id, source] of [["canyon.ledge", "port.roof"], ["canyon.step", "port.step"], ["canyon.ramp", "port.ramp"]]) {
      for (const [i, v] of named(id).entries()) {
        const reference = build(named(source)[i]).bounds();
        for (const mesh of [build(v), FAMILIES[v.family].silhouette(v.params)]) {
          const { min, max } = mesh.bounds();
          expect(min[2]).toBeCloseTo(reference.min[2], 3);
          expect(max[2]).toBeCloseTo(reference.max[2], 3);
          expect(max[1]).toBeCloseTo(reference.max[1], 3);
        }
      }
    }
    const boosted = LANES.upperHeight + CIMES.waterTankTop + LANES.jumpHeight * 1.6;
    for (const [i, v] of named("canyon.pillar").entries()) {
      const reference = build(named("port.funnel")[i]).bounds();
      for (const mesh of shapes(v)) {
        const { min, max } = mesh.bounds();
        for (const axis of [0, 2]) {
          expect(min[axis]).toBeCloseTo(reference.min[axis], 3);
          expect(max[axis]).toBeCloseTo(reference.max[axis], 3);
        }
        expect(max[1] - CIMES.cut).toBeGreaterThan(boosted);
      }
    }
  });
});

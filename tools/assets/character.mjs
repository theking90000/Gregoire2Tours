/** C53: game meshes from the detailed GLBs. Retain the smooth normals and
 * linear vertex colours. Each joint gets one draw in the body's coordinates. */
import { getBounds } from "@gltf-transform/core";
import { transformPrimitive } from "@gltf-transform/functions";
import { MeshoptSimplifier } from "meshoptimizer";
import { arraysDocument, writeGlb } from "./modeling/glb.mjs";
import { LIMITS, characterPartBudget } from "./model-list.mjs";
import { splitCactus, splitKnee, splitTrunk } from "./leg-meshes.mjs";
import { craftOf } from "./crafts.mjs";

// C56 masters contain one painted mesh per moving joint.
const SURFACES = new Map([
  ["PatapimHead_Surface", "head"], ["Cup_Surface", "head"],
  ["PatapimLeftArm_Surface", "arm-left"], ["Arm_L_Surface", "arm-left"],
  ["PatapimRightArm_Surface", "arm-right"], ["Arm_R_Surface", "arm-right"],
  ["PatapimLeftLeg_Surface", "leg-left"], ["Thigh_L_Surface", "leg-left"],
  ["PatapimRightLeg_Surface", "leg-right"], ["Thigh_R_Surface", "leg-right"],
  ["PatapimLeftFoot_Surface", "foot-left"], ["Ribbon_L_Surface", "shoe-left"],
  ["PatapimRightFoot_Surface", "foot-right"], ["Ribbon_R_Surface", "shoe-right"],
]);

// The GLB masters name each piece. Assign toes and laces by position so
// reordering nodes or renumbering duplicate names cannot mix up the feet.
function joint(craft, node) {
  const name = node.getName();
  if (SURFACES.has(name)) return SURFACES.get(name);
  if (name === "First dorsal") return "dorsal";
  if (name.startsWith("Crocodilo") && !name.endsWith("collar")) return "head";
  if (name.endsWith("payload")) return "payload";
  if (craft.id === "chimpanzini" && !/^(Peel|Banana)/.test(name)) return "head";
  if (name.startsWith("Front sandal")) return "front";
  if (name.startsWith("Back sandal")) return "back";
  if (name === "Head • Nostrils") return "trunk";
  if (name.endsWith("propeller L") || name.endsWith("lobe 05")) return "left";
  if (name.endsWith("propeller R") || name.endsWith("lobe 02")) return "right";
  if (name === "Third foot") return "fin-rear";
  if (name.startsWith("Pectoral")) {
    const { min, max } = getBounds(node);
    return min[0] + max[0] > 0 ? "fin-left" : "fin-right";
  }
  if (/^(Knee|Foot|Toe(\.|$))/.test(name)) {
    const { min, max } = getBounds(node);
    return min[0] + max[0] > 0 ? "left" : "right";
  }
  if (/^(Toe |Rubber|Foam|Midsole|Running shoe|Heel|Flare|Eyestay|Seam|Outsole|Tongue|Eyelet|Lacing|Collar|Padded inset)/.test(name)) {
    const { min, max } = getBounds(node);
    if (max[2] < 0) return "rear";
    return min[0] + max[0] > 0 ? "left" : "right";
  }
  return "body";
}

// Linear tints for the backlit chase view. Keep the master's gradients
// and the contrast between adjacent materials, especially in the hangar.
const TINTS = new Map([
  ["Honey oak • satin finish", [1.18, 1.06, 0.88]],
  ["Ocean • countershading", [0.98, 1.28, 1.30]],
  ["Azure knit", [1, 1.25, 1.16]],
  ["Moss | brushed velvet", [1.10, 1.45, 1.28]],
  ["Peel | ripe gold", [1.25, 1.16, 0.84]],
  ["Pulp | honey", [1.24, 1.28, 1.12]],
  ["Prickly pear", [1.07, 1.38, 1.22]],
  ["Elephant", [1.24, 1.25, 1.34]],
  ["Strap", [1.45, 1.12, 0.98]],
  ["Snout", [1.08, 1.35, 1.14]],
  ["Scales", [0.85, 1.06, 0.92]],
  ["Lower jaw", [1.28, 1.38, 1.19]],
]);

function collect(node, mesh) {
  const { positions, normals, colors, indices, locked } = mesh;
  // The canopy, hull stripes and engine rims share edges with the skin.
  // Meshopt's Protect flag keeps those colour seams during permissive reduction.
  const shell = /^Bombardino • (cockpit|fuselage|engine [LR])$/.test(node.getName());
  for (const original of node.getMesh().listPrimitives()) {
    const prim = original.clone();
    for (const key of ["POSITION", "NORMAL"])
      prim.setAttribute(key, original.getAttribute(key).clone());
    transformPrimitive(prim, node.getWorldMatrix());
    const position = prim.getAttribute("POSITION"), normal = prim.getAttribute("NORMAL");
    const tint = prim.getAttribute("COLOR_0");
    const material = prim.getMaterial();
    const base = [...material.getBaseColorFactor()];
    // The maple bat crosses the oak body. Give it its own blond finish.
    const finish = node.getName().startsWith("Bat •")
      ? [1.65, 2.15, 2.05] : TINTS.get(material.getName());
    // Keep the fuselage and its collar on the same reduction as the canopy.
    if (finish && !node.getName().endsWith("armored collar")) {
      for (let k = 0; k < 3; k++) base[k] *= finish[k];
    }
    const start = positions.length / 3;
    const cable = node.getName().endsWith("payload") && prim.getMaterial().getName() === "Deep shadows";
    for (const i of prim.getIndices().getArray()) indices.push(start + i);
    for (let i = 0; i < position.getCount(); i++) {
      const [x, y, z] = position.getElement(i, []);
      // Keep the thin cable attached after simplification and visible at game scale.
      if (cable) positions.push(x * 2.6, -1 + (y + 1) * 1.24, 0.213 + (z - 0.213) * 2.6);
      else positions.push(x, y, z);
      locked.push(cable ? 1 : shell ? 2 : 0);
      normals.push(...normal.getElement(i, []));
      const c = tint ? tint.getElement(i, []) : [1, 1, 1];
      colors.push(Math.min(1, c[0] * base[0]), Math.min(1, c[1] * base[1]), Math.min(1, c[2] * base[2]));
    }
  }
}

async function split(io, craft) {
  const doc = await io.read(craft.source);
  const scene = doc.getRoot().getDefaultScene();
  const meshes = new Map(["body", ...craft.parts].map((id) =>
    [id, { positions: [], normals: [], colors: [], indices: [], locked: [] }]));
  // Cut the cactus before adding the elephant's head to its torso.
  const cactus = doc.getRoot().listNodes().find((node) => node.getName() === "Saguaro • Prickly pear");
  const elephant = doc.getRoot().listNodes().find((node) => node.getName() === "Head • Elephant");
  if (cactus) {
    collect(cactus, meshes.get("body"));
    splitCactus(meshes.get("body"), meshes.get("front-leg"), meshes.get("back-leg"));
    // Hinge the trunk below the jaw, before adding the fixed tusks.
    collect(elephant, meshes.get("body"));
    splitTrunk(meshes.get("body"), meshes.get("trunk"));
  }
  scene.traverse((node) => {
    // Separate hair and thorns are sub-pixel in flight.
    if (!node.getMesh() || node === cactus || node === elephant || /groom|Spines|Areoles/.test(node.getName())) return;
    collect(node, meshes.get(joint(craft, node)));
  });
  if (craft.id === "tung") {
    for (const leg of ["left", "right"]) splitKnee(meshes.get(leg), meshes.get(`shin-${leg}`));
  }
  return { craft, bounds: getBounds(scene), meshes };
}

// The builder writes the body then its parts. Keep just the current set.
let current;
export async function buildCharacter(io, variant, path) {
  await MeshoptSimplifier.ready;
  const [, id, part = "body"] = variant.id.split(".");
  if (current?.craft.id !== id) current = await split(io, craftOf(id));
  const { positions, normals, colors, indices, locked } = current.meshes.get(part);
  if (!indices.length) throw new Error(`${variant.id}: no geometry`);
  // Reserve only the triangles a joint can actually use. The two C56
  // masters already fit as a whole, including the long toes.
  const reserve = (name) => Math.min(characterPartBudget(name), current.meshes.get(name).indices.length / 3);
  const budget = variant.part ? characterPartBudget(part)
    : LIMITS.plane.triangles - current.craft.parts.reduce((n, name) => n + reserve(name), 0);
  const xyz = new Float32Array(positions), rgb = new Float32Array(colors);
  const [reduced] = MeshoptSimplifier.simplifyWithAttributes(
    new Uint32Array(indices), xyz, 3, rgb, 3, [0.03, 0.03, 0.03], new Uint8Array(locked),
    Math.min(indices.length, 3 * budget), 1, ["Permissive", "Prune"],
  );
  const [remap, count] = MeshoptSimplifier.compactMesh(reduced);
  const compact = (array) => {
    const out = new Float32Array(count * 3);
    remap.forEach((index, i) => {
      if (index < count)
        for (let k = 0; k < 3; k++) out[3 * index + k] = array[3 * i + k];
    });
    return out;
  };
  const game = arraysDocument({ positions: compact(xyz), normals: compact(normals), colors: compact(rgb), indices: reduced }, variant.silhouette);
  await writeGlb(io, game, path);
  return current.bounds;
}

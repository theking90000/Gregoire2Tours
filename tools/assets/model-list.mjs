/**
 * Reads the model list (models.mjs): checks every entry, expands variants,
 * and holds the guards every built model goes through: plausible size per
 * category and collision box inside the model (blocking: these catch unit
 * and setting mistakes), triangle budget per category (indicative: going
 * over it is a warning, a model may be heavier on purpose).
 *
 * Errors and warnings are one readable line, the model first:
 *   models.mjs: building.mid b: unknown setting "flors" (settings of building-mid: width, depth, …)
 *   building.mid b: 3120 triangles, over the indicative building budget of 2500
 *
 * No Node API here: the gallery (tools/gallery) imports it in the browser.
 */
import { FAMILIES } from "./families/index.mjs";

/**
 * Per category: indicative triangle budget of one variant, and the plausible size range
 * of its bounding box in metres, [width (x), height (y), length (z)].
 */
export const LIMITS = {
  plane: { triangles: 8000, min: [5, 2, 5], max: [80, 30, 80] },
  // The peaks' towers (C07) rise from the fog 260 m under the floor, up to
  // 300 m over it; their long buildings are sections of up to 180 m.
  building: { triangles: 2500, min: [4, 3, 4], max: [80, 560, 200] },
  // The peaks' tower cranes reach over two lanes from beside the grid, a
  // skybridge over the three lanes and its two cores (C08).
  obstacle: { triangles: 2000, min: [0.5, 0.5, 0.5], max: [200, 400, 80] },
  scenery: { triangles: 1000, min: [0.3, 0.3, 0.3], max: [60, 80, 60] },
  // What the plane picks up (C11): the coin is 8 × 8 × 2.3 m, 416 triangles;
  // hundreds of them on screen at once, on a phone. Power-ups (C25), ≈ 10 m.
  pickup: { triangles: 500, min: [0.5, 0.5, 0.1], max: [15, 15, 15] },
};

/**
 * The guards of a craft's spinning part (C33: `part: true`, a propeller, a
 * rotor): category plane in the catalog, but thin and light.
 */
export const PART_LIMITS = { triangles: 600, min: [0.2, 0.1, 0.1], max: [48, 16, 48] };

// A face needs more detail than a propeller. The body pays for the
// difference, keeping each articulated character within the plane budget.
export function characterPartBudget(name) {
  if (name === "head") return 3500;
  if (name.startsWith("foot-")) return 1200;
  if (name === "dorsal" || name === "payload") return 300;
  if (name.startsWith("fin-")) return 170;
  if (name.endsWith("-leg")) return 1000;
  return PART_LIMITS.triangles;
}

// Tiled scenery (C38): large sections of terrain, still within the scenery
// triangle budget. Keep the small prop guards on everything else.
const TILE_LIMITS = { ...LIMITS.scenery, max: [500, 220, 250] };

const ID = /^[a-z0-9]+(?:[.\-_][a-z0-9]+)*$/;
const VARIANT_NAME = /^[a-z0-9]+$/;
const ENTRY_FIELDS = ["id", "category", "essential", "onDemand", "part", "tile", "biomes", "builder", "livery", "family", "source", "turn", "file", "size", "params", "collision", "variants"];
const VARIANT_FIELDS = ["name", "params", "collision"];
const SIZE_AXES = ["width", "height", "length"];

const list = (values) => values.join(", ");
const isObject = (v) => v !== null && typeof v === "object" && !Array.isArray(v);

function unknownFields(where, value, known) {
  for (const key of Object.keys(value))
    if (!known.includes(key)) throw new Error(`${where}: unknown field "${key}" (expected ${list(known)})`);
}

/** The most collision boxes a model may have (engine/assets catalog.hpp, kMaxCollisionBoxes). */
export const MAX_COLLISION_BOXES = 8;

function checkBox(where, box) {
  const vec = (v) => Array.isArray(v) && v.length === 3 && v.every(Number.isFinite);
  if (!isObject(box) || !vec(box.min) || !vec(box.max) || Object.keys(box).length !== 2)
    throw new Error(`${where}: collision must be { min: [x, y, z], max: [x, y, z] } in metres, or a list of them`);
  if (box.min.some((v, a) => v > box.max[a])) throw new Error(`${where}: collision min is above max`);
}

/** One box or a list of boxes (C06: a crane is its mast and its jib), always returned as a list. */
function checkCollision(where, collision) {
  const boxes = Array.isArray(collision) ? collision : [collision];
  if (!boxes.length || boxes.length > MAX_COLLISION_BOXES)
    throw new Error(`${where}: collision needs 1 to ${MAX_COLLISION_BOXES} boxes`);
  boxes.forEach((box, i) => checkBox(boxes.length > 1 ? `${where} collision[${i}]` : where, box));
  return boxes.map(({ min, max }) => ({ min, max }));
}

function checkParams(where, family, params) {
  if (!isObject(params)) throw new Error(`${where}: params must be an object of settings`);
  const defaults = FAMILIES[family].DEFAULTS;
  const known = Object.keys(defaults);
  for (const [key, value] of Object.entries(params)) {
    if (!known.includes(key)) throw new Error(`${where}: unknown setting "${key}" (settings of ${family}: ${list(known)})`);
    if (typeof value !== typeof defaults[key])
      throw new Error(`${where}: setting "${key}" must be a ${typeof defaults[key]}, got ${JSON.stringify(value)}`);
  }
}

/**
 * Checks `models` (the MODELS list) and returns one item per variant, in
 * list order:
 *   { id, category, essential, onDemand, part (when true), variant, file, silhouette, size,
 *     collision, builder (+ livery) | family + params | source + turn }
 * A model without `variants` has one, named "" (its silhouette is its id);
 * variant `b` of `building.mid` is models/building-mid-b.glb, silhouette
 * `building.mid.b`.
 */
export function resolveModels(models) {
  if (!Array.isArray(models) || !models.length) throw new Error("models.mjs: MODELS must be a non-empty array");
  const ids = new Set(), files = new Set();
  const out = [];
  models.forEach((model, index) => {
    const where = `models.mjs: ${model?.id ?? `MODELS[${index}]`}`;
    if (!isObject(model)) throw new Error(`${where}: an entry must be an object`);
    unknownFields(where, model, ENTRY_FIELDS);
    if (typeof model.id !== "string" || !ID.test(model.id))
      throw new Error(`${where}: id must be lowercase words joined by . - _ (e.g. "building.mid")`);
    if (ids.has(model.id)) throw new Error(`${where}: listed twice`);
    ids.add(model.id);
    if (!(model.category in LIMITS))
      throw new Error(`${where}: unknown category "${model.category}" (expected ${list(Object.keys(LIMITS))})`);
    if (model.essential !== undefined && typeof model.essential !== "boolean")
      throw new Error(`${where}: essential must be true or false`);
    if (model.onDemand !== undefined && typeof model.onDemand !== "boolean")
      throw new Error(`${where}: onDemand must be true or false`);
    if (model.part !== undefined && (model.part !== true || model.category !== "plane"))
      throw new Error(`${where}: part is true for a craft's spinning part (category plane), or left out`);
    if (model.tile !== undefined && (model.tile !== true || model.category !== "scenery"))
      throw new Error(`${where}: tile is true for large scenery sections, or left out`);
    if (model.onDemand && model.essential)
      throw new Error(`${where}: a model is essential (loaded at startup) or on demand (only when the game asks), not both`);
    if (!Array.isArray(model.biomes) || !model.biomes.length ||
        !model.biomes.every((b) => typeof b === "string" && (b === "*" || ID.test(b))) ||
        new Set(model.biomes).size !== model.biomes.length || (model.biomes.includes("*") && model.biomes.length > 1))
      throw new Error(`${where}: biomes must list the biomes the model belongs to, e.g. ["cimes"], or ["*"] for every biome`);
    if ([model.builder, model.family, model.source].filter((v) => v !== undefined).length !== 1)
      throw new Error(`${where}: give one of family (tools/assets/families/), source (a model made by hand, ` +
        `assets-src/models/…) or builder (a script that writes the file)`);
    if (model.turn !== undefined && (model.source === undefined || ![0, 90, 180, 270].includes(model.turn)))
      throw new Error(`${where}: turn is for imported models (source): 0, 90, 180 or 270 degrees`);
    if (model.size !== undefined) {
      const entries = isObject(model.size) ? Object.entries(model.size) : [];
      if (entries.length !== 1 || !SIZE_AXES.includes(entries[0][0]) || !(entries[0][1] > 0))
        throw new Error(`${where}: size must be one of { width | height | length: metres }, got ${JSON.stringify(model.size)}`);
    }
    if (model.builder !== undefined) {
      if (typeof model.file !== "string" || !/^models\/[a-z0-9\-_]+\.glb$/.test(model.file))
        throw new Error(`${where}: a builder model needs its file, e.g. "models/plane.glb"`);
      if (model.variants !== undefined || model.params !== undefined)
        throw new Error(`${where}: variants and params are for families; a builder makes one file`);
      if (model.livery !== undefined && (model.builder !== "plane" || typeof model.livery !== "string"))
        throw new Error(`${where}: livery is the plane builder's: the id of a livery of liveries.mjs`);
    } else if (model.livery !== undefined) {
      throw new Error(`${where}: livery is the plane builder's: the id of a livery of liveries.mjs`);
    } else if (model.source !== undefined) {
      if (typeof model.source !== "string" || !/^assets-src\/models\/[a-z0-9\-_/]+\.(glb|gltf)$/.test(model.source))
        throw new Error(`${where}: source must be a .glb or .gltf under assets-src/models/, e.g. "assets-src/models/bench/bench.glb"`);
      if (model.file !== undefined || model.variants !== undefined || model.params !== undefined)
        throw new Error(`${where}: an imported model is one file named after its id: no file, variants or params`);
    } else {
      if (!(model.family in FAMILIES))
        throw new Error(`${where}: unknown family "${model.family}" (known: ${list(Object.keys(FAMILIES))})`);
      if (model.file !== undefined) throw new Error(`${where}: a family model's files are named after its id and variants`);
      checkParams(where, model.family, model.params ?? {});
    }
    const modelCollision = model.collision === undefined ? undefined : checkCollision(where, model.collision);

    const variants = model.variants ?? [{ name: "" }];
    if (!Array.isArray(variants) || !variants.length) throw new Error(`${where}: variants must be a non-empty array`);
    const names = new Set();
    for (const variant of variants) {
      if (!isObject(variant)) throw new Error(`${where}: a variant must be an object`);
      const at = variant.name ? `${where} ${variant.name}` : where;
      unknownFields(at, variant, VARIANT_FIELDS);
      if (model.variants && !(typeof variant.name === "string" && VARIANT_NAME.test(variant.name)))
        throw new Error(`${at}: a variant needs a name of lowercase letters and digits ("a", "b", "glass"…)`);
      if (names.has(variant.name)) throw new Error(`${at}: variant listed twice`);
      names.add(variant.name);
      if (variant.params !== undefined) checkParams(at, model.family, variant.params);
      const collision = variant.collision === undefined ? modelCollision : checkCollision(at, variant.collision);

      const stem = model.id.replace(/[._]/g, "-") + (variant.name ? `-${variant.name}` : "");
      const file = model.file ?? `models/${stem}.glb`;
      if (files.has(file)) throw new Error(`${at}: file ${file} is already used by another model`);
      files.add(file);
      const open = FAMILIES[model.family]?.silhouette;
      const name = variant.name ? `${model.id}.${variant.name}` : model.id;
      out.push({
        id: model.id,
        category: model.category,
        essential: model.essential ?? false,
        onDemand: model.onDemand ?? false,
        ...(model.part ? { part: true } : {}),
        ...(model.tile ? { tile: true } : {}),
        biomes: [...model.biomes],
        variant: variant.name,
        file,
        silhouette: open ? `${name}.open` : name,
        size: model.size,
        collision,
        ...(model.builder !== undefined
          ? { builder: model.builder, ...(model.livery !== undefined ? { livery: model.livery } : {}) }
          : model.source !== undefined
            ? { source: model.source, turn: model.turn ?? 0 }
            : { family: model.family, params: { ...model.params, ...variant.params } }),
      });
    }
  });
  return out;
}

/** "building.mid b" or "plane.airliner": how errors and logs name a variant. */
export const variantLabel = (v) => (v.variant ? `${v.id} ${v.variant}` : v.id);

/**
 * Guards on a built variant, given what was measured on its file: triangles
 * and bounds ({ min, max }, metres). Throws a readable error for an
 * implausible size or a collision box outside the model; returns the
 * warnings (triangle budget exceeded), one line each.
 */
export function checkMeasures(variant, { triangles, bounds }) {
  const label = variantLabel(variant);
  // The trunk of a character on its own can be shorter than a plane.
  // The assembled dimensions are checked in crafts.test.mjs.
  const limit = variant.part ? PART_LIMITS : variant.tile ? TILE_LIMITS : LIMITS[variant.category];
  const min = variant.builder === "character" && !variant.part ? [5, 2, 4] : limit.min;
  const warnings = [];
  const budget = variant.part && variant.builder === "character"
    ? characterPartBudget(variant.id.split(".").at(-1)) : limit.triangles;
  if (triangles > budget)
    warnings.push(`${label}: ${triangles} triangles, over the indicative ${variant.part ? "part" : variant.category} budget of ${budget}`);
  const size = bounds.max.map((v, a) => v - bounds.min[a]);
  const axes = ["width", "height", "length"];
  for (let a = 0; a < 3; a++) {
    if (size[a] < min[a] || size[a] > limit.max[a])
      throw new Error(`${label}: ${axes[a]} ${size[a].toFixed(1)} m is not plausible for a ${variant.category} ` +
        `(expected ${min[a]} to ${limit.max[a]} m)`);
  }
  const slack = 0.01; // bounds are rounded outwards to the millimetre
  for (const box of variant.collision ?? []) {
    if (box.min.some((v, a) => v < bounds.min[a] - slack) || box.max.some((v, a) => v > bounds.max[a] + slack))
      throw new Error(`${label}: collision box [${box.min}] to [${box.max}] goes outside the model ` +
        `([${bounds.min}] to [${bounds.max}])`);
  }
  return warnings;
}

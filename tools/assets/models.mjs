/**
 * The game's models: one entry per catalog id. `just assets` builds every
 * variant, checks it against the guards of model-list.mjs (plausible size
 * per category, blocking; triangle budget, a warning), then writes assets/models/silhouettes.glb
 * and assets/catalog.json from this list. `just gallery` shows them all.
 *
 * Fields of an entry (checked by resolveModels() in model-list.mjs):
 * - id: the catalog id the game asks for (lowercase words joined by . - _).
 * - category: plane, building, obstacle or scenery (sets the guards, LIMITS).
 * - essential: loaded before the first screen; the others stream in later.
 * - family: the model's family, tools/assets/families/<family>.mjs, built in
 *   metres with the modeling library; or
 * - builder: a function of optimize-models.mjs that writes `file` itself
 *   (the plane's script, imported files).
 * - file: builder models only; family files are named after the id and the
 *   variant: building.mid b → models/building-mid-b.glb.
 * - size: one target dimension in metres ({ width | height | length }); the
 *   model is scaled uniformly to it and recentred (scale.mjs). Left out for
 *   models built in metres (families): they are only recentred.
 * - params: settings of the family shared by every variant (see the
 *   family's DEFAULTS; an unknown setting is an error).
 * - variants: interchangeable versions under the same id, each one a set of
 *   settings: [{ name: "a", params: { … } }, …]. Its silhouette is named
 *   `<id>.<name>`. Without variants, a model has one, named after its id.
 * - collision: optional collision box { min: [x, y, z], max: [x, y, z] } in
 *   metres, in the model's final coordinates, on the entry or a variant;
 *   default: the model's bounds. Must stay inside the model.
 */
export const MODELS = [
  {
    id: "plane.airliner",
    category: "plane",
    essential: true,
    builder: "plane",
    file: "models/plane.glb",
    size: { length: 48 }, // a mid-size airliner
  },
  {
    // TEMPORARY: the current tower, rebuilt from a World Trade Center model,
    // kept under a neutral id until C22 replaces the file with invented
    // buildings (same id) and deletes the tower and its source. Not essential:
    // it exercises background streaming.
    id: "building.tall",
    category: "building",
    essential: false,
    builder: "tower",
    file: "models/tower.glb",
    size: { height: 150 },
  },
  {
    // Trial office block of the modeling library (C22), to be validated.
    id: "building.mid",
    category: "building",
    essential: true,
    family: "building-mid",
    variants: [
      { name: "a", params: { waterTank: true, airConditioners: 3 } },
      {
        name: "b",
        params: {
          width: 20, depth: 20, floors: 12, setbackFloors: 3,
          facade: "facade.rose", airConditioners: 1, mast: true,
        },
      },
    ],
  },
  {
    id: "building.low",
    category: "building",
    essential: true,
    family: "building-low",
    variants: [
      { name: "a", params: {} }, // 3 floors, rose, balconies
      {
        name: "b",
        params: {
          width: 14, floors: 4, facade: "facade.mint", awning: "facade.blue",
          balconies: 0, waterTank: true, airConditioners: 2,
        },
      },
    ],
  },
  {
    // DRAFT of the invented building.tall, under a provisional id so that the
    // temporary tower keeps its id until the user validates this one (C22
    // T5: this entry takes the id building.tall, the tower entry goes).
    id: "building.tall-draft",
    category: "building",
    essential: false,
    family: "building-tall",
    variants: [
      { name: "a", params: {} }, // lilac, three tiers
      {
        name: "b",
        params: {
          width: 22, depth: 22, tiers: [22, 10], bay: 2.6, windowBand: 0.7,
          facade: "facade.blue", glazing: "glazing.dark", antenna: 14,
        },
      },
    ],
  },
  {
    id: "obstacle.crane",
    category: "obstacle",
    essential: false,
    family: "obstacle-crane",
  },
  {
    id: "obstacle.antenna",
    category: "obstacle",
    essential: false,
    family: "obstacle-antenna",
  },
  {
    id: "obstacle.balloon",
    category: "obstacle",
    essential: false,
    family: "obstacle-balloon",
    variants: [
      { name: "a", params: {} }, // coral and white
      { name: "b", params: { stripes: ["obstacle.yellow", "obstacle", "obstacle.white"], crown: "obstacle.yellow" } },
    ],
  },
  {
    id: "scenery.tree",
    category: "scenery",
    essential: false,
    family: "scenery-tree",
    variants: [
      { name: "broadleaf", params: { kind: "broadleaf" } },
      { name: "conifer", params: { kind: "conifer", height: 11, foliage: "foliage.dark" } },
    ],
  },
  {
    id: "scenery.water-tower",
    category: "scenery",
    essential: false,
    family: "scenery-water-tower",
  },
];

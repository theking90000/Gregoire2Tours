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
 * - source: a model made by hand (.glb or .gltf under assets-src/models/),
 *   imported by import-model.mjs: colours snapped to the palette, flat
 *   faces; `turn` (0, 90, 180, 270 degrees about y) brings its front to +z;
 *   or
 * - builder: a function of optimize-models.mjs that writes `file` itself
 *   (the plane's script).
 * - file: builder models only; the others are named after the id and the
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
 *   metres, in the model's final coordinates, on the entry or a variant, or
 *   a list of up to 8 boxes when one would be unfair (a crane: mast and
 *   jib, C06); default: the model's bounds. Must stay inside the model. The
 *   gallery draws them.
 */
export const MODELS = [
  {
    id: "plane.airliner",
    category: "plane",
    essential: true,
    builder: "plane",
    file: "models/plane.glb",
    size: { length: 48 }, // a mid-size airliner
    // Forgiving (C06, decision 2): the fuselage and the engines, not the
    // wing tips, the fin or the gear: ~40 % of a lane wide, the nose and
    // the tail cone trimmed. The simulation centres it on the plane.
    collision: { min: [-9, 1.2, -20], max: [9, 7.1, 23] },
  },
  {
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
    id: "building.tall",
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
    // The mast with its head and cab, the jib, the hook, the counter-jib
    // (C06): one box would close the whole space under the jib.
    collision: [
      { min: [-15.3, 0, -1.7], max: [-11.3, 56.5, 3.06] },
      { min: [-13.6, 48.4, -1.1], max: [26.637, 50.9, 1.1] },
      { min: [9.9, 43.2, -0.3], max: [10.9, 48.4, 0.3] },
      { min: [-26.637, 47.2, -1.1], max: [-13.6, 50.7, 1.1] },
    ],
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
  {
    // Made by hand (C22 T6): a small glTF file exported in centimetres, its
    // panel facing -z. Tests and shows the import path.
    id: "scenery.sign",
    category: "scenery",
    essential: false,
    source: "assets-src/models/street-sign/street-sign.gltf",
    turn: 180,
    size: { height: 3.2 },
  },
];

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
import { CIMES } from "./cimes.mjs";
import { collision as craneCollision } from "./families/cimes-crane.mjs";
import { collision as helicopterCollision } from "./families/helicopter.mjs";
import { collision as mastCollision } from "./families/cimes-mast.mjs";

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

  /* ---------------------------------------------------------------------------
   * The world of peaks (C07, docs/chantiers/C07-monde.md, B8). Towers with no
   * base: their y = 0 is the cut in the fog, CIMES.cut (260 m) under the
   * flight floor; the world places them there. Heights in tools/assets/cimes.mjs.
   */
  {
    // `##`: fills a lane at every height, its top out of the screen.
    id: "tower.obstacle",
    category: "building",
    essential: false,
    family: "cimes-tower",
    params: { facade: "cimes.graphite", glazing: "cimes.darkglass" },
    variants: [
      { name: "a", params: { top: 130, crown: "spire" } },
      { name: "b", params: { top: 160, crown: "stepped", width: 34, depth: 34, facade: "cimes.slate" } },
      { name: "c", params: { top: 190, crown: "slant", width: 38, depth: 32, fins: 3 } },
      { name: "d", params: { top: 220, crown: "flat", setbacks: [0.45, 0.7, 0.88], inset: 2.5 } },
    ],
  },
  {
    // `/`: the front of a long building, a ramp from the floor to the roof.
    id: "tower.ramp",
    category: "building",
    essential: false,
    family: "cimes-long",
    params: { piece: "ramp" },
    variants: [
      { name: "a", params: {} },
      { name: "b", params: { facade: "cimes.slate", glazing: "cimes.darkglass" } },
    ],
  },
  {
    // `==`: sections of a long building, put end to end; the plane rides on top.
    id: "tower.roof",
    category: "building",
    essential: false,
    family: "cimes-long",
    variants: [
      { name: "a", params: { length: 60 } },
      { name: "b", params: { length: 90, facade: "cimes.slate", glazing: "cimes.darkglass" } },
      { name: "c", params: { length: 120, bandEvery: 5 } },
    ],
  },
  {
    // `1`, `2`: the steps of a stair up to a roof.
    id: "tower.step",
    category: "building",
    essential: false,
    family: "cimes-long",
    params: { piece: "step", length: 50 },
    variants: [
      { name: "a", params: { level: CIMES.steps[0] } },
      { name: "b", params: { level: CIMES.steps[1] } },
    ],
  },
  {
    // Decor under the grid and beside it: tops well under the floor, never touched.
    id: "tower.decor",
    category: "building",
    essential: false,
    family: "cimes-tower",
    params: { fins: 1, setbacks: [0.6], facade: "cimes.concrete" },
    variants: [
      { name: "a", params: { top: -20, width: 30, depth: 30, crown: "flat" } },
      { name: "b", params: { top: -45, width: 40, depth: 28, crown: "stepped", facade: "cimes.slate" } },
      { name: "c", params: { top: -80, width: 26, depth: 26, crown: "spire" } },
      { name: "d", params: { top: -120, width: 36, depth: 36, crown: "flat", facade: "cimes.slate", glazing: "cimes.darkglass" } },
      { name: "e", params: { top: -160, width: 32, depth: 40, crown: "slant" } },
      { name: "f", params: { top: -200, width: 44, depth: 30, crown: "flat", setbacks: [] } },
    ],
  },
  {
    // Decor beside the grid, higher than the flight: the forest of towers.
    id: "tower.skyline",
    category: "building",
    essential: false,
    family: "cimes-tower",
    params: { facade: "cimes.concrete", glazing: "cimes.glass" },
    variants: [
      { name: "a", params: { top: 80, width: 40, depth: 40, crown: "stepped" } },
      { name: "b", params: { top: 160, width: 34, depth: 34, crown: "slant", facade: "cimes.slate" } },
      { name: "c", params: { top: 250, width: 44, depth: 44, crown: "spire", setbacks: [0.35, 0.65, 0.85], inset: 3.5 } },
    ],
  },
  {
    // `A` on the floor: a mast on a lower tower's roof, to jump over.
    id: "obstacle.mast",
    category: "obstacle",
    essential: false,
    family: "cimes-mast",
    // From the floor to its cabin (C07, question 2): landing on it is landing.
    variants: [
      { name: "a", params: {}, collision: mastCollision({}) },
      {
        name: "b",
        params: { hostTop: -30, bands: 5, dishes: 4, foot: 24, facade: "cimes.concrete" },
        collision: mastCollision({ hostTop: -30, bands: 5, dishes: 4, foot: 24 }),
      },
    ],
  },
  {
    // `A` on a roof: the mast alone.
    id: "obstacle.roof-mast",
    category: "obstacle",
    essential: false,
    family: "cimes-mast",
    params: { host: false, foot: 18, bands: 3 },
    collision: mastCollision({ host: false, foot: 18, bands: 3 }),
  },
  {
    // `W`: a water tank on a roof, to jump over.
    id: "obstacle.water-tank",
    category: "obstacle",
    essential: false,
    family: "cimes-tank",
  },
  {
    // `G`: a tall tower crane beside the grid, its jib over one or two lanes, to duck under.
    id: "obstacle.tower-crane",
    category: "obstacle",
    essential: false,
    family: "cimes-crane",
    variants: [
      { name: "a", params: { jib: 60 }, collision: craneCollision({ jib: 60 }) },
      { name: "b", params: { jib: 100 }, collision: craneCollision({ jib: 100 }) },
    ],
  },
  {
    // `H`: a helicopter hovering high with a tall module hanging under it:
    // duck under the module; the helicopter tops a jump (C07 T6).
    id: "obstacle.helicopter",
    category: "obstacle",
    essential: false,
    family: "helicopter",
    params: { load: "module" },
    // The module, its slings, the cabin and the skids; not the blades nor the tail.
    collision: helicopterCollision({ load: "module" }),
    variants: [
      { name: "a", params: {} },
      { name: "b", params: { body: "obstacle.yellow", stripe: "cimes.graphite" } },
    ],
  },
  {
    // `h`: a helicopter carrying a facade panel at riding height, to jump over.
    id: "obstacle.helicopter-load",
    category: "obstacle",
    essential: false,
    family: "helicopter",
    params: { load: "panel" },
    collision: helicopterCollision({ load: "panel" }),
  },
];

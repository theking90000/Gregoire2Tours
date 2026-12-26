/**
 * The game's models: one entry per catalog id. `just assets` builds every
 * variant, checks it against the guards of model-list.mjs (plausible size
 * per category, blocking; triangle budget, a warning), then writes assets/models/silhouettes.glb
 * and assets/catalog.json from this list. `just gallery` shows them all.
 *
 * Fields of an entry (checked by resolveModels() in model-list.mjs):
 * - id: the catalog id the game asks for (lowercase words joined by . - _).
 * - category: plane, building, obstacle, scenery or pickup (sets the guards, LIMITS).
 * - essential: loaded before the first screen; the others stream in later.
 * - onDemand: never streamed by itself, loaded only when the game asks for
 *   it (assets::Library::request): the shop's liveries (C15, decision 3),
 *   the crafts (C33).
 * - part: true for a craft's spinning part (C33: propeller, rotor), its
 *   own model; lighter guards (PART_LIMITS of model-list.mjs).
 * - tile: a large section of scenery, same triangle budget as small props.
 * - biomes: the biomes the model belongs to (C16, decision 5), e.g.
 *   ["cimes"], or ["*"] for every biome (the plane). Written to the catalog;
 *   the game still loads every model (the sorting comes with a second biome).
 * - family: the model's family, tools/assets/families/<family>.mjs, built in
 *   metres with the modeling library; or
 * - source: a model made by hand (.glb or .gltf under assets-src/models/),
 *   imported by import-model.mjs: colours snapped to the palette, flat
 *   faces; `turn` (0, 90, 180, 270 degrees about y) brings its front to +z;
 *   or
 * - builder: a function of optimize-models.mjs that writes `file` itself
 *   (the airliner or a C53 character with its joints); `livery`: the plane's livery, an id of
 *   liveries.mjs (Aerolis, the default, without).
 * - file: builder models only; the others are named after the id and the
 *   variant: tower.decor b → models/tower-decor-b.glb.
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
import { cities, cityModels } from "./cities.mjs";
import { CIMES } from "./cimes.mjs";
import { PLANE_BOX, craftModels } from "./crafts.mjs";
import { LIVERIES, liveryModel } from "./liveries.mjs";
import { collision as canyonCollision } from "./families/canyon-span.mjs";
import { collision as coastCollision } from "./families/coast-span.mjs";
import { collision as craneCollision } from "./families/cimes-crane.mjs";
import { collision as hangarCollision } from "./families/cimes-hangar.mjs";
import { collision as helicopterCollision } from "./families/helicopter.mjs";
import { collision as mastCollision } from "./families/cimes-mast.mjs";
import { collision as lineCollision } from "./families/farm-line.mjs";
import { collision as balloonCollision } from "./families/farm-aerostat.mjs";
import { collision as hayCollision } from "./families/farm-hay.mjs";
import { collision as spanCollision } from "./families/port-span.mjs";
import { collision as loadCollision } from "./families/port-load.mjs";
import { collision as stackCollision } from "./families/port-stack.mjs";
import { collision as runwayCollision } from "./families/cimes-runway.mjs";
import { collision as scaffoldCollision } from "./families/cimes-scaffold.mjs";
import { collision as skybridgeCollision } from "./families/cimes-skybridge.mjs";

// Tiled landscape sections, never part of a collision or a gameplay draw.
const canyon = { biomes: ["canyon"] };
const desertTile = { ...canyon, category: "scenery", tile: true };
const rock = { ...canyon, category: "obstacle" };
const ledge = { ...canyon, category: "building", family: "canyon-ledge" };

function canyonSpan(id, kind) {
  return {
    ...rock, id, family: "canyon-span", params: { kind },
    variants: [1, 2, 3].map((lanes, i) => ({
      name: "abc"[i], params: { lanes }, collision: canyonCollision({ lanes, kind }),
    })),
  };
}

const countryside = { biomes: ["campagne"] };
const ruralTile = { ...countryside, category: "scenery", tile: true };
const farmBuilding = { ...countryside, category: "building", family: "farm-barn" };
const farmObstacle = { ...countryside, category: "obstacle" };
const balloon = { category: "obstacle", biomes: ["campagne", "canyon"], family: "farm-aerostat" };

function powerLine(id, low, cable) {
  return {
    ...farmObstacle, id, family: "farm-line", params: { low, cable },
    variants: [1, 2, 3].map((lanes) => ({
      name: "abc"[lanes - 1], params: { lanes }, collision: lineCollision({ lanes, low, cable }),
    })),
  };
}

const harbor = { biomes: ["port"] };
const landscape = { ...harbor, category: "scenery", tile: true };
const maritime = { biomes: ["port", "cote"] };
const sharedDeck = { biomes: [...maritime.biomes, ...cities] };
const structure = { ...harbor, category: "building", family: "port-deck" };
const equipment = { ...harbor, category: "obstacle" };

function span(id, kind, biomes, high = false) {
  return {
    category: "obstacle", biomes, id, family: "port-span",
    variants: [1, 2, 3].map((lanes, i) => {
      const params = { lanes, kind, high };
      return { name: "abc"[i], params, collision: spanCollision(params) };
    }),
  };
}

const coast = { biomes: ["cote"] };
const coastTile = { ...coast, category: "scenery", tile: true };
const coastObstacle = { ...coast, category: "obstacle" };
const flock = { ...coastObstacle, family: "coast-gulls" };

export const MODELS = [
  {
    id: "plane.airliner",
    category: "plane",
    essential: true,
    biomes: ["*"], // flies over every biome
    builder: "plane",
    file: "models/plane.glb",
    size: { length: 48 }, // a mid-size airliner
    // Forgiving (C06, decision 2): the fuselage and the engines, not the
    // wing tips, the fin or the gear: ~40 % of a lane wide, the nose and
    // the tail cone trimmed. The simulation centres it on the plane.
    collision: PLANE_BOX, // every craft's too (C33, decision 2; crafts.mjs)
  },
  // The airliner in the shop's other liveries (C15, decisions 2 and 3): the
  // same plane, painted otherwise, one file each (liveries.mjs). Loaded on
  // demand: the one worn and the ones looked at in the shop, never at
  // startup. Collisions are plane.airliner's: the shape is the same.
  ...LIVERIES.filter((entry) => liveryModel(entry) !== "plane.airliner").map((entry) => ({
    id: liveryModel(entry),
    category: "plane",
    onDemand: true,
    biomes: ["*"],
    builder: "plane",
    livery: entry.id,
    file: `models/plane-${entry.id}.glb`,
    size: { length: 48 },
  })),
  // The hangar's other crafts (C33): biplane, helicopter, flying wing, three
  // liveries each, their spinning parts apart (crafts.mjs). On demand; no
  // collision set: the simulation uses plane.airliner's box for all.
  ...craftModels(),
  {
    // Made by hand (C22 T6): a small glTF file exported in centimetres, its
    // panel facing -z. Tests and shows the import path.
    id: "scenery.sign",
    category: "scenery",
    essential: false,
    biomes: ["*"],
    source: "assets-src/models/street-sign/street-sign.gltf",
    turn: 180,
    size: { height: 3.2 },
  },
  {
    // The chaser (C10, decision 8: one model per role): two of them flank the
    // plane while one more bump would end the run. Invented (decision 4); no
    // collision set: it touches nothing (decision 5), the game never tests it.
    id: "plane.chaser",
    category: "plane",
    // Shown only after a first bump: streams in after the first screen. Listed
    // after scenery.sign, which tests/assets/library_tests.cpp expects first
    // among the streamed models.
    essential: false,
    biomes: ["*"],
    family: "fighter-jet",
  },
  {
    // The coin (C11, decision 6): a cartoon gold coin, 8 m, a star in
    // relief (validated by the user on 2026-12-12), upright, faces towards ±z; the game spins it about y. Essential: coins
    // line the very first segments, a silhouette box in their place would
    // read as a bug (the file is a few kilobytes). Not collided with: no
    // collision set, the rules pick it up by their own capture volume
    // (decision 4). Category pickup: its guards in LIMITS (model-list.mjs).
    id: "pickup.coin",
    category: "pickup",
    essential: true,
    biomes: ["*"],
    family: "coin",
  },

  // The power-ups (C25, decisions 4 and 5): one model each, about 10 m (the
  // coin: 8 m), and the luminous ring the five share (its own model: the
  // game spins the power-up inside it). Like the coin, no collision set: the
  // rules pick them up by their own capture volume (decision 6). Streamed:
  // none is on the runway.
  { id: "pickup.afterburner", category: "pickup", essential: false, biomes: ["*"], family: "power-up", params: { kind: "afterburner" } },
  { id: "pickup.magnet", category: "pickup", essential: false, biomes: ["*"], family: "power-up", params: { kind: "magnet" } },
  { id: "pickup.double", category: "pickup", essential: false, biomes: ["*"], family: "power-up", params: { kind: "double" } },
  { id: "pickup.super-jump", category: "pickup", essential: false, biomes: ["*"], family: "power-up", params: { kind: "jump" } },
  { id: "pickup.shield", category: "pickup", essential: false, biomes: ["*"], family: "power-up", params: { kind: "shield" } },
  { id: "pickup.halo", category: "pickup", essential: false, biomes: ["*"], family: "power-up-halo" },

  /* ---------------------------------------------------------------------------
   * The world of peaks (C07, docs/chantiers/C07-monde.md, B8). Towers with no
   * base: their y = 0 is the cut in the fog, CIMES.cut (260 m) under the
   * flight floor; the world places them there. Heights in tools/assets/cimes.mjs.
   */
  {
    // `##`: fills a lane at every height, its top out of the screen.
    id: "tower.obstacle",
    category: "building",
    essential: true, // the bulk of the scene from the first frame (C07 T6)
    biomes: ["cimes"],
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
    essential: true, // the bulk of the scene from the first frame (C07 T6)
    biomes: ["cimes"],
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
    essential: true, // the bulk of the scene from the first frame (C07 T6)
    biomes: ["cimes"],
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
    biomes: ["cimes"],
    family: "cimes-long",
    params: { piece: "step", length: 50 },
    variants: [
      { name: "a", params: { level: CIMES.steps[0] } },
      { name: "b", params: { level: CIMES.steps[1] } },
      { name: "c", params: { level: CIMES.steps[2] } }, // C07 T7b: a fourth rise to a higher roof
    ],
  },
  {
    // Decor under the grid and beside it: tops well under the floor, never touched.
    id: "tower.decor",
    category: "building",
    essential: true, // the bulk of the scene from the first frame (C07 T6)
    biomes: ["cimes"],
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
    biomes: ["cimes"],
    family: "cimes-tower",
    params: { facade: "cimes.concrete", glazing: "cimes.glass" },
    variants: [
      { name: "a", params: { top: 80, width: 40, depth: 40, crown: "stepped" } },
      { name: "b", params: { top: 160, width: 34, depth: 34, crown: "slant", facade: "cimes.slate" } },
      { name: "c", params: { top: 250, width: 44, depth: 44, crown: "spire", setbacks: [0.35, 0.65, 0.85], inset: 3.5 } },
    ],
  },
  {
    // The runway every game takes off from (C13, decisions 4 and 14): a deck
    // CIMES.runway.width × length on a tower of its own, its surface
    // CIMES.runway.top (100 m) under the floor; the world places it under the
    // middle lane, alone. Essential: on screen from the title (decision 4).
    // Not an obstacle: the plane rolls on it before the run starts, the game
    // never tests it; its box is the deck, the surface rolled on, rather than
    // the bounds that would make the whole tower one.
    id: "runway.cimes",
    category: "building",
    essential: true,
    biomes: ["cimes"],
    family: "cimes-runway",
    collision: runwayCollision(),
  },
  {
    // The shop's hangar (C15, decision 11): its own deck at the runway's
    // height, on a tower of the peaks, behind the runway and to its side,
    // out of the title camera's sight (docs/chantiers/C15-boutique.md, T2b).
    // The shop's camera glides to it, the plane in its door. On demand: the
    // game asks for variant a alone (world::HangarSettings::variant) from the
    // title. Not an obstacle: its box is the deck.
    // Variants: a barrel vault (a, chosen in T2b: the game's) or a saw-tooth
    // roof (b, kept for the gallery: never downloaded by the game).
    id: "hangar.cimes",
    category: "building",
    essential: false,
    onDemand: true,
    biomes: ["cimes"],
    family: "cimes-hangar",
    variants: [
      { name: "a", params: {}, collision: hangarCollision({}) },
      { name: "b", params: { roof: "sheds", wall: 24 }, collision: hangarCollision({ roof: "sheds", wall: 24 }) },
    ],
  },
  {
    // `A` on the floor: a mast on a lower tower's roof, to jump over.
    id: "obstacle.mast",
    category: "obstacle",
    essential: false,
    biomes: ["cimes"],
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
    biomes: ["cimes"],
    family: "cimes-mast",
    params: { host: false, foot: 18, bands: 3 },
    collision: mastCollision({ host: false, foot: 18, bands: 3 }),
  },
  {
    // `W`: a water tank on a roof, to jump over.
    id: "obstacle.water-tank",
    category: "obstacle",
    essential: false,
    biomes: ["cimes"],
    family: "cimes-tank",
  },
  {
    // `G`: a tall tower crane beside the grid, its jib over one or two lanes, to duck under.
    id: "obstacle.tower-crane",
    category: "obstacle",
    essential: false,
    biomes: ["cimes"],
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
    biomes: ["cimes", ...cities],
    family: "helicopter",
    params: { load: "module" },
    // The module, its slings, the cabin and the skids; not the blades nor the tail.
    collision: helicopterCollision({ load: "module" }),
    variants: [
      { name: "a", params: {} },
      { name: "b", params: { body: "obstacle.amber", stripe: "cimes.graphite" } },
    ],
  },
  {
    // `h`: a helicopter carrying a facade panel at riding height, to jump over.
    id: "obstacle.helicopter-load",
    category: "obstacle",
    essential: false,
    biomes: ["cimes", ...cities],
    family: "helicopter",
    params: { load: "panel" },
    collision: helicopterCollision({ load: "panel" }),
  },

  /* ---------------------------------------------------------------------------
   * The obstacle catalogue (C08, docs/chantiers/C08-obstacles.md, « Les types »).
   */
  {
    // `P`: a skybridge from a core beside the grid over one, two or three
    // lanes (the variant: a, b, c), to duck under; too tall to be jumped.
    id: "obstacle.skybridge",
    category: "obstacle",
    essential: false,
    biomes: ["cimes"],
    family: "cimes-skybridge",
    variants: [1, 2, 3].map((lanes, i) => ({
      name: "abc"[i],
      params: { lanes },
      collision: skybridgeCollision({ lanes }),
    })),
  },
  {
    // `P` over one lane, the same role and box (decision 8): a big sign.
    id: "obstacle.skybridge-sign",
    category: "obstacle",
    essential: false,
    biomes: ["cimes"],
    family: "cimes-skybridge",
    params: { kind: "sign" },
    collision: skybridgeCollision({ kind: "sign" }),
  },
  {
    // `P` over one lane: a window cleaners' cradle and its netted scaffold.
    id: "obstacle.skybridge-gondola",
    category: "obstacle",
    essential: false,
    biomes: ["cimes"],
    family: "cimes-skybridge",
    params: { kind: "gondola" },
    collision: skybridgeCollision({ kind: "gondola" }),
  },
  {
    // `s`: a low scaffold walkway from a tower under construction beside
    // the grid, over one, two or three lanes (the variant: a, b, c), to jump
    // over (C08 T3).
    id: "obstacle.scaffold",
    category: "obstacle",
    essential: false,
    biomes: ["cimes"],
    family: "cimes-scaffold",
    variants: [1, 2, 3].map((lanes, i) => ({
      name: "abc"[i],
      params: { lanes },
      collision: scaffoldCollision({ lanes }),
    })),
  },
  {
    // `S`: a high scaffold bridge, the same variants, to duck under; too
    // tall to be jumped.
    id: "obstacle.scaffold-high",
    category: "obstacle",
    essential: false,
    biomes: ["cimes"],
    family: "cimes-scaffold",
    params: { high: true },
    variants: [1, 2, 3].map((lanes, i) => ({
      name: "abc"[i],
      params: { lanes },
      collision: scaffoldCollision({ lanes, high: true }),
    })),
  },

  ...cityModels,

  // Waterfront (C38). Continuous pavement and sea, independent rows of
  // structures, vessels and cargo. Everything streams with the biome.
  { ...landscape, id: "port.quay", family: "port-quay" },
  { ...landscape, ...sharedDeck, id: "port.seawall", family: "port-seawall" },
  {
    ...landscape, id: "port.sea", family: "port-sea",
    variants: [{ name: "a" }, { name: "b", params: { phase: 3 } }],
  },
  {
    ...landscape, id: "port.warehouse", family: "port-warehouse",
    variants: [{ name: "a" }, { name: "b", params: { bays: 3, height: 24, paint: "port.edge" } }],
  },
  {
    ...landscape, id: "port.yard", family: "port-yard",
    variants: [
      { name: "a" },
      { name: "b", params: { stacks: [["blue", "sand"], ["navy"], ["red", "sand", "blue"]] } },
    ],
  },
  {
    ...landscape, id: "port.cargo", family: "port-cargo",
    variants: [{ name: "a" }, { name: "b", params: { hull: "port.navy", courses: [3, 2, 1, 2] } }],
  },
  { ...landscape, id: "port.crane", family: "port-crane" },
  {
    ...landscape, id: "port.city", family: "port-city",
    variants: [{ name: "a" }, { name: "b", params: { heights: [23, 58, 46, 61, 39, 28, 53], spire: true } }],
  },
  { ...maritime, id: "runway.port", category: "building", family: "port-runway", collision: runwayCollision() },

  // Harbor surfaces. In the peaks, the pilasters add 0.8 m to the sections'
  // nominal depths. Keep the same pitch for stretched pieces and steps.
  {
    ...structure, ...sharedDeck, id: "port.ramp", params: { kind: "ramp" },
    variants: [{ name: "a" }, { name: "b", params: { paint: "port.ship" } }],
  },
  {
    ...structure, id: "port.roof",
    variants: [
      { name: "a", params: { length: 60.8 } },
      { name: "b", params: { length: 90.8, kind: "warehouse", paint: "port.faded" } },
      { name: "c", params: { length: 120.8, kind: "warehouse" } },
    ],
  },
  {
    ...structure, ...sharedDeck, id: "port.step", params: { kind: "step", length: 50.8 },
    variants: CIMES.steps.map((level, i) => ({ name: "abc"[i], params: { level } })),
  },
  // Refitting funnels keep the four obstacle tower footprints and heights.
  {
    ...harbor, category: "building", id: "port.funnel", family: "port-funnel",
    variants: [
      { name: "a" },
      { name: "b", params: { width: 34.88, depth: 34.88, height: 176.2, paint: "port.girder" } },
      { name: "c", params: { width: 38.9, depth: 32.88, height: 201.2, paint: "port.roof" } },
      { name: "d", params: { width: 36.9, depth: 36.9, height: 225.2 } },
    ],
  },
  {
    ...equipment, ...maritime, id: "port.stack", family: "port-stack",
    variants: [
      { name: "a", collision: stackCollision() },
      { name: "b", params: { width: 22, depth: 22, colors: ["navy", "oxide"] }, collision: stackCollision({ width: 22, depth: 22 }) },
    ],
  },
  ...[
    { id: "port.roof-stack", params: { ground: false, width: 16, depth: 16 } },
    { id: "port.pallet", params: { ground: false, width: 22.6, depth: 22.4, height: CIMES.waterTankTop, colors: ["oxide", "navy", "sand"] } },
  ].map(({ id, params }) => ({ ...equipment, ...maritime, id, family: "port-stack", params, collision: stackCollision(params) })),
  {
    ...equipment, id: "port.jib", family: "port-jib",
    variants: [60, 100].map((jib, i) => ({ name: "ab"[i], params: { jib }, collision: craneCollision({ jib }) })),
  },
  {
    ...equipment, id: "port.suspended", family: "port-load", collision: loadCollision(),
    variants: [{ name: "a" }, { name: "b", params: { color: "oxide" } }],
  },
  { ...equipment, id: "port.suspended-low", family: "port-load", params: { low: true }, collision: loadCollision({ low: true }) },
  span("port.gantry", "gantry", harbor.biomes),
  { ...equipment, id: "port.hoist", family: "port-span", params: { kind: "hoist" }, collision: spanCollision({ kind: "hoist" }) },
  span("port.bridge", "bridge", sharedDeck.biomes),
  span("port.bridge-high", "bridge", ["port", ...cities], true),

  // C39. The same strip and field seams at departure and in flight.
  {
    ...ruralTile, id: "farm.meadow", family: "farm-meadow",
    variants: [0, 1, 2].map((season) => ({ name: "abc"[season], params: { season } })),
  },
  {
    ...ruralTile, id: "farm.hills", family: "farm-hills",
    variants: [
      { name: "a" }, { name: "b", params: { crest: 69 } },
      { name: "c", params: { village: true } }, { name: "d", params: { crest: 93 } },
    ],
  },
  {
    ...ruralTile, id: "farm.ridge", family: "farm-hills", params: { ridge: true },
    variants: [{ name: "a", params: { crest: 181 } }, { name: "b", params: { crest: 209 } }],
  },
  {
    ...ruralTile, id: "farm.estate", family: "farm-estate",
    variants: [{ name: "a" }, { name: "b", params: { side: -1 } }],
  },
  { ...ruralTile, id: "farm.bank", family: "farm-bank" },
  { ...ruralTile, id: "farm.turbine", family: "farm-turbine" },
  { ...ruralTile, id: "farm.rotor", family: "farm-rotor" },
  {
    ...ruralTile, id: "farm.balloon", family: "farm-balloon",
    variants: [{ name: "a" }, { name: "b", params: { stripe: "farm.blue" } }],
  },
  { ...countryside, id: "runway.campagne", category: "building", family: "farm-strip", collision: runwayCollision() },

  // C39. Preserve the order and dimensions of the common grid roles.
  {
    ...farmBuilding, id: "farm.ramp", params: { kind: "ramp", paint: "farm.straw" },
    variants: [{ name: "a" }, { name: "b", params: { paint: "farm.wheat" } }],
  },
  {
    ...farmBuilding, id: "farm.barn",
    variants: [
      { name: "a" }, { name: "b", params: { length: 90.8, paint: "farm.tile" } },
      { name: "c", params: { length: 120.8 } },
    ],
  },
  {
    ...farmBuilding, id: "farm.step", params: { kind: "step", length: 50.8, paint: "farm.straw" },
    variants: CIMES.steps.map((level, i) => ({ name: "abc"[i], params: { level } })),
  },
  {
    ...countryside, id: "farm.tower", category: "building", family: "farm-tower",
    variants: [
      { name: "a" },
      { name: "b", params: { kind: "pylon", width: 34.88, depth: 34.88, height: 176.2 } },
      { name: "c", params: { kind: "turbine", width: 38.9, depth: 32.88, height: 201.2 } },
      { name: "d", params: { kind: "red", width: 36.9, depth: 36.9, height: 225.2 } },
    ],
  },
  {
    ...farmObstacle, id: "farm.hay", family: "farm-hay",
    variants: [
      { name: "a", collision: hayCollision() },
      { name: "b", params: { width: 22, depth: 22 }, collision: hayCollision({ width: 22, depth: 22 }) },
    ],
  },
  ...[
    { id: "farm.roof-hay", params: { ground: false, width: 16, depth: 16 } },
    { id: "farm.rick", params: { ground: false, width: 22.6, depth: 22.4, height: CIMES.waterTankTop } },
  ].map(({ id, params }) => ({ ...farmObstacle, id, family: "farm-hay", params, collision: hayCollision(params) })),
  {
    ...farmObstacle, id: "farm.irrigation", family: "farm-irrigation",
    variants: [60, 100].map((jib, i) => ({ name: "ab"[i], params: { jib }, collision: craneCollision({ jib }) })),
  },
  {
    ...balloon, id: "farm.drift", collision: balloonCollision(),
    variants: [{ name: "a" }, { name: "b", params: { stripe: "farm.blue" } }],
  },
  { ...balloon, id: "farm.drift-low", params: { low: true }, collision: balloonCollision({ low: true }) },
  powerLine("farm.cable", false, true),
  { ...farmObstacle, id: "farm.drop", family: "farm-line", params: { board: 22 }, collision: lineCollision({ board: 22 }) },
  powerLine("farm.line-low", true, false),
  powerLine("farm.line-high", false, false),

  // C40. Each section is 240 m long and closes at a common cross section.
  {
    ...desertTile, id: "canyon.wash", family: "canyon-wash",
    variants: [0, 1, 2].map((drift) => ({ name: "abc"[drift], params: { drift } })),
  },
  { ...desertTile, id: "canyon.apron", family: "canyon-wash", params: { apron: true } },
  {
    ...desertTile, id: "canyon.wall", family: "canyon-wall",
    variants: [
      { name: "a" },
      { name: "b", params: { profile: 1, summit: 201, spread: 0.97 } },
      { name: "c", params: { profile: 2, summit: 102, spread: 0.59 } },
      { name: "d", params: { profile: 3, summit: 136, spread: 0.69 } },
      { name: "e", params: { profile: 4, summit: 174, spread: 0.89 } },
    ],
  },
  {
    ...desertTile, id: "canyon.rim", family: "canyon-wall", params: { rim: true },
    variants: [
      { name: "a", params: { profile: 2, summit: 209 } },
      { name: "b", params: { profile: 0, summit: 176, spread: 0.7 } },
      { name: "c", params: { profile: 4, summit: 195, spread: 0.9 } },
    ],
  },
  { ...desertTile, id: "canyon.edge", family: "canyon-edge" },
  { ...canyon, id: "runway.canyon", category: "building", family: "canyon-strip", collision: runwayCollision() },

  // C40. Keep the four tower footprints and all the stretched surface pitches.
  {
    ...canyon, id: "canyon.pillar", category: "building", family: "canyon-pillar",
    variants: [
      { name: "a" },
      { name: "b", params: { width: 34.88, depth: 34.88, height: 146, lean: -1, buttress: true } },
      { name: "c", params: { width: 38.9, depth: 32.88, height: 161, lean: -1 } },
      { name: "d", params: { width: 36.9, depth: 36.9, height: 176, buttress: true } },
    ],
  },
  {
    ...ledge, id: "canyon.ramp", params: { slope: true },
    variants: [{ name: "a" }, { name: "b", params: { stone: "canyon.rust" } }],
  },
  {
    ...ledge, id: "canyon.ledge",
    variants: [60.8, 90.8, 120.8].map((length, i) => ({ name: "abc"[i], params: { length } })),
  },
  {
    ...ledge, id: "canyon.step", params: { length: 50.8 },
    variants: CIMES.steps.map((level, i) => ({ name: "abc"[i], params: { level } })),
  },
  {
    ...rock, id: "canyon.fall", family: "canyon-rockfall",
    variants: [
      { name: "a", collision: hayCollision() },
      { name: "b", params: { width: 22, depth: 22 }, collision: hayCollision({ width: 22, depth: 22 }) },
    ],
  },
  ...[
    { id: "canyon.slab", params: { ground: false, width: 16, depth: 16 } },
    { id: "canyon.boulder", params: { ground: false, width: 22.6, depth: 22.4, height: CIMES.waterTankTop } },
  ].map(({ id, params }) => ({ ...rock, id, family: "canyon-rockfall", params, collision: hayCollision(params) })),
  {
    ...rock, id: "canyon.boom", family: "canyon-boom",
    variants: [60, 100].map((jib, i) => ({ name: "ab"[i], params: { jib }, collision: craneCollision({ jib }) })),
  },
  canyonSpan("canyon.arch", "arch"),
  { ...rock, id: "canyon.shelf", family: "canyon-span", params: { kind: "shelf" }, collision: canyonCollision({ kind: "shelf" }) },
  canyonSpan("canyon.scree", "scree"),
  canyonSpan("canyon.bridge", "rope"),

  // C41. The same spans serve both sets of upper crossings.
  { ...coastTile, id: "coast.water", family: "port-sea", params: { palette: "coast" } },
  { ...coastTile, id: "coast.cliff", family: "coast-shore" },
  { ...coastTile, id: "coast.village", family: "coast-shore", params: { island: true } },
  {
    ...coast, category: "building", id: "coast.light", family: "coast-tower",
    variants: [
      { name: "a" },
      { name: "b", params: { width: 34.88, depth: 34.88, height: 137, sail: true } },
      { name: "c", params: { width: 38.9, depth: 32.88, height: 157, stripe: "obstacle" } },
      { name: "d", params: { width: 36.9, depth: 36.9, height: 144, sail: true, stripe: "obstacle.amber" } },
    ],
  },
  {
    ...coast, category: "building", id: "coast.ledge", family: "coast-ledge",
    variants: [60.8, 90.8, 120.8].map((length, i) => ({ name: "abc"[i], params: { length } })),
  },
  {
    ...flock, id: "coast.flock", collision: balloonCollision(),
    variants: [{ name: "a" }, { name: "b", params: { bank: -1 } }],
  },
  { ...flock, id: "coast.flock-low", params: { low: true }, collision: balloonCollision({ low: true }) },
  {
    ...coastObstacle, id: "coast.shelf", family: "coast-shelf",
    variants: [60, 100].map((jib, i) => ({ name: "ab"[i], params: { jib }, collision: craneCollision({ jib }) })),
  },
  {
    ...coastObstacle, id: "coast.span", family: "coast-span",
    variants: [1, 2, 3].map((lanes, i) => {
      const params = { lanes, bridge: lanes !== 2 };
      return { name: "abc"[i], params, collision: coastCollision(params) };
    }),
  },
  { ...coastObstacle, id: "coast.arch", family: "coast-span", collision: coastCollision() },
];

/**
 * Models kept in the workshop but out of the game (not built, not in the
 * catalog, never downloaded): the user's choice, kept to be brought back by
 * moving the entry into MODELS.
 *
 * - scenery.cloud (C16 T3): low-poly cumulus of the family `cloud`. Shelved on
 *   2026-12-11, the user preferring no clouds (they read badly in the game:
 *   flat saucers seen edge-on, cut by the screen's edge, one below the
 *   plane among the obstacles).
 */
export const SHELVED = [
  {
    id: "scenery.cloud",
    category: "scenery",
    essential: false,
    biomes: ["*"],
    family: "cloud",
    variants: [
      { name: "a", params: { seed: 1 } },
      { name: "b", params: { seed: 2, width: 54, depth: 30, height: 26, puffs: 7 } },
      { name: "c", params: { seed: 3, width: 36, depth: 30, height: 32, puffs: 4 } },
      { name: "d", params: { seed: 4, width: 54, depth: 40, height: 18, puffs: 8 } },
    ],
  },
];

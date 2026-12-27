/**
 * Eight aircraft and seven Italian brainrots, with their liveries and
 * prices. Other candidates only appear in the gallery (SKETCHES).
 * The one source: models.mjs makes their models from it
 * (craftModels) and `just assets` writes the game's craft catalog,
 * assets/crafts.json (craftCatalog). The aircraft liveries are invented
 * (no real aircraft, airline, air force or marking).
 *
 * Fair play (decision 2): every craft has the airliner's collision box
 * (PLANE_BOX) and flight; only the look changes. All sit within the airliner's
 * bounds. The C33 aircraft also have minimum fill ratios (craft-fit.mjs).
 * The upright character silhouettes deliberately stay character-shaped.
 *
 * Model ids (all on demand, category plane):
 *   plane.<character>[.<part>]     character body or moving part
 *   plane.<craft>.<livery>          the craft in a livery (its body)
 *   plane.<craft>.<livery>.<part>   a spinning part in that livery
 * The airliner keeps its own (liveries.mjs: plane.airliner, plane.airliner.<id>).
 *
 * Points (rig) are in the craft model's final coordinates (metres, base
 * centred at the origin, nose towards +z, its left +x), like the catalog's
 * bounds and collision boxes; see craftRig().
 */
import { LIVERIES, TIERS, liveryCatalog } from "./liveries.mjs";
import { FAMILIES } from "./families/index.mjs";

/**
 * The airliner's collision box (C06, decision 2), every craft's: the
 * fuselage and the engines, not the wing tips. In the model's coordinates;
 * the simulation centres it on the plane (CENTRE).
 */
export const PLANE_BOX = { min: [-9, 1.2, -20], max: [9, 7.1, 23] };

/** The airliner's bounds (assets/catalog.json): no craft reaches out of them (tested against the catalog). */
export const AIRLINER_BOUNDS = { min: [-23.209, 0, -24], max: [23.209, 15.495, 24] };

/**
 * The point of a craft's model the game puts at the flight's centre (the
 * simulation's plane position): the airliner's bounds centre, for every
 * craft, so that the box and the wheels sit alike on all of them.
 */
export const CENTRE = [0, 7.747, 0];

// C53: joints are in the assembled model. Both sides share a clock,
// opposite signed amplitudes make them alternate. A zero swing spins.
const stride = (name, at, swing, speed = 10) => ({ name, at, axis: [1, 0, 0], speed, swing });
const propeller = (name, x) => {
  const at = [x, 8.56, 7.35];
  return { name, at, axis: [0, 0, 1], speed: 16 };
};

// The fold is relative to the parent joint, with the body at index zero.
// X bends forward, Z splays the limbs. Slides are in the parent's frame.
const hinge = (name, at, fold, extra = {}) => ({ name, at, axis: [1, 0, 0], speed: 0, fold, ...extra });

function character(id, name, file, previewYaw, poses, joints, tip, nozzle, colors) {
  const pair = ([x, y, z]) => [[x, y, z], [-x, y, z]];
  return {
    id, name, price: 5000, idea: "Brainrot italien", parts: joints.map((part) => part.name),
    source: `assets-src/models/brainrot-italien/${file}.glb`,
    previewYaw, poses, joints, trails: pair(tip), nozzles: pair(nozzle),
    liveries: [{ id, name, tier: "free", colors }],
  };
}

/** The first livery is included. Only the classic aircraft have extra paid liveries. */
export const CRAFTS = [
  {
    id: "airliner",
    name: "Avion de ligne",
    price: 0,
    idea: "Biréacteur de ligne, aile en flèche et dérive à monogramme.",
  },
  {
    id: "biplane",
    name: "Biplan",
    price: 2000, // ≈ 14 typical games (docs/chantiers/C33-appareils.md, « Prix »)
    family: "craft-biplane",
    idea: "Rétro, ailes doubles haubanées, cockpit ouvert, grosse hélice en bois.",
    parts: ["propeller"],
    liveries: [
      { id: "coquelicot", pattern: "stripes", name: "Coquelicot", tier: "free", idea: "Fuselage rouge vif, ailes crème, filets bleu nuit.", colors: { body: "#D7263D", main: "#F3E9D2", accent: "#1B2A41" } },
      { id: "mimosa", pattern: "sunburst", name: "Mimosa", tier: "common", idea: "Fuselage jaune soleil, ailes bleu ciel, filets marine.", colors: { body: "#F2B705", main: "#4C8DD6", accent: "#1F2A44" } },
      { id: "vermeil", pattern: "diamond", name: "Vermeil", tier: "rare", idea: "Rare : fuselage doré, ailes noir mat, filets ivoire.", colors: { body: "#C9A23F", main: "#2A2B30", accent: "#F4F1E8" } },
      { id: "pennant", name: "Fanion", pattern: "checks", tier: "rare", shared: "vermeil", idea: "Damier ivoire et or sur toile écarlate.", colors: { body: "#C9A23F", main: "#AA2039", accent: "#F4F1E8" } },
    ],
  },
  {
    id: "helicopter",
    name: "Hélicoptère",
    price: 3000, // ≈ 21 typical games
    family: "craft-helicopter",
    idea: "Une libellule : cabine-bulle vitrée, poutre fine et fenestron, petites ailes à nacelles ; couleurs froides, rien à voir avec l'hélicoptère obstacle.",
    parts: ["rotor", "fan"],
    liveries: [
      { id: "azur", pattern: "chevron", name: "Azur", tier: "free", idea: "Bleu franc, ceinture blanche, bouts de pales jaunes.", colors: { body: "#2B7BD6", main: "#F4F6F8", accent: "#FFC21A" } },
      { id: "menthe", pattern: "wave", name: "Menthe", tier: "common", idea: "Vert menthe, ceinture blanche, bouts bleu nuit.", colors: { body: "#2BB39A", main: "#F4F6F8", accent: "#1D3557" } },
      { id: "nocturne", pattern: "checks", name: "Nocturne", tier: "rare", idea: "Rare : noir, ceinture violette, bouts dorés.", colors: { body: "#23262E", main: "#7B4AE2", accent: "#FFD23F" } },
      { id: "polar", name: "Polaire", pattern: "peaks", tier: "rare", shared: "azur", idea: "Crêtes bleu nuit sur fond glacier et pales à pointes jaunes.", colors: { body: "#A6EAF7", main: "#16334E", accent: "#FFC21A" } },
    ],
  },
  {
    id: "flying-wing",
    name: "Aile volante",
    price: 4500, // ≈ 32 typical games
    family: "craft-flying-wing",
    idea: "Futuriste, sans queue : chevron lisse, verrière fumée, réacteurs enfouis, bandes lumineuses.",
    parts: [],
    liveries: [
      { id: "aurore", pattern: "chevron", name: "Aurore", tier: "free", idea: "Blanc nacré, bandes indigo, lumières roses.", colors: { body: "#EEF1F5", main: "#3D5AFE", accent: "#FF4FA3" } },
      { id: "lagune", pattern: "rays", name: "Lagune", tier: "common", idea: "Bleu-vert profond, bandes blanches, lumières vert vif.", colors: { body: "#1F4E5F", main: "#E9EDF2", accent: "#7CFF6B" } },
      { id: "eclipse", pattern: "orbit", name: "Éclipse", tier: "rare", idea: "Rare : noir, bandes or, lumières orangées.", colors: { body: "#17181C", main: "#C9A23F", accent: "#FF9F1C" } },
      { id: "plasma", name: "Plasma", pattern: "bolts", tier: "rare", idea: "Éclairs anis sur une aile violette.", colors: { body: "#5026A4", main: "#D3FA44", accent: "#F893CF" } },
    ],
  },
  {
    id: "aerobatic", name: "Monoplan de voltige", family: "craft-aerobatic", price: 4500,
    idea: "Verrière panoramique, capot circulaire et roues carénées.",
    parts: ["propeller"], propeller: "plane.biplane.coquelicot.propeller",
    liveries: [
      { id: "loop", name: "Boucle", tier: "free", pattern: "sunburst", colors: { body: "#EA344A", main: "#252C4A", accent: "#F7F1DE" } },
      { id: "slalom", name: "Slalom", tier: "common", pattern: "checks", colors: { body: "#FFAC24", main: "#FFF6DC", accent: "#16233C" } },
      { id: "flash", name: "Éclair", tier: "fine", pattern: "bolts", colors: { body: "#BAED39", main: "#6826A2", accent: "#FAFBF0" } },
    ],
  },
  {
    id: "bizjet", name: "Jet d’affaires", family: "craft-bizjet", price: 4500,
    idea: "Ailes à pointes relevées, moteurs arrière et empennage en T.",
    parts: [],
    liveries: [
      { id: "satin", name: "Satin", tier: "free", pattern: "chevron", colors: { body: "#F6F6F4", main: "#1E2A44", accent: "#C49A51" } },
      { id: "silk", name: "Soie", tier: "common", pattern: "wave", colors: { body: "#F7C7BA", main: "#9D2350", accent: "#FFF9E8" } },
      { id: "opal", name: "Opale", tier: "rare", pattern: "diamond", colors: { body: "#15233D", main: "#82EDDB", accent: "#F7F1DE" } },
    ],
  },
  {
    id: "seaplane", name: "Hydravion", family: "craft-seaplane", price: 5000,
    idea: "Aile haute, hélices de sens opposés et flotteurs à redan.",
    parts: ["left", "right"], propeller: "plane.biplane.coquelicot.propeller",
    liveries: [
      { id: "estuary", name: "Estuaire", tier: "free", pattern: "wave", colors: { body: "#F4F1E8", main: "#2D6A4F", accent: "#E8590C" } },
      { id: "foam", name: "Écume", tier: "common", pattern: "feather", colors: { body: "#1B91BF", main: "#FCFEFF", accent: "#1A3264" } },
      { id: "lagoon-dusk", name: "Ponant", tier: "fine", pattern: "rays", colors: { body: "#672953", main: "#FC965C", accent: "#FCF0C0" } },
    ],
  },
  {
    id: "cargo", name: "Cargo", family: "craft-cargo", price: 5000,
    idea: "Double dérive, soute large et quatre réacteurs sous voilure.",
    parts: [],
    liveries: [
      { id: "convoy", name: "Convoi", tier: "free", pattern: "stripes", colors: { body: "#F4F1E8", main: "#234160", accent: "#F1A72C" } },
      { id: "relay", name: "Relais", tier: "common", pattern: "peaks", colors: { body: "#F55843", main: "#FFF1DA", accent: "#142D46" } },
      { id: "titanium", name: "Titane", tier: "rare", pattern: "bolts", colors: { body: "#364056", main: "#A6B9CB", accent: "#F7E446" } },
    ],
  },
  // Shins and feet form a single piece. All running angles are relative
  // to the course: the bat can counter the stride independently of the legs.
  character("tung", "Tung Tung Tung Sahur", "tung-tung-tung-sahur", 154,
    { duck_pitch: 58, duck_shift: [0, -0.85, -1.95], jump_turn: [10, -32, 9] },
    [
      { ...stride("left", [1.4, 6.1, 0.45], 0.39), fold: [-55, 10, 25], jump_fold: [-85, 4, 15] },
      { ...stride("right", [0.1, 6.1, 0.45], -0.39), fold: [-55, -10, -25], jump_fold: [22, 0, -13] },
      hinge("shin-left", [1.871, 3.416, 0.484], [14, 0, 0], { parent: 1, jump_fold: [18, 0, 0] }),
      hinge("shin-right", [-0.330, 3.416, 0.411], [14, 0, 0], { parent: 2, jump_fold: [78, 0, 0] }),
    ],
    [1.4, 1, 0.4], [1.4, 1, 0.4], { body: "#BC742E", main: "#793F25", accent: "#F5C36C" }),
  // The collars are the three ankles. Each fin reaches from a shoulder
  // on the moving body to the corresponding shoe, even when riding.
  character("tralalero", "Tralalero Tralala", "tralalero-tralala", 127,
    { duck_pitch: -3, duck_shift: [0, -1.1, 0.55], jump_turn: [-10, 19, -8] },
    [
      { ...stride("left", [6.24, 2.5, 2.85], 0.28, 8), slide: [0.7, 0, -1], jump_fold: [38, 6, 12], jump_slide: [1, 3, -2.8] },
      { ...stride("right", [-5.74, 2.5, 3.8], -0.28, 8), slide: [-0.7, 0, -1], jump_fold: [-24, -5, -12], jump_slide: [0.6, 2.2, 2.8] },
      { ...stride("rear", [-0.5, 1.9, -6.5], 0.2, 8), slide: [0, 0, -1], jump_fold: [40, 0, 0], jump_slide: [-2.4, 2.8, -1] },
      hinge("dorsal", [0.25, 11.8, 2.9], [0, 0, 70]),
      hinge("fin-left", [2.4, 8, 3.4], [0, 0, 0]),
      hinge("fin-right", [-1.9, 8, 3.4], [0, 0, 0]),
      hinge("fin-rear", [-0.95, 6.1, -2.4], [0, 0, 0]),
    ],
    [6.4, 1, 3], [6.4, 1, 3], { body: "#476C93", main: "#008AE2", accent: "#F2FBFF" }),
  // The monkey ducks back into its banana and spreads the side peels.
  character("chimpanzini", "Chimpanzini Bananini", "chimpanzini-bananini", -159,
    { duck_pitch: 4, duck_shift: [0, 0.25, 0], jump_turn: [-12, -20, -13] },
    [
      { ...stride("left", [2, 7.4, 0], 0.24, 8.6), fold: [0, 0, 43], jump_fold: [18, 0, 73] },
      { ...stride("right", [-2, 7.4, -0.4], -0.24, 8.6), fold: [0, 0, -43], jump_fold: [-15, 0, -71] },
      hinge("head", [0, 8, 0], [52, 0, 0], { slide: [0, -1.6, -0.75], jump_fold: [-12, 0, 0], jump_slide: [0, 1.1, 0] }),
    ],
    [5.6, 4.5, 0], [1.5, 2.5, -1], { body: "#F6BE21", main: "#6F951B", accent: "#FFEAA3" }),
  // Lower the snout and tail and reel the payload into the belly.
  character("bombardino", "Bombardino Crocodilo", "bombardino-crocodilo", 151,
    { duck_pitch: -4, duck_shift: [0, -2.05, 0], jump_turn: [-5, -4, 4] },
    [
      propeller("left", 8.725), propeller("right", -8.725),
      hinge("head", [0, 8.8, 5], [21, 0, 0], { jump_fold: [-12, 0, 0] }),
      hinge("payload", [0, 5.7, 0.65], [8, 0, 0], { slide: [0, 3.4, -1.5], jump_fold: [18, 0, 0] }),
    ],
    [21, 8.8, -5], [8.7, 7.9, -6.4], { body: "#C2CFDB", main: "#36675C", accent: "#FBB32C" }),
  // The legs connect the moving hips to the two sandals. The lower trunk
  // hangs from the jaw independently of the fixed tusks.
  character("lirili", "Lirili Larila", "lirili-larila", -141,
    { duck_pitch: 7, duck_shift: [0, -2.6, 0], jump_turn: [-9, -19, 5] },
    [
      hinge("front-leg", [-0.19, 6.604, 1.057], [0, 0, 0]),
      hinge("back-leg", [0.184, 6.666, -4.001], [0, 0, 0]),
      { ...stride("front", [-0.5, 1.5, 2.3], 0.16, 7.2), slide: [-0.3, 0, 1.3], jump_fold: [-26, -8, 3], jump_slide: [-0.9, 2.6, 2.2] },
      { ...stride("back", [0.6, 1.5, -4.5], -0.16, 7.2), slide: [0.3, 0, -1.2], jump_fold: [34, 8, -4], jump_slide: [0.3, 2.1, -2.3] },
      hinge("trunk", [0, 9.97, 5.89], [-35, 0, 20], { jump_fold: [-38, 0, 39] }),
    ],
    [1.7, 1, -3.8], [1.7, 1, -3.8], { body: "#809639", main: "#764729", accent: "#EDC789" }),
  // The head and arms follow the torso. Hip and shoe pairs share the
  // same order on both rigs, with the left (+x) before the right.
  character("patapim", "Brr Brr Patapim", "brr-brr-patapim", 157,
    { duck_pitch: 7, duck_shift: [0, -2.65, 0] },
    [
      hinge("head", [0, 11.976, 0.011], [0, 0, 0]),
      hinge("arm-left", [2.42, 10.81, -2.269], [0, 0, 0]),
      hinge("arm-right", [-2.42, 10.81, -2.269], [0, 0, 0]),
      hinge("leg-left", [1.7, 8.68, -2.039], [0, 0, 0]),
      hinge("leg-right", [-1.7, 8.68, -2.039], [0, 0, 0]),
      stride("foot-left", [2.63, 0, -1.944], 0.3, 2 * Math.PI * 1.14),
      stride("foot-right", [-2.63, 0, -2.384], -0.3, 2 * Math.PI * 1.14),
    ],
    [3.7, 6, -2], [2.63, 0.8, -4.4], { body: "#86502A", main: "#488332", accent: "#EEAC65" }),
  character("cappuccina", "Ballerina Cappuccina", "ballerina-cappuccina", -155,
    { duck_pitch: 9, duck_shift: [0, -2.8, 0] },
    [
      hinge("head", [-0.13, 11.013, 0.145], [0, 0, 0]),
      hinge("arm-left", [1.233, 9.91, 0.163], [0, 0, 0]),
      hinge("arm-right", [-1.493, 9.91, 0.163], [0, 0, 0]),
      hinge("leg-left", [0.481, 6.564, 0.145], [0, 0, 0]),
      hinge("leg-right", [-0.742, 6.564, 0.145], [0, 0, 0]),
      stride("shoe-left", [0.421, 0, 0.666], 0.3, 2 * Math.PI / 0.99),
      stride("shoe-right", [-0.681, 0, -0.376], -0.3, 2 * Math.PI / 0.99),
    ],
    [3.85, 5.3, 0], [0.65, 0.45, -0.4], { body: "#FFF1DB", main: "#EF618E", accent: "#CF8D32" }),
];

/** The other candidates (decision 1), sketched in one livery for the gallery; never built for the game. */
export const SKETCHES = [
  { id: "sketch-seaplane", name: "Hydravion · esquisse C33", family: "craft-sketch", idea: "Aile haute, deux moteurs, deux flotteurs.", params: { kind: "seaplane", body: "#F4F1E8", main: "#2D6A4F", accent: "#E8590C" } },
  { id: "sketch-bizjet", name: "Jet d’affaires · esquisse C33", family: "craft-sketch", idea: "Fin et luxueux : ailes en flèche, réacteurs à l'arrière, empennage en T.", params: { kind: "bizjet", body: "#F6F6F4", main: "#1E2A44", accent: "#B08D57" } },
  { id: "glider", name: "Planeur", family: "craft-sketch", idea: "Très grandes ailes fines, une roue ; nacelles ajoutées pour remplir la boîte.", params: { kind: "glider", body: "#F7F7F2", main: "#C1121F", accent: "#F2B705" } },
  { id: "blimp", name: "Mini-dirigeable", family: "craft-sketch", idea: "Ballon allongé, nacelle et deux hélices dessous, quatre empennages.", params: { kind: "blimp", body: "#DCD3EC", main: "#5B3FA8", accent: "#F7C548" } },
];

/* ------------------------------------------------------------------ ids */

/** The craft of `id`. */
export function craftOf(id) {
  const craft = CRAFTS.find((c) => c.id === id);
  if (!craft) throw new Error(`unknown craft "${id}" (crafts.mjs: ${CRAFTS.map((c) => c.id).join(", ")})`);
  return craft;
}

/** The catalog id of a new craft's body in a livery: plane.<craft>.<livery>. */
export const craftModel = (craft, livery) => craft.source ? `plane.${craft.id}` : `plane.${craft.id}.${livery.id}`;

/** The catalog id of a spinning part in a livery: plane.<craft>.<livery>.<part>. */
export function partModel(craft, livery, part) {
  if (craft.propeller) return craft.propeller;
  const body = livery.shared ? craftModel(craft, { id: livery.shared }) : craftModel(craft, livery);
  return `${body}.${part}`;
}

/** The family settings of a craft's piece in a livery. */
const piece = (livery, name) => ({ piece: name, pattern: livery.pattern, ...livery.colors });

/**
 * The models of the new crafts for models.mjs: per livery its body, then
 * its spinning parts (`part: true`, guards of PART_LIMITS in model-list.mjs).
 * All on demand (the game asks for the worn craft and the one looked at).
 */
export function craftModels() {
  const characters = CRAFTS.filter((craft) => craft.source).flatMap((craft) =>
    ["", ...craft.parts].map((part) => {
      const id = part ? partModel(craft, craft.liveries[0], part) : craftModel(craft, craft.liveries[0]);
      return {
        id, category: "plane", onDemand: true, biomes: ["*"], ...(part ? { part: true } : {}),
        builder: "character", file: `models/${id.replaceAll(".", "-")}.glb`, size: { height: 15.45 },
      };
    }));
  return CRAFTS.filter((craft) => craft.family).flatMap((craft) =>
    craft.liveries.flatMap((livery) => [
      { id: craftModel(craft, livery), category: "plane", onDemand: true, biomes: ["*"], family: craft.family, params: piece(livery, "body") },
      ...(craft.propeller || livery.shared ? [] : craft.parts).map((part) => ({
        id: partModel(craft, livery, part), category: "plane", onDemand: true, biomes: ["*"], part: true,
        family: craft.family, params: piece(livery, part),
      })),
    ])).concat(characters);
}

/* ------------------------------------------------------------------ final coordinates */

/** What the common scale (scale.mjs) adds to a mesh built in metres: base centred at the origin. */
export function recentreShift(mesh) {
  const { min, max } = mesh.bounds();
  return [-(min[0] + max[0]) / 2, -min[1], -(min[2] + max[2]) / 2];
}

const mm = (v) => v.map((x) => Math.round(x * 1000) / 1000 + 0); // + 0: no -0
const add = (a, b) => a.map((x, i) => x + b[i]);

/**
 * The meshes of a new craft in its livery `index`, in final coordinates:
 * { body, parts: [{ name, mesh, at, pivot, axis, speed }] }.
 */
export function craftMeshes(craft, index = 0) {
  const family = FAMILIES[craft.family];
  const livery = craft.liveries[index];
  const built = family.build(piece(livery, "body"));
  const moving = livery.shared ? craft.liveries.find((look) => look.id === livery.shared) : livery;
  const shift = recentreShift(built);
  const rig = family.rig();
  return {
    body: built.translate(shift),
    parts: craft.parts.map((name) => {
      const part = family.build(piece(moving, name));
      const own = recentreShift(part);
      const { at, axis, speed } = rig.parts[name];
      return { name, mesh: part.translate(own), at: mm(add(at, shift)), pivot: mm(own), axis, speed };
    }),
  };
}

/** A sketch of SKETCHES in final coordinates. */
export function sketchMesh(sketch) {
  const built = FAMILIES[sketch.family].build(sketch.params);
  return built.translate(recentreShift(built));
}

/**
 * Where the game attaches things to a craft, in its model's final
 * coordinates:
 * - centre: the point put at the flight's centre (CENTRE, for all);
 * - trails: the two points the trails leave from, left (+x) then right
 *   (none: []);
 * - explosion: the centre of the crash's explosion;
 * - nozzles: where the afterburner's flames leave (C25), left then right
 *   (none: []);
 * - parts: per spinning part, `at` (where its pivot goes on the craft),
 *   `pivot` (its pivot in the part model's own coordinates), `axis` (unit,
 *   in the craft's coordinates), `speed` (radians a second, right-hand rule
 *   about the axis).
 * The airliner's are those the game had written in code (C18's wingtip
 * 22.5 m out, 1.6 m under and 6 m behind the centre; C25's nozzle 6.8 m
 * out, 3.6 m under, 1.2 m ahead), now in craft_look.hpp (kAirlinerLook).
 */
export function craftRig(craft, origins) {
  if (craft.source) {
    // Character GLBs are centred independently. Express each joint's
    // assembly-space anchor in its mesh's own coordinates as well.
    const [look] = craft.liveries;
    const body_at = mm(origins.get(craftModel(craft, look)));
    const parts = craft.joints.map((joint) => {
      const base = origins.get(partModel(craft, look, joint.name));
      return { ...joint, pivot: mm(joint.at.map((x, i) => x - base[i])) };
    });
    return { centre: CENTRE, body_at, ...craft.poses, trails: craft.trails, explosion: CENTRE, nozzles: craft.nozzles, parts };
  }
  if (!craft.family) {
    const tip = (s) => mm([s * 22.5, CENTRE[1] - 1.6, -6]);
    const nozzle = (s) => mm([s * 6.8, CENTRE[1] - 3.6, 1.2]);
    return { centre: CENTRE, trails: [tip(1), tip(-1)], explosion: CENTRE, nozzles: [nozzle(1), nozzle(-1)], parts: [] };
  }
  const family = FAMILIES[craft.family];
  const shift = recentreShift(family.build(piece(craft.liveries[0], "body")));
  const rig = family.rig();
  const { parts } = craftMeshes(craft, 0);
  return {
    centre: CENTRE,
    trails: rig.trails.map((q) => mm(add(q, shift))),
    explosion: mm(add(rig.explosion, shift)),
    nozzles: rig.nozzles.map((q) => mm(add(q, shift))),
    parts: parts.map(({ name, at, pivot, axis, speed }) => ({ name, at, pivot, axis, speed })),
  };
}

/* ------------------------------------------------------------------ catalog */

/** The craft catalog's format (assets/crafts.json). */
export const CRAFT_CATALOG_VERSION = 1;

/**
 * The game's craft catalog (assets/crafts.json), in the hangar's order: per
 * craft its id, name, price, attachment points (craftRig) and liveries
 * (the fields of assets/liveries.json, plus `parts`: the models of its
 * spinning parts in that livery, in the order of the craft's `parts`).
 * The airliner's liveries are those of liveries.json, unchanged.
 */
export function craftCatalog(origins) {
  const airliner = liveryCatalog().liveries.map((livery) => ({ ...livery, parts: [] }));
  return {
    version: CRAFT_CATALOG_VERSION,
    crafts: CRAFTS.map((craft) => {
      const rig = craftRig(craft, origins);
      return {
        id: craft.id,
        name: craft.name,
        price: craft.price,
        ...(craft.previewYaw ? { preview_yaw: craft.previewYaw } : {}),
        ...rig,
        liveries: craft.liveries
          ? craft.liveries.map((livery) => ({
            id: livery.id,
            name: livery.name,
            tier: livery.tier,
            tier_name: TIERS[livery.tier].name,
            price: TIERS[livery.tier].price,
            model: craftModel(craft, livery),
            colors: { main: livery.colors.main, accent: livery.colors.accent, body: livery.colors.body },
            parts: craft.parts.map((part) => partModel(craft, livery, part)),
          }))
          : airliner,
      };
    }),
  };
}

/** Every livery of every craft, with its craft: [{ craft, livery }] (the airliner's from LIVERIES). */
export function allLiveries() {
  return CRAFTS.flatMap((craft) =>
    craft.liveries ? craft.liveries.map((livery) => ({ craft, livery })) : LIVERIES.map((entry) => ({ craft, livery: { id: entry.id, name: entry.livery.text, tier: entry.tier } })));
}

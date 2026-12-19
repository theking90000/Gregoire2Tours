/**
 * The crafts of the hangar (C33): the airliner and the three new ones
 * (biplane, helicopter, flying wing), each with its liveries and its
 * price; and the other candidates, sketched for the gallery only
 * (SKETCHES). The one source: models.mjs makes their models from it
 * (craftModels) and `just assets` writes the game's craft catalog,
 * assets/crafts.json (craftCatalog). Every craft and livery is invented
 * (no real aircraft, airline, air force or marking).
 *
 * Fair play (decision 2): every craft has the airliner's collision box
 * (PLANE_BOX) and flight; only the look changes. Each one must sit in the
 * airliner's bounds and fill its box (craft-fit.mjs; tested in
 * tests/crafts.test.mjs).
 *
 * Model ids (all on demand, category plane):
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

/** Each new craft's free livery comes with it; the other two are bought at the airliner's tiers (TIERS). */
export const CRAFTS = [
  {
    id: "airliner",
    name: "Avion de ligne",
    price: 0,
    idea: "L'avion d'aujourd'hui, offert : ses huit livrées (C15).",
  },
  {
    id: "biplane",
    name: "Biplan",
    price: 2000, // ≈ 14 typical games (docs/chantiers/C33-appareils.md, « Prix »)
    family: "craft-biplane",
    idea: "Rétro, ailes doubles haubanées, cockpit ouvert, grosse hélice en bois.",
    parts: ["propeller"],
    liveries: [
      { id: "coquelicot", name: "Coquelicot", tier: "free", idea: "Fuselage rouge vif, ailes crème, filets bleu nuit.", colors: { body: "#D7263D", main: "#F3E9D2", accent: "#1B2A41" } },
      { id: "mimosa", name: "Mimosa", tier: "common", idea: "Fuselage jaune soleil, ailes bleu ciel, filets marine.", colors: { body: "#F2B705", main: "#4C8DD6", accent: "#1F2A44" } },
      { id: "vermeil", name: "Vermeil", tier: "rare", idea: "Rare : fuselage doré, ailes noir mat, filets ivoire.", colors: { body: "#C9A23F", main: "#2A2B30", accent: "#F4F1E8" } },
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
      { id: "azur", name: "Azur", tier: "free", idea: "Bleu franc, ceinture blanche, bouts de pales jaunes.", colors: { body: "#2B7BD6", main: "#F4F6F8", accent: "#FFC21A" } },
      { id: "menthe", name: "Menthe", tier: "common", idea: "Vert menthe, ceinture blanche, bouts bleu nuit.", colors: { body: "#2BB39A", main: "#F4F6F8", accent: "#1D3557" } },
      { id: "nocturne", name: "Nocturne", tier: "rare", idea: "Rare : noir, ceinture violette, bouts dorés.", colors: { body: "#23262E", main: "#7B4AE2", accent: "#FFD23F" } },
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
      { id: "aurore", name: "Aurore", tier: "free", idea: "Blanc nacré, bandes indigo, lumières roses.", colors: { body: "#EEF1F5", main: "#3D5AFE", accent: "#FF4FA3" } },
      { id: "lagune", name: "Lagune", tier: "common", idea: "Bleu-vert profond, bandes blanches, lumières vert vif.", colors: { body: "#1F4E5F", main: "#E9EDF2", accent: "#7CFF6B" } },
      { id: "eclipse", name: "Éclipse", tier: "rare", idea: "Rare : noir, bandes or, lumières orangées.", colors: { body: "#17181C", main: "#C9A23F", accent: "#FF9F1C" } },
    ],
  },
];

/** The other candidates (decision 1), sketched in one livery for the gallery; never built for the game. */
export const SKETCHES = [
  { id: "seaplane", name: "Hydravion", family: "craft-sketch", idea: "Aile haute, deux moteurs, deux flotteurs.", params: { kind: "seaplane", body: "#F4F1E8", main: "#2D6A4F", accent: "#E8590C" } },
  { id: "bizjet", name: "Jet d'affaires", family: "craft-sketch", idea: "Fin et luxueux : ailes en flèche, réacteurs à l'arrière, empennage en T.", params: { kind: "bizjet", body: "#F6F6F4", main: "#1E2A44", accent: "#B08D57" } },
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
export const craftModel = (craft, livery) => `plane.${craft.id}.${livery.id}`;

/** The catalog id of a spinning part in a livery: plane.<craft>.<livery>.<part>. */
export const partModel = (craft, livery, part) => `${craftModel(craft, livery)}.${part}`;

/** The family settings of a craft's piece in a livery. */
const piece = (craft, livery, name) => ({ piece: name, ...livery.colors });

/**
 * The models of the new crafts for models.mjs: per livery its body, then
 * its spinning parts (`part: true`, guards of PART_LIMITS in model-list.mjs).
 * All on demand (the game asks for the worn craft and the one looked at).
 */
export function craftModels() {
  return CRAFTS.filter((craft) => craft.family).flatMap((craft) =>
    craft.liveries.flatMap((livery) => [
      { id: craftModel(craft, livery), category: "plane", onDemand: true, biomes: ["*"], family: craft.family, params: piece(craft, livery, "body") },
      ...craft.parts.map((part) => ({
        id: partModel(craft, livery, part), category: "plane", onDemand: true, biomes: ["*"], part: true,
        family: craft.family, params: piece(craft, livery, part),
      })),
    ]));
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
  const built = family.build(piece(craft, livery, "body"));
  const shift = recentreShift(built);
  const rig = family.rig();
  return {
    body: built.translate(shift),
    parts: craft.parts.map((name) => {
      const part = family.build(piece(craft, livery, name));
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
export function craftRig(craft) {
  if (!craft.family) {
    const tip = (s) => mm([s * 22.5, CENTRE[1] - 1.6, -6]);
    const nozzle = (s) => mm([s * 6.8, CENTRE[1] - 3.6, 1.2]);
    return { centre: CENTRE, trails: [tip(1), tip(-1)], explosion: CENTRE, nozzles: [nozzle(1), nozzle(-1)], parts: [] };
  }
  const family = FAMILIES[craft.family];
  const shift = recentreShift(family.build(piece(craft, craft.liveries[0], "body")));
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
export function craftCatalog() {
  const airliner = liveryCatalog().liveries.map((livery) => ({ ...livery, parts: [] }));
  return {
    version: CRAFT_CATALOG_VERSION,
    crafts: CRAFTS.map((craft) => {
      const { centre, trails, explosion, nozzles, parts } = craftRig(craft);
      return {
        id: craft.id,
        name: craft.name,
        price: craft.price,
        centre,
        trails,
        explosion,
        nozzles,
        parts,
        liveries: craft.family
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
    craft.family ? craft.liveries.map((livery) => ({ craft, livery })) : LIVERIES.map((entry) => ({ craft, livery: { id: entry.id, name: entry.livery.text, tier: entry.tier } })));
}

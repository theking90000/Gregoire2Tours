/**
 * The plane's liveries for the shop (C15), chosen by the user (T1). The one
 * source: `just assets` makes one model per livery from it (models.mjs:
 * plane.airliner for Aerolis, plane.airliner.<id> for the others) and the
 * game's livery catalog, assets/liveries.json (catalog.mjs, writeLiveries).
 *
 * Every livery is invented (no real airline, logo or event). Each one is the
 * `livery` argument of buildPlaneMesh (plane-model.mjs): `text` (the name on
 * the fuselage), `color` (main), `accent`, `body` (fuselage, nacelles),
 * `tail` (the fin: the commons paint it in their main colour, decision 2),
 * `monogram` (fin: a single letter is painted in the accent on a metal
 * fin, which must then stand out on the body). The first, "Aerolis", is
 * today's plane: free and worn by default.
 *
 * Prices by tier (decision 4), calibrated on the coins of a typical game
 * (docs/chantiers/C15-boutique.md, « Mesure du gain »): ~140 coins.
 */
import { LIVERY, resolveLivery } from "./plane-model.mjs";

/** Price of each tier, in coins. */
export const TIERS = {
  free: { name: "Offerte", price: 0 },
  common: { name: "Commune", price: 400 }, // ~3 typical games
  fine: { name: "Belle", price: 1200 }, // ~8 typical games
  rare: { name: "Rare", price: 3500 }, // ~25 typical games
};

const METAL = "#C8CCD2"; // the default body: polished metal

/** The airliner liveries, in the shop's order. */
export const LIVERIES = [
  {
    id: "aerolis",
    tier: "free",
    idea: "L'avion d'aujourd'hui : bleu-vert, accent rouge, métal poli.",
    livery: LIVERY,
  },
  {
    id: "pivoine",
    tier: "common",
    idea: "Framboise et indigo sur métal : vive, se détache du ciel pâle.",
    livery: { text: "Pivoine", pattern: "wave", color: "#C2185B", accent: "#3A0CA3", body: METAL, tail: "#C2185B", monogram: "P" },
  },
  {
    id: "altivo",
    tier: "common",
    idea: "Orange franc et bleu nuit : la plus lisible sur le gris des cimes.",
    livery: { text: "Altivo", pattern: "bolts", color: "#E8590C", accent: "#1D3557", body: METAL, tail: "#E8590C", monogram: "AV" },
  },
  {
    id: "sapinia",
    tier: "common",
    idea: "Vert sapin et rouille : calme, montagnarde.",
    livery: { text: "Sapinia", pattern: "peaks", color: "#2D6A4F", accent: "#B5562B", body: METAL, tail: "#2D6A4F", monogram: "S" },
  },
  {
    id: "lavandine",
    tier: "fine",
    idea: "Violet et aubergine sur un fuselage lilas pâle : le fuselage teinté distingue les belles.",
    livery: { text: "Lavandine", pattern: "feather", color: "#5B3FA8", accent: "#2E1A47", body: "#E4DDF2", monogram: "L" },
  },
  {
    id: "cerisaie",
    tier: "fine",
    idea: "Rouge cerise et bleu marine sur un fuselage blanc rosé.",
    livery: { text: "Cerisaie", pattern: "checks", color: "#C1121F", accent: "#1F2A44", body: "#F6ECEE", monogram: "C" },
  },
  {
    id: "obsidia",
    tier: "rare",
    idea: "Rare : fuselage noir mat, lettres or et ivoire.",
    livery: { text: "Obsidia", pattern: "diamond", color: "#D9A62E", accent: "#F4F1E8", body: "#2A2B30", monogram: "O" },
  },
  {
    id: "dorane",
    tier: "rare",
    idea: "Rare : fuselage doré, bordeaux et bleu nuit.",
    livery: { text: "Dorane", pattern: "sunburst", color: "#6D1A36", accent: "#1E2A44", body: "#C9A23F", monogram: "D" },
  },
  {
    id: "zenith",
    tier: "rare",
    idea: "Disques de cuivre sur un fond bleu pétrole.",
    livery: { text: "Zenith", pattern: "orbit", color: "#0D3657", accent: "#E87943", body: "#BEE7DE", monogram: "Z" },
  },
];

/** The price of a livery of LIVERIES, in coins. */
export const priceOf = (entry) => TIERS[entry.tier].price;

/** The catalog id of a livery's model: Aerolis is today's plane.airliner, the others plane.airliner.<id> (models.mjs). */
export const liveryModel = (entry) => (entry.id === LIVERIES[0].id ? "plane.airliner" : `plane.airliner.${entry.id}`);

/** The livery catalog's format (assets/liveries.json; game/progress, liveries.hpp). */
export const LIVERY_CATALOG_VERSION = 1;

/**
 * The game's livery catalog (assets/liveries.json), in the shop's order:
 * per livery its id, the name shown, its tier (id and name), its price, its
 * model's catalog id and the three colours of its card's dots (main,
 * accent, body: sRGB #RRGGBB, the accent resolved as the plane paints it).
 */
export function liveryCatalog() {
  return {
    version: LIVERY_CATALOG_VERSION,
    liveries: LIVERIES.map((entry) => {
      const { colors } = resolveLivery(entry.livery);
      return {
        id: entry.id,
        name: entry.livery.text,
        tier: entry.tier,
        tier_name: TIERS[entry.tier].name,
        price: priceOf(entry),
        model: liveryModel(entry),
        colors: { main: colors.stripe, accent: colors.accent, body: colors.body },
      };
    }),
  };
}

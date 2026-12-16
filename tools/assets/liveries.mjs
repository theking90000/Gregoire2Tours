/**
 * The plane's liveries for the shop (C15). T1: a PROPOSAL, shown on the
 * gallery's board (/livrees.html) for the user to choose names, colours and
 * prices; nothing here reaches the game yet (T3 makes one .glb per livery).
 *
 * Every livery is invented (no real airline, logo or event). Each one is the
 * `livery` argument of buildPlaneMesh (plane-model.mjs): `text` (the name on
 * the fuselage), `color` (main), `accent`, `body` (fuselage, fin, nacelles),
 * `monogram` (fin: a single letter is painted in the accent, which must
 * then stand out on the body). The first, "Aerolis", is today's plane: free and worn by
 * default.
 *
 * Prices by tier (decision 4), calibrated on the coins of a typical game
 * (docs/chantiers/C15-boutique.md, « Mesure du gain »): ~140 coins.
 */
import { LIVERY } from "./plane-model.mjs";

/** Price of each tier, in coins. */
export const TIERS = {
  free: { name: "Offerte", price: 0 },
  common: { name: "Commune", price: 400 }, // ~3 typical games
  fine: { name: "Belle", price: 1200 }, // ~8 typical games
  rare: { name: "Rare", price: 3500 }, // ~25 typical games
};

const METAL = "#C8CCD2"; // the default body: polished metal

/** The eight liveries, in the shop's order. */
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
    livery: { text: "Pivoine", color: "#C2185B", accent: "#3A0CA3", body: METAL, monogram: "P" },
  },
  {
    id: "altivo",
    tier: "common",
    idea: "Orange franc et bleu nuit : la plus lisible sur le gris des cimes.",
    livery: { text: "Altivo", color: "#E8590C", accent: "#1D3557", body: METAL, monogram: "AV" },
  },
  {
    id: "sapinia",
    tier: "common",
    idea: "Vert sapin et rouille : calme, montagnarde.",
    livery: { text: "Sapinia", color: "#2D6A4F", accent: "#B5562B", body: METAL, monogram: "S" },
  },
  {
    id: "lavandine",
    tier: "fine",
    idea: "Violet et aubergine sur un fuselage lilas pâle : le fuselage teinté distingue les belles.",
    livery: { text: "Lavandine", color: "#5B3FA8", accent: "#2E1A47", body: "#E4DDF2", monogram: "L" },
  },
  {
    id: "cerisaie",
    tier: "fine",
    idea: "Rouge cerise et bleu marine sur un fuselage blanc rosé.",
    livery: { text: "Cerisaie", color: "#C1121F", accent: "#1F2A44", body: "#F6ECEE", monogram: "C" },
  },
  {
    id: "obsidia",
    tier: "rare",
    idea: "Rare : fuselage noir mat, lettres or et ivoire.",
    livery: { text: "Obsidia", color: "#D9A62E", accent: "#F4F1E8", body: "#2A2B30", monogram: "O" },
  },
  {
    id: "dorane",
    tier: "rare",
    idea: "Rare : fuselage doré, bordeaux et bleu nuit.",
    livery: { text: "Dorane", color: "#6D1A36", accent: "#1E2A44", body: "#C9A23F", monogram: "D" },
  },
];

/** The price of a livery of LIVERIES, in coins. */
export const priceOf = (entry) => TIERS[entry.tier].price;

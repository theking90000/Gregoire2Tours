// The street, runway and landmarks stream only for their own city. The
// playable buildings and transport equipment have one set of shapes.
import { CIMES } from "./cimes.mjs";
import { collision as runwayCollision } from "./families/cimes-runway.mjs";
import { collision as cableCollision } from "./families/city-catenary.mjs";
import { collision as kioskCollision } from "./families/city-kiosk.mjs";
import { collision as passageCollision } from "./families/city-passage.mjs";

export const cities = ["mons", "bruxelles"];
const scenery = { category: "scenery", tile: true };
const building = { category: "building", biomes: cities, family: "city-block" };
const obstacle = { category: "obstacle", biomes: cities };

function district(biome, family, landmarks, tram) {
  const biomes = [biome];
  return [
    { ...scenery, biomes, id: biome + ".street", family: "city-street", params: { tram } },
    {
      biomes, id: "runway." + biome, category: "building", family: "port-runway",
      params: { tarmac: tram ? "belgium.slate" : "cimes.graphite", trim: tram ? "belgium.copper" : "belgium.brick" },
      collision: runwayCollision(),
    },
    ...landmarks.map((kind) => ({ ...scenery, biomes, id: biome + "." + kind, family, params: { kind } })),
  ];
}

function variants(settings, collision) {
  return settings.map((params, i) => ({ name: "abcd"[i], params, collision: collision(params) }));
}

export const cityModels = [
  ...district("mons", "mons-landmark", ["station", "belfry", "polytech", "houzeau", "houses", "church"], false),
  ...district("bruxelles", "brussels-landmark",
    ["flagey", "pond", "atomium", "grand-place", "houses", "u", "janson", "a"], true),
  {
    ...scenery, biomes: cities, id: "city.district", family: "city-district",
    variants: [{ name: "a" }, { name: "b", params: { phase: 3 } }],
  },
  {
    ...building, id: "city.block",
    variants: [
      { name: "a", params: { height: 110 } },
      { name: "b", params: { height: 137, width: 34.88, depth: 34.88, wall: "belgium.wine" } },
      { name: "c", params: { height: 123, width: 38.9, depth: 32.88, wall: "port.rust" } },
      { name: "d", params: { height: 152, width: 36.9, depth: 36.9, wall: "port.ship" } },
    ],
  },
  {
    ...building, id: "city.terrace", params: { terrace: true, height: CIMES.roof, width: CIMES.roofWidth + 0.8 },
    variants: [
      { name: "a", params: { depth: 60.8 } },
      { name: "b", params: { depth: 90.8, wall: "belgium.stone" } },
      { name: "c", params: { depth: 120.8, wall: "belgium.wine" } },
    ],
  },
  {
    ...obstacle, id: "city.kiosk", family: "city-kiosk",
    variants: variants([{}, { width: 22, depth: 22, paint: "belgium.copper" }], kioskCollision),
  },
  ...[
    { id: "city.roof-kiosk", params: { ground: false, width: 16, depth: 16 } },
    { id: "city.pavilion", params: { ground: false, width: 22.6, depth: 22.4, height: CIMES.waterTankTop, paint: "belgium.copper" } },
  ].map(({ id, params }) => ({ ...obstacle, id, family: "city-kiosk", params, collision: kioskCollision(params) })),
  {
    ...obstacle, id: "city.catenary", family: "city-catenary",
    variants: variants([{ jib: 60 }, { jib: 100 }], cableCollision),
  },
  {
    ...obstacle, id: "city.passage", family: "city-passage",
    variants: variants([{ lanes: 1 }, { lanes: 2 }, { lanes: 3 }], passageCollision),
  },
  {
    ...obstacle, id: "city.board", family: "city-passage", params: { sign: true },
    collision: passageCollision({ sign: true }),
  },
];

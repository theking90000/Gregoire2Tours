/**
 * The game's models: one entry per catalog id. `just assets` builds each
 * model with its builder (see BUILDERS in optimize-models.mjs), then writes
 * assets/models/silhouettes.glb and assets/catalog.json from this list.
 *
 * Fields:
 * - id: the catalog id the game asks for (lowercase words joined by . - _).
 * - category: plane, building, obstacle or scenery.
 * - essential: loaded before the first screen; the others stream in later.
 * - builder: the function of optimize-models.mjs that writes the file.
 * - file: the output, relative to assets/.
 * - size: one target dimension in metres ({ width | height | length }); the
 *   model is scaled uniformly to it and recentred (scale.mjs). Left out for
 *   models built in metres (modeling library): they are only recentred.
 *
 * To be extended by C22 (model workshop): parameters, several variants per
 * id, triangle budgets.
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
    // Trial building of the modeling library (C22), in metres: no size.
    id: "building.mid",
    category: "building",
    essential: true,
    builder: "building-mid",
    file: "models/building-mid-a.glb",
  },
];

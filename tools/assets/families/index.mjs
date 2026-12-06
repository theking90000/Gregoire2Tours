/**
 * The model families of the workshop: one file each, exporting DEFAULTS
 * (every setting, commented) and build(params) → Mesh in metres. A model of
 * models.mjs names its family here.
 */
import * as buildingMid from "./building-mid.mjs";

export const FAMILIES = {
  "building-mid": buildingMid,
};

/**
 * The model families of the workshop: one file each, exporting DEFAULTS
 * (every setting, commented) and build(params) → Mesh in metres. A model of
 * models.mjs names its family here. Shared building parts: parts.mjs.
 */
import * as buildingLow from "./building-low.mjs";
import * as buildingMid from "./building-mid.mjs";
import * as buildingTall from "./building-tall.mjs";
import * as cimesCrane from "./cimes-crane.mjs";
import * as cimesLong from "./cimes-long.mjs";
import * as cimesMast from "./cimes-mast.mjs";
import * as cimesTank from "./cimes-tank.mjs";
import * as cimesTower from "./cimes-tower.mjs";
import * as helicopter from "./helicopter.mjs";
import * as obstacleAntenna from "./obstacle-antenna.mjs";
import * as obstacleBalloon from "./obstacle-balloon.mjs";
import * as obstacleCrane from "./obstacle-crane.mjs";
import * as sceneryTree from "./scenery-tree.mjs";
import * as sceneryWaterTower from "./scenery-water-tower.mjs";

export const FAMILIES = {
  "building-low": buildingLow,
  "building-mid": buildingMid,
  "building-tall": buildingTall,
  "cimes-crane": cimesCrane,
  "cimes-long": cimesLong,
  "cimes-mast": cimesMast,
  "cimes-tank": cimesTank,
  "cimes-tower": cimesTower,
  helicopter,
  "obstacle-crane": obstacleCrane,
  "obstacle-antenna": obstacleAntenna,
  "obstacle-balloon": obstacleBalloon,
  "scenery-tree": sceneryTree,
  "scenery-water-tower": sceneryWaterTower,
};

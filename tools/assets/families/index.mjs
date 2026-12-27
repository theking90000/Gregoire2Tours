/**
 * The model families of the workshop: one file each, exporting DEFAULTS
 * (every setting, commented) and build(params) → Mesh in metres. A model of
 * models.mjs names its family here.
 */
import * as brusselsLandmark from "./brussels-landmark.mjs";
import * as canyonBoom from "./canyon-boom.mjs";
import * as canyonEdge from "./canyon-edge.mjs";
import * as canyonLedge from "./canyon-ledge.mjs";
import * as canyonPillar from "./canyon-pillar.mjs";
import * as canyonRockfall from "./canyon-rockfall.mjs";
import * as canyonSpan from "./canyon-span.mjs";
import * as canyonStrip from "./canyon-strip.mjs";
import * as canyonWall from "./canyon-wall.mjs";
import * as canyonWash from "./canyon-wash.mjs";
import * as cimesCrane from "./cimes-crane.mjs";
import * as cimesHangar from "./cimes-hangar.mjs";
import * as cimesLong from "./cimes-long.mjs";
import * as cimesMast from "./cimes-mast.mjs";
import * as cimesRunway from "./cimes-runway.mjs";
import * as cimesScaffold from "./cimes-scaffold.mjs";
import * as cimesSkybridge from "./cimes-skybridge.mjs";
import * as cimesTank from "./cimes-tank.mjs";
import * as cimesTower from "./cimes-tower.mjs";
import * as cityBlock from "./city-block.mjs";
import * as cityCatenary from "./city-catenary.mjs";
import * as cityDistrict from "./city-district.mjs";
import * as cityKiosk from "./city-kiosk.mjs";
import * as cityPassage from "./city-passage.mjs";
import * as cityStreet from "./city-street.mjs";
import * as cloud from "./cloud.mjs";
import * as coastTower from "./coast-tower.mjs";
import * as coastSpan from "./coast-span.mjs";
import * as coastShore from "./coast-shore.mjs";
import * as coastShelf from "./coast-shelf.mjs";
import * as coastLedge from "./coast-ledge.mjs";
import * as coastGulls from "./coast-gulls.mjs";
import * as coin from "./coin.mjs";
import * as craftBiplane from "./craft-biplane.mjs";
import * as craftFlyingWing from "./craft-flying-wing.mjs";
import * as craftHelicopter from "./craft-helicopter.mjs";
import * as craftBizjet from "./craft-bizjet.mjs";
import * as craftSeaplane from "./craft-seaplane.mjs";
import * as craftAerobatic from "./craft-aerobatic.mjs";
import * as craftCargo from "./craft-cargo.mjs";
import * as craftSketch from "./craft-sketch.mjs";
import * as farmBalloon from "./farm-balloon.mjs";
import * as farmBank from "./farm-bank.mjs";
import * as farmEstate from "./farm-estate.mjs";
import * as farmHills from "./farm-hills.mjs";
import * as farmMeadow from "./farm-meadow.mjs";
import * as farmRotor from "./farm-rotor.mjs";
import * as farmStrip from "./farm-strip.mjs";
import * as farmTurbine from "./farm-turbine.mjs";
import * as farmAerostat from "./farm-aerostat.mjs";
import * as farmBarn from "./farm-barn.mjs";
import * as farmHay from "./farm-hay.mjs";
import * as farmIrrigation from "./farm-irrigation.mjs";
import * as farmLine from "./farm-line.mjs";
import * as farmTower from "./farm-tower.mjs";
import * as fighterJet from "./fighter-jet.mjs";
import * as helicopter from "./helicopter.mjs";
import * as monsLandmark from "./mons-landmark.mjs";
import * as portCargo from "./port-cargo.mjs";
import * as portCity from "./port-city.mjs";
import * as portCrane from "./port-crane.mjs";
import * as portDeck from "./port-deck.mjs";
import * as portFunnel from "./port-funnel.mjs";
import * as portJib from "./port-jib.mjs";
import * as portLoad from "./port-load.mjs";
import * as portQuay from "./port-quay.mjs";
import * as portRunway from "./port-runway.mjs";
import * as portSea from "./port-sea.mjs";
import * as portSeawall from "./port-seawall.mjs";
import * as portSpan from "./port-span.mjs";
import * as portStack from "./port-stack.mjs";
import * as portWarehouse from "./port-warehouse.mjs";
import * as portYard from "./port-yard.mjs";
import * as powerUp from "./power-up.mjs";
import * as powerUpHalo from "./power-up-halo.mjs";

export const FAMILIES = {
  "brussels-landmark": brusselsLandmark,
  "canyon-boom": canyonBoom,
  "canyon-edge": canyonEdge,
  "canyon-ledge": canyonLedge,
  "canyon-pillar": canyonPillar,
  "canyon-rockfall": canyonRockfall,
  "canyon-span": canyonSpan,
  "canyon-strip": canyonStrip,
  "canyon-wall": canyonWall,
  "canyon-wash": canyonWash,
  "cimes-crane": cimesCrane,
  "cimes-hangar": cimesHangar,
  "cimes-long": cimesLong,
  "cimes-mast": cimesMast,
  "cimes-runway": cimesRunway,
  "cimes-scaffold": cimesScaffold,
  "cimes-skybridge": cimesSkybridge,
  "cimes-tank": cimesTank,
  "cimes-tower": cimesTower,
  "city-block": cityBlock,
  "city-catenary": cityCatenary,
  "city-district": cityDistrict,
  "city-kiosk": cityKiosk,
  "city-passage": cityPassage,
  "city-street": cityStreet,
  cloud,
  "coast-tower": coastTower,
  "coast-span": coastSpan,
  "coast-shore": coastShore,
  "coast-shelf": coastShelf,
  "coast-ledge": coastLedge,
  "coast-gulls": coastGulls,
  coin,
  "craft-biplane": craftBiplane,
  "craft-flying-wing": craftFlyingWing,
  "craft-helicopter": craftHelicopter,
  "craft-bizjet": craftBizjet,
  "craft-seaplane": craftSeaplane,
  "craft-aerobatic": craftAerobatic,
  "craft-cargo": craftCargo,
  "craft-sketch": craftSketch,
  "farm-balloon": farmBalloon,
  "farm-bank": farmBank,
  "farm-estate": farmEstate,
  "farm-hills": farmHills,
  "farm-meadow": farmMeadow,
  "farm-rotor": farmRotor,
  "farm-strip": farmStrip,
  "farm-turbine": farmTurbine,
  "farm-aerostat": farmAerostat,
  "farm-barn": farmBarn,
  "farm-hay": farmHay,
  "farm-irrigation": farmIrrigation,
  "farm-line": farmLine,
  "farm-tower": farmTower,
  "fighter-jet": fighterJet,
  helicopter,
  "mons-landmark": monsLandmark,
  "port-cargo": portCargo,
  "port-city": portCity,
  "port-crane": portCrane,
  "port-deck": portDeck,
  "port-funnel": portFunnel,
  "port-jib": portJib,
  "port-load": portLoad,
  "port-quay": portQuay,
  "port-runway": portRunway,
  "port-sea": portSea,
  "port-seawall": portSeawall,
  "port-span": portSpan,
  "port-stack": portStack,
  "port-warehouse": portWarehouse,
  "port-yard": portYard,
  "power-up": powerUp,
  "power-up-halo": powerUpHalo,
};

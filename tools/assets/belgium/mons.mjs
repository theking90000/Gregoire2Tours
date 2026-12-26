import { dragon } from "./mons-dragon.mjs";
import { houzeau } from "./mons-houzeau.mjs";
import { belfry, collegiateChurch, townHall } from "./mons-landmarks.mjs";
import { polytech } from "./mons-polytech.mjs";
import { brewersHouse, chapel, crownHotel, goldenFleece, theatre, yellowCafe } from "./mons-square.mjs";
import { fountain, monkey } from "./mons-statues.mjs";

export const mons = [
  { id: "belfry", name: "Beffroi", build: belfry },
  { id: "polytech", name: "Faculté polytechnique · 9, rue de Houdain", build: polytech },
  { id: "houzeau", name: "Cité Pierre Houzeau de Lehaie · 69, boulevard Dolez", build: houzeau },
  { id: "town-hall", name: "Hôtel de Ville", build: townHall },
  { id: "collegiate-church", name: "Collégiale Sainte-Waudru", build: collegiateChurch },
  { id: "george-chapel", name: "Chapelle Saint-Georges", build: chapel },
  { id: "golden-fleece", name: "Maison de la Toison d’Or", build: goldenFleece },
  { id: "crown-hotel", name: "Ancien hôtel de la Couronne", build: crownHotel },
  { id: "yellow-cafe", name: "Café de la Grand-Place", build: yellowCafe },
  { id: "brewers-house", name: "Maison des Brasseurs", build: brewersHouse },
  { id: "royal-theatre", name: "Théâtre royal", build: theatre },
  { id: "lumecon-dragon", name: "Dragon du Lumeçon", build: dragon },
  { id: "guard-monkey", name: "Singe du Grand Garde", build: monkey },
  { id: "ropieur-fountain", name: "Fontaine du Ropieur", build: fountain },
];

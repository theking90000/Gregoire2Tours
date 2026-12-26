import { flowerCarpet } from "./brussels-carpet.mjs";
import { barrow, planter, streetPlate } from "./brussels-details.mjs";
import { kingsHouse, townHall } from "./brussels-gothic.mjs";
import { bag, dukes, fox, goldenTree, horn, kingOfSpain, star, swan, wheelbarrow, wolf } from "./brussels-guilds.mjs";

export const brussels = [
  { id: "town-hall", name: "Hôtel de Ville", build: townHall },
  { id: "kings-house", name: "Maison du Roi", build: kingsHouse },
  { id: "fox", name: "Le Renard", build: fox },
  { id: "horn", name: "Le Cornet", build: horn },
  { id: "wolf", name: "La Louve", build: wolf },
  { id: "bag", name: "Le Sac", build: bag },
  { id: "wheelbarrow", name: "La Brouette", build: wheelbarrow },
  { id: "king-of-spain", name: "Le Roy d’Espagne", build: kingOfSpain },
  { id: "golden-tree", name: "L’Arbre d’Or", build: goldenTree },
  { id: "swan", name: "Le Cygne", build: swan },
  { id: "star", name: "L’Étoile", build: star },
  { id: "dukes", name: "Maison des Ducs de Brabant", build: dukes },
  { id: "flower-carpet", name: "Tapis de fleurs", build: flowerCarpet },
  { id: "street-plate", name: "Plaque bilingue de la Grand-Place", build: streetPlate },
  { id: "planter", name: "Jardinière et ardoise", build: planter },
  { id: "barrow", name: "Cartouche de La Brouette", build: barrow },
];

import { flagey } from "./ixelles-flagey.mjs";
import { houses } from "./ixelles-houses.mjs";
import { holyCross, school } from "./ixelles-landmarks.mjs";
import { cafe, chipStand, corner, pond } from "./ixelles-square.mjs";

export const ixelles = [
  { id: "flagey", name: "Flagey · Maison de la Radio", build: flagey },
  { id: "holy-cross", name: "Église Sainte-Croix", build: holyCross },
  { id: "school", name: "Écoles des Étangs", build: school },
  ...houses,
  { id: "corner", name: "Angle Géo Bernier", build: corner },
  { id: "cafe", name: "Café de la place Fernand Cocq", build: cafe },
  { id: "chip-stand", name: "Friterie de la place Flagey", build: chipStand },
  { id: "pond", name: "Étangs d’Ixelles · îlot et jet", build: pond },
];

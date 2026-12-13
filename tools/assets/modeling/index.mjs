/**
 * The modeling library (C22): build a model from basic shapes in palette
 * colours, merge it, write it as a .glb. See docs/chantiers/C22-atelier-modeles.md
 * (« Interfaces ») and the families in tools/assets/families/.
 */
export { Mesh, merge, recentredBoxes, toArrays } from "./mesh.mjs";
export { beam, box, cylinder, extrude, lathe, loft, prism, regularPolygon, repeat, tube } from "./shapes.mjs";
export { dodgeArrow } from "./dodge.mjs";
export { PALETTE, hexToLinear, linearColor } from "./palette.mjs";

/**
 * The interface's fonts (C12): the fonts and the characters the
 * game draws. `just font-atlas` turns each font into an SDF atlas,
 * assets/fonts/<id>.png and assets/fonts/<id>.json (see font-atlas.mjs).
 *
 * Every font is under the SIL Open Font License 1.1: its sources are in
 * assets-src/fonts/<id>/, the licence (OFL.txt) beside the font file.
 * Titan One was chosen by the user on 2026-12-12 (C12 T1, among three
 * candidates); its source and licence are kept for the credits.
 */

export const FONTS = [
  {
    id: "titan-one",
    name: "Titan One",
    // Very heavy, round and wide: cartoon display type.
    file: "assets-src/fonts/titan-one/TitanOne-Regular.ttf",
    author: "Rodrigo Fuenzalida",
    source: "https://github.com/google/fonts/tree/main/ofl/titanone",
    license: "OFL-1.1",
  },
];

/**
 * The characters of every atlas: printable ASCII, the French accented
 * letters and ligatures, and a few signs (× of the multiplier, quotes,
 * dashes, ellipsis, euro, degree, middle dot).
 */
export const CHARSET = [
  ...Array.from({ length: 0x7f - 0x20 }, (_, i) => String.fromCodePoint(0x20 + i)),
  ..."àâäçéèêëîïôöùûüÿæœÀÂÄÇÉÈÊËÎÏÔÖÙÛÜŸÆŒ",
  ..."×«»‘’“”–—…€°·",
].join("");

/**
 * How the atlases are made: `size` pixels per em in the atlas, `range` the
 * span of the distance field in atlas pixels (from -range/2 outside the
 * outline to +range/2 inside it: the widest outline plus the shadow's
 * offset must fit in range/2), `supersample` the resolution of the
 * outline's rasterization per atlas pixel, `width` the atlas's width,
 * `minKerning` the smallest kerning kept, in em (a smaller pair moves a
 * glyph by less than a pixel even at 100 px).
 */
export const ATLAS = { size: 48, range: 16, supersample: 8, width: 512, minKerning: 0.01 };

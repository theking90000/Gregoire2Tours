/**
 * SDF font atlases (C12 T1, decision 4): `just font-atlas` (from the
 * repository's root: `bun tools/ui/font-atlas.mjs`) writes, for each font of
 * fonts.mjs, assets/fonts/<id>.png (the distance field, 8-bit grayscale) and
 * assets/fonts/<id>.json (its metrics). Two runs give the same bytes.
 *
 * The JSON (format "g2t-font-atlas", version 1; numbers rounded to 1e-5):
 * - atlas: image file, width, height, `size` (atlas pixels per em),
 *   `distanceRange` (atlas pixels from distance -range/2 to +range/2),
 *   yOrigin "top" (atlasBounds in pixels from the image's top left);
 * - metrics: in em, y up from the baseline: lineHeight, ascender, descender
 *   (negative), capHeight, xHeight;
 * - glyphs, by code point: unicode, advance (em), and for a glyph with ink
 *   planeBounds (em: left, bottom, right, top; the quad to draw around the
 *   pen position, padding included) and atlasBounds (pixels: left, top,
 *   right, bottom): both rectangles are the same, texel for texel;
 * - kerning: pairs adjusted by at least ATLAS.minKerning em (unicode1,
 *   unicode2, advance in em, added to unicode1's advance).
 *
 * A texel's value v is 255 × (0.5 + d / distanceRange), d the signed
 * distance to the outline in atlas pixels (positive inside): the outline is
 * v = 127.5; an outline of w em around it is v = 127.5 - 255 × w × size /
 * distanceRange.
 */
import { mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import opentype from "opentype.js";
import { ATLAS, CHARSET, FONTS } from "./fonts.mjs";
import { glyphSdf } from "./sdf.mjs";
import { encodeGray } from "./png.mjs";

export const REPO = resolve(dirname(fileURLToPath(import.meta.url)), "../..");
export const OUTPUT = join(REPO, "assets/fonts");

const round = (x) => Math.round(x * 1e5) / 1e5 + 0; // + 0: no -0 in the JSON

/** Shelf packing, tallest first: sets atlasX, atlasY of each glyph; returns the atlas height. */
function pack(glyphs, width) {
  const order = [...glyphs].sort((a, b) => b.height - a.height || b.width - a.width || a.unicode - b.unicode);
  let x = 1, y = 1, shelf = 0;
  for (const g of order) {
    if (g.width + 2 > width) throw new Error(`font-atlas: glyph U+${g.unicode.toString(16)} wider than the atlas`);
    if (x + g.width + 1 > width) {
      x = 1;
      y += shelf + 1;
      shelf = 0;
    }
    g.atlasX = x;
    g.atlasY = y;
    x += g.width + 1; // a texel of void between glyphs
    shelf = Math.max(shelf, g.height);
  }
  return Math.ceil((y + shelf + 1) / 4) * 4;
}

/**
 * The atlas of a font (an entry of FONTS): { png, json, pixels, width,
 * height }. `fontBytes`: the font file; `settings`: ATLAS's keys.
 */
export function buildAtlas(entry, fontBytes, charset = CHARSET, settings = ATLAS) {
  const { size, range, supersample, width, minKerning } = settings;
  if (supersample % 2) throw new Error("font-atlas: supersample must be even");
  const font = opentype.parse(fontBytes.buffer.slice(fontBytes.byteOffset, fontBytes.byteOffset + fontBytes.byteLength));
  const em = font.unitsPerEm, scale = size / em;
  const pad = Math.ceil(range / 2) + 1;
  const codepoints = [...new Set([...charset].map((c) => c.codePointAt(0)))].sort((a, b) => a - b);

  const glyphs = codepoints.map((unicode) => {
    const glyph = font.charToGlyph(String.fromCodePoint(unicode));
    if (!glyph || glyph.index === 0) throw new Error(`font-atlas: ${entry.name} has no glyph for U+${unicode.toString(16)}`);
    const commands = glyph.path.commands;
    const g = { unicode, glyph, advance: glyph.advanceWidth / em, commands };
    if (commands.length) {
      const box = glyph.getBoundingBox();
      g.left = Math.floor(box.x1 * scale) - pad;
      g.right = Math.ceil(box.x2 * scale) + pad;
      g.bottom = Math.floor(box.y1 * scale) - pad;
      g.top = Math.ceil(box.y2 * scale) + pad;
      g.width = g.right - g.left;
      g.height = g.top - g.bottom;
    }
    return g;
  });

  const inked = glyphs.filter((g) => g.commands.length);
  const height = pack(inked, width);
  const pixels = new Uint8Array(width * height);
  for (const g of inked) {
    const sdf = glyphSdf(g.commands, { scale, left: g.left, top: g.top, width: g.width, height: g.height, range, supersample });
    for (let row = 0; row < g.height; row++)
      pixels.set(sdf.subarray(row * g.width, (row + 1) * g.width), (g.atlasY + row) * width + g.atlasX);
  }

  // Kerning of the Latin script (some fonts, as Fredoka, keep none in the
  // default script), else opentype.js's default (GPOS DFLT, or kern table).
  const latin = font.tables.gpos ? font.position.getKerningTables("latn") : undefined;
  const kern = latin?.length
    ? (a, b) => font.position.getKerningValue(latin, a.index, b.index)
    : (a, b) => font.getKerningValue(a, b);
  const kerning = [];
  for (const a of glyphs)
    for (const b of glyphs) {
      const value = kern(a.glyph, b.glyph);
      if (Math.abs(value / em) >= minKerning) kerning.push({ unicode1: a.unicode, unicode2: b.unicode, advance: round(value / em) });
    }

  const os2 = font.tables.os2 ?? {};
  const hhea = font.tables.hhea;
  const image = `${entry.id}.png`;
  const data = {
    format: "g2t-font-atlas",
    version: 1,
    font: { id: entry.id, name: entry.name, file: entry.file, author: entry.author, source: entry.source, license: entry.license },
    atlas: { image, type: "sdf", width, height, size, distanceRange: range, yOrigin: "top" },
    metrics: {
      lineHeight: round((hhea.ascender - hhea.descender + hhea.lineGap) / em),
      ascender: round(hhea.ascender / em),
      descender: round(hhea.descender / em),
      capHeight: round((os2.sCapHeight ?? 0) / em),
      xHeight: round((os2.sxHeight ?? 0) / em),
    },
    glyphs: glyphs.map((g) => {
      const out = { unicode: g.unicode, advance: round(g.advance) };
      if (g.commands.length) {
        out.planeBounds = { left: round(g.left / size), bottom: round(g.bottom / size), right: round(g.right / size), top: round(g.top / size) };
        out.atlasBounds = { left: g.atlasX, top: g.atlasY, right: g.atlasX + g.width, bottom: g.atlasY + g.height };
      }
      return out;
    }),
    kerning,
  };
  // One glyph and one kerning pair per line: short, and readable in a diff.
  const list = (items) => `[\n${items.map((item) => `  ${JSON.stringify(item)}`).join(",\n")}\n ]`;
  const json = `{\n${Object.entries(data)
    .map(([key, value]) => ` ${JSON.stringify(key)}: ${Array.isArray(value) ? list(value) : JSON.stringify(value)}`)
    .join(",\n")}\n}\n`;
  return { png: encodeGray(pixels, width, height), json, pixels, width, height };
}

/** Builds every atlas of FONTS into `dir`; returns [{ id, png, json }]. */
export function buildAll(dir = OUTPUT) {
  mkdirSync(dir, { recursive: true });
  return FONTS.map((entry) => {
    const atlas = buildAtlas(entry, readFileSync(join(REPO, entry.file)));
    writeFileSync(join(dir, `${entry.id}.png`), atlas.png);
    writeFileSync(join(dir, `${entry.id}.json`), atlas.json);
    return { id: entry.id, ...atlas };
  });
}

if (import.meta.main) {
  const started = performance.now();
  for (const { id, png, json, width, height } of buildAll())
    console.log(`font-atlas: assets/fonts/${id}.png ${width}×${height} (${(png.length / 1024).toFixed(1)} KiB), ${id}.json (${(json.length / 1024).toFixed(1)} KiB)`);
  console.log(`font-atlas: done in ${((performance.now() - started) / 1000).toFixed(1)} s`);
}

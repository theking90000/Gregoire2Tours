// The SDF font atlases (C12 T1): the same bytes at every generation, the
// committed atlases up to date, and a distance field that says inside and
// outside where the outline is.
import { describe, expect, test } from "bun:test";
import { readFileSync } from "node:fs";
import { join } from "node:path";
import { ATLAS, CHARSET, FONTS } from "../fonts.mjs";
import { OUTPUT, REPO, buildAtlas } from "../font-atlas.mjs";
import { glyphSdf } from "../sdf.mjs";
import { decodeGray, encodeGray } from "../png.mjs";

const fontBytes = (entry) => readFileSync(join(REPO, entry.file));

describe("font atlases", () => {
  const fresh = Object.fromEntries(FONTS.map((entry) => [entry.id, buildAtlas(entry, fontBytes(entry))]));

  test("two generations give the same bytes", () => {
    // In this process; the committed atlases (next test) were made by another one.
    const entry = FONTS.at(-1), digits = "0123456789×,.";
    const [a, b] = [0, 1].map(() => buildAtlas(entry, fontBytes(entry), digits));
    expect(Buffer.compare(Buffer.from(a.png), Buffer.from(b.png))).toBe(0);
    expect(a.json).toBe(b.json);
  });

  test("the committed atlases are up to date (just font-atlas)", () => {
    for (const { id } of FONTS) {
      expect({ id, json: readFileSync(join(OUTPUT, `${id}.json`), "utf8") }).toEqual({ id, json: fresh[id].json });
      const committed = decodeGray(new Uint8Array(readFileSync(join(OUTPUT, `${id}.png`))));
      expect({ id, width: committed.width, height: committed.height }).toEqual({ id, width: fresh[id].width, height: fresh[id].height });
      expect(Buffer.compare(Buffer.from(committed.pixels), Buffer.from(fresh[id].pixels))).toBe(0);
    }
  });

  test("every character has its glyph, quad and atlas rectangle the same size", () => {
    for (const { id } of FONTS) {
      const data = JSON.parse(fresh[id].json);
      expect(data.atlas).toMatchObject({ image: `${id}.png`, size: ATLAS.size, distanceRange: ATLAS.range, yOrigin: "top" });
      const codes = data.glyphs.map((g) => g.unicode);
      expect(codes).toEqual([...new Set([...CHARSET].map((c) => c.codePointAt(0)))].sort((a, b) => a - b));
      for (const g of data.glyphs) {
        expect(g.advance).toBeGreaterThan(0);
        if (g.unicode === 32) {
          expect(g.atlasBounds).toBeUndefined();
          continue;
        }
        const { planeBounds: p, atlasBounds: a } = g;
        expect(Math.round((p.right - p.left) * ATLAS.size)).toBe(a.right - a.left);
        expect(Math.round((p.top - p.bottom) * ATLAS.size)).toBe(a.bottom - a.top);
        expect(a.left).toBeGreaterThanOrEqual(0);
        expect(a.right).toBeLessThanOrEqual(data.atlas.width);
        expect(a.bottom).toBeLessThanOrEqual(data.atlas.height);
      }
      expect(data.metrics.lineHeight).toBeGreaterThan(data.metrics.ascender);
    }
  });

  test("the edges of each glyph rectangle lie outside the outline (padding)", () => {
    for (const { id } of FONTS) {
      const data = JSON.parse(fresh[id].json);
      const { pixels, width } = fresh[id];
      let highest = 0;
      for (const { atlasBounds: a } of data.glyphs.filter((g) => g.atlasBounds)) {
        for (let x = a.left; x < a.right; x++)
          highest = Math.max(highest, pixels[a.top * width + x], pixels[(a.bottom - 1) * width + x]);
        for (let y = a.top; y < a.bottom; y++)
          highest = Math.max(highest, pixels[y * width + a.left], pixels[y * width + a.right - 1]);
      }
      expect({ id, highest }).toEqual({ id, highest: Math.min(highest, 40) });
    }
  });
});

describe("distance field", () => {
  // A 20 × 20 square with a 10 × 10 hole (font units = atlas pixels here).
  const square = [
    { type: "M", x: 0, y: 0 }, { type: "L", x: 20, y: 0 }, { type: "L", x: 20, y: 20 }, { type: "L", x: 0, y: 20 }, { type: "Z" },
    { type: "M", x: 5, y: 5 }, { type: "L", x: 5, y: 15 }, { type: "L", x: 15, y: 15 }, { type: "L", x: 15, y: 5 }, { type: "Z" },
  ];
  const range = 8;
  const sdf = glyphSdf(square, { scale: 1, left: -6, top: 26, width: 32, height: 32, range, supersample: 8 });
  // The pixel whose centre is at (x + 0.5, y + 0.5) in glyph units.
  const at = (x, y) => sdf[(26 - y - 1) * 32 + (x + 6)];
  const distance = (x, y) => (at(x, y) / 255 - 0.5) * range;

  test("inside is above the middle value, outside and the hole below", () => {
    expect(at(2, 10)).toBeGreaterThan(128); // in the ring
    expect(at(-3, 10)).toBeLessThan(127); // outside
    expect(at(10, 10)).toBeLessThan(127); // in the hole
  });

  test("the value tells the distance to the outline in atlas pixels", () => {
    expect(Math.abs(distance(2, 10) - 2.5)).toBeLessThan(0.1); // 2.5 from the outer edge, 2.5 from the hole
    expect(Math.abs(distance(-2, 10) + 1.5)).toBeLessThan(0.1);
    expect(Math.abs(distance(-6, 10) + 4)).toBeLessThan(0.1); // clamped at -range/2
  });

  test("overlapping contours fill as one shape (non-zero winding)", () => {
    const two = [
      { type: "M", x: 0, y: 0 }, { type: "L", x: 12, y: 0 }, { type: "L", x: 12, y: 10 }, { type: "L", x: 0, y: 10 }, { type: "Z" },
      { type: "M", x: 8, y: 0 }, { type: "L", x: 20, y: 0 }, { type: "L", x: 20, y: 10 }, { type: "L", x: 8, y: 10 }, { type: "Z" },
    ];
    const field = glyphSdf(two, { scale: 1, left: -2, top: 12, width: 24, height: 14, range, supersample: 8 });
    // At x = 10 (inside both), 5 from the top and bottom edges: no edge inside the overlap.
    expect((field[(12 - 5 - 1) * 24 + 12] / 255 - 0.5) * range).toBeGreaterThan(3.9);
  });
});

test("the PNG decodes to its pixels", () => {
  const pixels = new Uint8Array(37 * 11).map((_, i) => (i * 7) % 256);
  const decoded = decodeGray(encodeGray(pixels, 37, 11));
  expect([decoded.width, decoded.height]).toEqual([37, 11]);
  expect(Buffer.compare(Buffer.from(decoded.pixels), Buffer.from(pixels))).toBe(0);
});

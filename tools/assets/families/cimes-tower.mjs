/**
 * cimes-tower — an invented skyscraper of the world of peaks (C07, decision
 * 14), with no base: it rises from the height fog (its y = 0 is the cut,
 * CIMES.cut metres under the flight floor) to `top` metres above the floor.
 * One family for three roles, by its top (decision 4): a decor tower far
 * under the floor, a skyline tower beside the grid, an obstacle tower
 * filling a lane.
 *
 * Tiers that step back as they rise, window bands and corner fins only
 * where they are seen (from CIMES.detailFrom up), a crown.
 *
 * Metres, base centred at the origin.
 */
import { box, cylinder, merge, repeat } from "../modeling/index.mjs";
import { CIMES, fromFloor } from "../cimes.mjs";

export const DEFAULTS = {
  top: 160, // metres above the flight floor (negative: under it, a decor tower)
  width: 36, // x, of the lowest tier
  depth: 36, // z
  // Setbacks: where each tier above the first starts (share of the visible
  // height, from the detail line to the top) and how much narrower it is on
  // each side.
  setbacks: [0.55, 0.8],
  inset: 3,
  bandEvery: 7, // metres between window bands (two floors)
  bandShare: 0.5, // share of a band step that is glass
  fins: 2, // inner fins on each face, besides the corner ones
  crown: "spire", // flat | spire | stepped | slant
  facade: "cimes.slate",
  glazing: "cimes.glass",
  trim: "cimes.trim",
};

const BAND_OUT = 0.06;
const FIN = 0.9;

/** Window bands and fins on a w × d block from y0 to y1, open at the top. */
function block(p, w, d, y0, y1, detailFrom) {
  const parts = [box({ size: [w, y1 - y0, d], at: [0, y0, 0], color: p.facade, top: false })];
  const from = Math.max(y0, detailFrom);
  if (y1 - from > p.bandEvery) {
    const n = Math.floor((y1 - from) / p.bandEvery);
    const band = p.bandEvery * p.bandShare;
    parts.push(repeat(n, (i) => box({
      size: [w + 2 * BAND_OUT, band, d + 2 * BAND_OUT],
      at: [0, y1 - (i + 1) * p.bandEvery + (p.bandEvery - band) / 2, 0],
      color: p.glazing, top: false,
    })));
    const h = y1 - from;
    for (const sx of [-1, 1])
      for (const sz of [-1, 1])
        parts.push(box({ size: [FIN, h, FIN], at: [(sx * w) / 2, from, (sz * d) / 2], color: p.trim, top: false }));
    for (let k = 1; k <= p.fins; k++) {
      const u = -0.5 + k / (p.fins + 1);
      for (const s of [-1, 1]) {
        parts.push(box({ size: [0.5, h, 0.6], at: [u * w, from, (s * d) / 2], color: p.facade, top: false }));
        parts.push(box({ size: [0.6, h, 0.5], at: [(s * w) / 2, from, u * d], color: p.facade, top: false }));
      }
    }
  }
  return merge(parts);
}

function crown(p, w, d, y) {
  const ledge = box({ size: [w + 1, 1.2, d + 1], at: [0, y, 0], color: p.trim, top: "roof", bottom: p.trim });
  const roof = y + 1.2;
  switch (p.crown) {
    case "flat":
      return merge(ledge, box({ size: [w * 0.4, 4, d * 0.4], at: [0, roof, 0], color: p.trim, top: "roof" }));
    case "spire":
      return merge(
        ledge,
        box({ size: [w * 0.55, 6, d * 0.55], at: [0, roof, 0], color: p.facade, top: "roof" }),
        cylinder({ radius: w * 0.12, radiusTop: 0.3, height: w * 1.1, sides: 4, at: [0, roof + 6, 0], color: p.trim }),
        box({ size: [0.7, 0.7, 0.7], at: [0, roof + 6 + w * 1.1, 0], color: "beacon" }),
      );
    case "stepped":
      return merge(ledge, repeat(3, (i) => box({
        size: [w * (0.8 - 0.22 * i), 5, d * (0.8 - 0.22 * i)], at: [0, roof + 5 * i, 0], color: i % 2 ? p.trim : p.facade, top: "roof",
      })));
    case "slant":
      // A sloped glass top: a wedge rising towards the back.
      return merge(ledge, box({ size: [w, 10, d], at: [0, roof, 0], topScale: 0.35, color: p.glazing, top: p.trim }));
    default:
      throw new Error(`crown must be flat, spire, stepped or slant, got "${p.crown}"`);
  }
}

/** The tower for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  const p = { ...DEFAULTS, ...params };
  const height = fromFloor(p.top);
  if (!(height > 20)) throw new Error(`top ${p.top} m is too low: the tower would be ${height} m tall from the cut`);
  // Details from the line under the floor, or the top few tens of metres of a lower tower.
  const detailFrom = Math.max(0, Math.min(fromFloor(CIMES.detailFrom), height - CIMES.detailDepth));
  const visible = height - detailFrom;
  const starts = [0, ...p.setbacks.map((t) => detailFrom + t * visible), height];
  const parts = [];
  let w = p.width, d = p.depth;
  for (let i = 0; i + 1 < starts.length; i++) {
    if (i > 0) {
      parts.push(box({ size: [w + 0.8, 0.8, d + 0.8], at: [0, starts[i], 0], color: p.trim, top: "roof", bottom: p.trim }));
      w -= 2 * p.inset;
      d -= 2 * p.inset;
      if (!(w > 6 && d > 6)) throw new Error(`tier ${i + 1} would be ${w.toFixed(1)} × ${d.toFixed(1)} m: fewer setbacks or a smaller inset`);
    }
    parts.push(block(p, w, d, starts[i] + (i > 0 ? 0.8 : 0), starts[i + 1], detailFrom));
  }
  parts.push(crown(p, w, d, height));
  return merge(parts);
}

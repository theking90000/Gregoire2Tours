/**
 * The game's colour palette (C22, decision 4: pastel). Models name a colour
 * by its role ("facade", "glazing", "obstacle"…), never by a hex value, so
 * the whole world can be retuned here.
 *
 * Pastel scenery, saturated obstacles: what the player must avoid stands out
 * from what is only decor. Shown as a swatch board in the gallery
 * (`just gallery`).
 *
 * Values are sRGB hex, as picked by eye; vertex colours are written in linear
 * RGB (glTF), see linearColor().
 */

/** Role → { hex, group, note }. Groups only order the gallery's swatch board. */
export const PALETTE = {
  // Building walls: soft tints, one per building so that a street reads varied.
  facade: { hex: "#EBDCC8", group: "buildings", note: "default wall, warm sand" },
  "facade.blue": { hex: "#C8DAEA", group: "buildings", note: "wall, powder blue" },
  "facade.rose": { hex: "#EDCBC5", group: "buildings", note: "wall, dusty rose" },
  "facade.mint": { hex: "#CDE6D4", group: "buildings", note: "wall, mint" },
  "facade.lilac": { hex: "#DCD3EC", group: "buildings", note: "wall, lilac" },
  glazing: { hex: "#86A9CB", group: "buildings", note: "window bands" },
  "glazing.dark": { hex: "#5F7E9F", group: "buildings", note: "shop fronts, lobbies, dark glass" },
  trim: { hex: "#F8F4EC", group: "buildings", note: "cornices, ledges, frames, parapets" },
  roof: { hex: "#A4A3AE", group: "buildings", note: "roof slabs" },
  rooftop: { hex: "#C2BDB4", group: "buildings", note: "stair houses, machine rooms" },
  metal: { hex: "#8E959F", group: "buildings", note: "tanks, masts, railings, air conditioners" },

  // The world of peaks (C07, decision 14): grey towers, colour only for what
  // matters (the roofs one rides on, the obstacles).
  "cimes.concrete": { hex: "#B4B8BD", group: "buildings", note: "peaks: light concrete walls" },
  "cimes.slate": { hex: "#7E848C", group: "buildings", note: "peaks: slate walls" },
  "cimes.graphite": { hex: "#5C626B", group: "buildings", note: "peaks: dark walls of the obstacle towers" },
  "cimes.glass": { hex: "#8D9BAA", group: "buildings", note: "peaks: grey-blue glass bands" },
  "cimes.darkglass": { hex: "#4E5967", group: "buildings", note: "peaks: dark glass" },
  "cimes.trim": { hex: "#D3D6D9", group: "buildings", note: "peaks: crowns, frames, ledges" },
  "cimes.ride": { hex: "#E9DCC3", group: "buildings", note: "peaks: a roof the plane rides on, warm and light" },
  "cimes.marking": { hex: "#F0A847", group: "buildings", note: "peaks: amber edges and chevrons of a ridden roof" },

  // Obstacles: vivid, they must pop out of the pastel scenery.
  obstacle: { hex: "#F0694B", group: "obstacles", note: "main obstacle colour, coral red" },
  "obstacle.yellow": { hex: "#F7C548", group: "obstacles", note: "signals, signs" },
  // C16 T6: the peaks' cranes, scaffolds, bridges and helicopters, deeper than
  // obstacle.yellow, which was lost in the golden ambiance's peach mist.
  "obstacle.amber": { hex: "#F5B21E", group: "obstacles", note: "peaks: cranes, scaffolds, bridges, helicopters" },
  "obstacle.white": { hex: "#FFFFFF", group: "obstacles", note: "stripes of masts and balloons" },
  beacon: { hex: "#FF3B3B", group: "obstacles", note: "warning lights" },
  // C08 T3: the building site's scaffolds.
  "scaffold.net": { hex: "#FF8A1E", group: "obstacles", note: "scaffolds: orange safety nets" },
  "scaffold.plank": { hex: "#D9A35E", group: "obstacles", note: "scaffolds: wooden decks" },
  // C08, decision 11: the arrow an obstacle shows the dodge with (down: duck,
  // up: jump), the same everywhere, in relief on the model (modeling/dodge.mjs).
  dodge: { hex: "#3FF0FF", group: "obstacles", note: "dodge arrows: duck under, jump over" },

  // C10 T1: the fighter jets that chase the plane after a bump: steel grey
  // with soft amber tips, sober like the rest of the game, apart from the
  // plane's polished metal (livery chosen by the user on 2026-12-11).
  // Invented: no real air force's colours or markings.
  chaser: { hex: "#5C6672", group: "planes", note: "fighter jet: steel grey skin" },
  "chaser.dark": { hex: "#2E343B", group: "planes", note: "fighter jet: intake mouths, nozzles" },
  "chaser.canopy": { hex: "#9FC6E0", group: "planes", note: "fighter jet: light tinted canopy" },
  "chaser.amber": { hex: "#E8B54D", group: "planes", note: "fighter jet: soft amber fin and wing tips" },

  // C11 T1: the coins along the run, cartoon gold (asked by the user on
  // 2026-12-12): a strong warm contrast, bright yellow rim and emblem over a
  // deep orange bowl, that reads in every ambiance and stands out from the
  // cranes' amber and the grey towers.
  coin: { hex: "#F2A51C", group: "pickups", note: "coin: the raised central disc, deep gold, under the star" },
  "coin.rim": { hex: "#FFDC2E", group: "pickups", note: "coin: the thick rim and its bevel, bright yellow" },
  "coin.bowl": { hex: "#E8801C", group: "pickups", note: "coin: the bowl's lower facets, orange" },
  "coin.bowlshade": { hex: "#C85A12", group: "pickups", note: "coin: the bowl's upper facets, under the rim, deep orange" },
  "coin.emblem": { hex: "#FFF6A8", group: "pickups", note: "coin: the star's light pans, almost white yellow" },
  "coin.emblemshade": { hex: "#FFC62E", group: "pickups", note: "coin: the star's shaded pans, deep gold" },
  "coin.edge": { hex: "#EE9A1E", group: "pickups", note: "coin: the edge, orange gold" },
  "coin.notch": { hex: "#CC7414", group: "pickups", note: "coin: the edge's notches, one facet in two" },

  // C25 T1: the power-ups, one strong colour each (decision 5: the colour
  // says the power-up before its shape), apart from the coins' gold, the
  // obstacles' coral and amber and the dodge arrows' cyan. A face colour,
  // a deeper side colour, and a light / shaded pair for facets.
  "afterburner": { hex: "#FF7417", group: "pickups", note: "afterburner: the nozzle, orange" },
  "afterburner.dark": { hex: "#C2450C", group: "pickups", note: "afterburner: the nozzle's stripes and lip, burnt orange" },
  "afterburner.flame": { hex: "#FF9A1F", group: "pickups", note: "afterburner: the flame's lit bands, bright orange" },
  "afterburner.core": { hex: "#FFE04A", group: "pickups", note: "afterburner: the flame's shock diamonds, yellow" },
  "magnet": { hex: "#EE2A3C", group: "pickups", note: "magnet: the U's faces, red" },
  "magnet.side": { hex: "#A8142A", group: "pickups", note: "magnet: the U's sides, deep red" },
  "magnet.pole": { hex: "#F6F7F9", group: "pickups", note: "magnet: the poles' faces, white" },
  "magnet.poleside": { hex: "#BCC4CE", group: "pickups", note: "magnet: the poles' sides, light grey" },
  "double": { hex: "#9A4DFF", group: "pickups", note: "score ×2: the 2's faces, violet" },
  "double.side": { hex: "#5F22C2", group: "pickups", note: "score ×2: the sides, deep violet" },
  "double.mark": { hex: "#FFFFFF", group: "pickups", note: "score ×2: the ×, white" },
  "superjump": { hex: "#2FCB45", group: "pickups", note: "super jump: the arrow's shaft and fins, green" },
  "superjump.head": { hex: "#A6FF4D", group: "pickups", note: "super jump: the arrow's head, light green" },
  "superjump.side": { hex: "#1A8A33", group: "pickups", note: "super jump: the blades' sides, deep green" },
  "shield": { hex: "#2766E0", group: "pickups", note: "shield: the rim's faces, blue" },
  "shield.side": { hex: "#17409E", group: "pickups", note: "shield: the sides, deep blue" },
  "shield.light": { hex: "#8CCBFF", group: "pickups", note: "shield: the dome's lit facets, sky blue" },
  "shield.shade": { hex: "#4C96F5", group: "pickups", note: "shield: the dome's shaded facets, mid blue" },
  "halo": { hex: "#FFFFFF", group: "pickups", note: "power-ups: the ring's outer half and sparkles, white" },
  "halo.shade": { hex: "#BEE9FF", group: "pickups", note: "power-ups: the ring's inner half, ice blue" },

  // Scenery.
  foliage: { hex: "#A3D18F", group: "scenery", note: "trees, hedges" },
  "foliage.dark": { hex: "#7DB98A", group: "scenery", note: "conifers, shaded foliage" },
  trunk: { hex: "#A8835F", group: "scenery", note: "trunks, wood" },
  water: { hex: "#94D3E3", group: "scenery", note: "water, pools" },
  ground: { hex: "#DCD5C6", group: "scenery", note: "pavement, plinths" },
  // C16 T3: the sky's low-poly clouds; the light of the ambiance tints them.
  cloud: { hex: "#F7F8FA", group: "scenery", note: "clouds: the sunlit puffs" },
  "cloud.shade": { hex: "#D5DCE6", group: "scenery", note: "clouds: flat bases, lower bands" },
};

const srgbToLinear = (c) => (c <= 0.04045 ? c / 12.92 : Math.pow((c + 0.055) / 1.055, 2.4));

/** sRGB hex ("#RRGGBB") → linear RGB in [0, 1]. */
export function hexToLinear(hex) {
  if (!/^#[0-9a-fA-F]{6}$/.test(hex)) throw new Error(`"${hex}" is not a #RRGGBB colour`);
  return [1, 3, 5].map((i) => srgbToLinear(parseInt(hex.slice(i, i + 2), 16) / 255));
}

/** Linear RGB of a palette role. Unknown roles are an error listing the known ones. */
export function linearColor(role) {
  const entry = PALETTE[role];
  if (!entry)
    throw new Error(`unknown palette colour "${role}" (known: ${Object.keys(PALETTE).join(", ")})`);
  return hexToLinear(entry.hex);
}

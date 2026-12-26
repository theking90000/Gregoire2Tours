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

  // Mons, Brussels and Ixelles. Keep the same masonry on each side of a street.
  "city.asphalt": { hex: "#959EA8", group: "scenery", note: "tram boulevard" },
  "city.sandstone": { hex: "#B7A593", group: "scenery", note: "warm paving stones" },
  "city.lawn": { hex: "#A6BF79", group: "scenery", note: "parkland" },
  "belgium.brick": { hex: "#B05D47", group: "buildings", note: "fired brick" },
  "belgium.wine": { hex: "#803F38", group: "buildings", note: "dark brick" },
  "belgium.slate": { hex: "#424E62", group: "buildings", note: "slate roofs" },
  "belgium.zinc": { hex: "#748496", group: "buildings", note: "zinc flashing" },
  "belgium.cream": { hex: "#F3E4C7", group: "buildings", note: "light stone and plaster" },
  "belgium.stone": { hex: "#C2AD92", group: "buildings", note: "weathered sandstone" },
  "belgium.limestone": { hex: "#A1A6AD", group: "buildings", note: "blue limestone" },
  "belgium.gold": { hex: "#E4AC46", group: "buildings", note: "gilding" },
  "belgium.copper": { hex: "#579589", group: "buildings", note: "verdigris" },
  "belgium.patina": { hex: "#94AE9D", group: "buildings", note: "Janson wall cladding" },
  "belgium.iron": { hex: "#2C3845", group: "buildings", note: "wrought iron" },
  "belgium.glass": { hex: "#487189", group: "buildings", note: "reflected sky" },
  "belgium.wood": { hex: "#654031", group: "buildings", note: "oak doors" },
  "belgium.ivy": { hex: "#426343", group: "buildings", note: "Virginia creeper" },
  "belgium.leaves": { hex: "#5C7B42", group: "buildings", note: "young vine shoots" },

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
  // C15 T2b: the shop's hangar, a warm shade inside the open door.
  "hangar.inside": { hex: "#6F655C", group: "buildings", note: "hangar: inner walls and ceiling, a warm shade" },
  "hangar.floor": { hex: "#A39A8E", group: "buildings", note: "hangar: the floor inside, warm concrete" },
  "hangar.lamp": { hex: "#FFE3A6", group: "buildings", note: "hangar: ceiling lamps, warm light" },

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

  // C25 T1: the power-ups, toy-like and glossy (style asked by the user on
  // 2026-12-13): one strong colour each, apart from the coins' gold, the
  // obstacles' coral and amber and the dodge arrows' cyan (decision 5: the
  // colour says the power-up before its shape). Each material has three
  // tones, given to a face by where it points (power-up.mjs, shade()): the
  // light one on top, the base one towards the camera, the deeper, warmer
  // one on the sides and underneath; `gloss` paints the highlights.
  afterburner: { hex: "#FF7A1A", group: "pickups", note: "afterburner: the nozzle's body, orange" },
  "afterburner.light": { hex: "#FFB14D", group: "pickups", note: "afterburner: the body's top" },
  "afterburner.dark": { hex: "#CF4510", group: "pickups", note: "afterburner: the body's sides and underside" },
  chrome: { hex: "#C5D0DC", group: "pickups", note: "power-ups: metal bands, magnet poles, spring base" },
  "chrome.light": { hex: "#EEF3F8", group: "pickups", note: "power-ups: the metal's top" },
  "chrome.dark": { hex: "#7F8C9C", group: "pickups", note: "power-ups: the metal's sides and underside" },
  flame: { hex: "#FFF07A", group: "pickups", note: "afterburner: the flame's core, light yellow" },
  "flame.light": { hex: "#FFF29A", group: "pickups", note: "afterburner: the flame's top" },
  "flame.dark": { hex: "#FFC22E", group: "pickups", note: "afterburner: the flame's sides and underside, warm yellow" },
  blaze: { hex: "#FF9A1E", group: "pickups", note: "afterburner: the flame's middle layer, orange" },
  "blaze.light": { hex: "#FFB347", group: "pickups", note: "afterburner: the tip's top" },
  "blaze.dark": { hex: "#E54E18", group: "pickups", note: "afterburner: the tip's underside, red orange" },
  ember: { hex: "#F2481B", group: "pickups", note: "afterburner: the flame's outer layer, red orange" },
  "ember.light": { hex: "#FF7A3A", group: "pickups", note: "afterburner: the outer layer's top" },
  "ember.dark": { hex: "#C2300F", group: "pickups", note: "afterburner: the outer layer's underside" },
  intake: { hex: "#3A3F4A", group: "pickups", note: "afterburner: the round intake on top, dark" },
  "intake.light": { hex: "#4E5563", group: "pickups", note: "afterburner: the intake's disc" },
  "intake.dark": { hex: "#262A31", group: "pickups", note: "afterburner: the intake's inner wall" },
  magnet: { hex: "#F0263A", group: "pickups", note: "magnet: the horseshoe, red" },
  "magnet.light": { hex: "#FF6B6E", group: "pickups", note: "magnet: the horseshoe's top" },
  "magnet.dark": { hex: "#A30E28", group: "pickups", note: "magnet: the horseshoe's sides and underside" },
  double: { hex: "#8C3BF0", group: "pickups", note: "score ×2: the badge, violet" },
  "double.light": { hex: "#B87DFF", group: "pickups", note: "score ×2: the badge's top" },
  "double.dark": { hex: "#5718AE", group: "pickups", note: "score ×2: the badge's sides and underside" },
  glyph: { hex: "#FFFBEA", group: "pickups", note: "score ×2: the ×2 in relief, cream white" },
  "glyph.light": { hex: "#FFFFFF", group: "pickups", note: "score ×2: the ×2's top" },
  "glyph.dark": { hex: "#CDB6F0", group: "pickups", note: "score ×2: the ×2's sides, lilac" },
  superjump: { hex: "#2FCC4A", group: "pickups", note: "super jump: the arrow, green" },
  "superjump.light": { hex: "#8EF56B", group: "pickups", note: "super jump: the arrow's top" },
  "superjump.dark": { hex: "#178A35", group: "pickups", note: "super jump: the arrow's sides and underside" },
  spring: { hex: "#A8E02C", group: "pickups", note: "super jump: the spring, lime" },
  "spring.light": { hex: "#DDFF6E", group: "pickups", note: "super jump: the spring's top" },
  "spring.dark": { hex: "#5E9A16", group: "pickups", note: "super jump: the spring's underside" },
  shield: { hex: "#2C74F0", group: "pickups", note: "shield: the domed field, blue" },
  "shield.light": { hex: "#71B2FF", group: "pickups", note: "shield: the field's top" },
  "shield.dark": { hex: "#1844AA", group: "pickups", note: "shield: the field's sides and underside" },
  rim: { hex: "#D8ECFF", group: "pickups", note: "shield: the thick light border" },
  "rim.light": { hex: "#FFFFFF", group: "pickups", note: "shield: the border's top" },
  "rim.dark": { hex: "#8FAED6", group: "pickups", note: "shield: the border's sides and underside" },
  gloss: { hex: "#FFFFFF", group: "pickups", note: "power-ups: painted highlights on the shiny parts" },
  "halo": { hex: "#FFFFFF", group: "pickups", note: "power-ups: the ring's outer half and sparkles, white" },
  "halo.shade": { hex: "#BEE9FF", group: "pickups", note: "power-ups: the ring's inner half, ice blue" },

  // The canyon (C40). The terraces shade into cooler mauves behind the orange crests.
  "canyon.dust": { hex: "#E9AD77", group: "scenery", note: "fine dust in the river bed" },
  "canyon.sand": { hex: "#E6A371", group: "scenery", note: "dry sand" },
  "canyon.silt": { hex: "#D89366", group: "scenery", note: "lane seams in the sand" },
  "canyon.dirt": { hex: "#B7704D", group: "scenery", note: "compacted runway" },
  "canyon.bank": { hex: "#E49967", group: "scenery", note: "gravel bars" },
  "canyon.clay": { hex: "#B45052", group: "scenery", note: "eroded clay under the rock" },
  "canyon.rust": { hex: "#C95A4F", group: "scenery", note: "weathered sandstone" },
  "canyon.sienna": { hex: "#D96A54", group: "scenery", note: "cliff faces" },
  "canyon.red": { hex: "#EC7651", group: "scenery", note: "iron-rich strata" },
  "canyon.ochre": { hex: "#FC9F57", group: "scenery", note: "cap rock" },
  "canyon.mauve": { hex: "#AE6379", group: "scenery", note: "cool terraces" },
  "canyon.haze": { hex: "#946988", group: "scenery", note: "distant cliffs" },
  "canyon.blush": { hex: "#D58A78", group: "scenery", note: "outer shelves" },

  "canyon.basalt": { hex: "#522332", group: "obstacles", note: "fractured faces behind the arrows" },
  "canyon.flint": { hex: "#853029", group: "obstacles", note: "undercuts in the pillars and arches" },
  "canyon.copper": { hex: "#C83C26", group: "obstacles", note: "canyon obstacle bases" },
  "canyon.vermilion": { hex: "#FE572A", group: "obstacles", note: "red arch spans and rockfalls" },
  "canyon.sun": { hex: "#FF9A37", group: "obstacles", note: "bright bands across the pinnacles" },
  "canyon.timber": { hex: "#B46D3D", group: "obstacles", note: "bridge planks" },
  "canyon.bark": { hex: "#583031", group: "obstacles", note: "timber posts and hangers" },
  "canyon.rope": { hex: "#FFD377", group: "obstacles", note: "rope handrails and bindings" },

  // The countryside (C39). Low contrast around the flight strip.
  "farm.mown": { hex: "#A6C350", group: "scenery", note: "grass cut towards the runway" },
  "farm.grass": { hex: "#97B84A", group: "scenery", note: "grass cut away from the runway" },
  "farm.pasture": { hex: "#87AE4B", group: "scenery", note: "roadside grazing" },
  "farm.wheat": { hex: "#F5C254", group: "scenery", note: "ripe wheat" },
  "farm.straw": { hex: "#FAD777", group: "scenery", note: "stubble and straw" },
  "farm.lime": { hex: "#C0CE5D", group: "scenery", note: "new shoots" },
  "farm.clover": { hex: "#8FBD65", group: "scenery", note: "green fields" },
  "farm.track": { hex: "#D8B681", group: "scenery", note: "dirt track" },
  "farm.earth": { hex: "#996648", group: "scenery", note: "soil" },
  "farm.wood": { hex: "#774634", group: "scenery", note: "fence posts" },
  "farm.rail": { hex: "#AB6542", group: "scenery", note: "timber rails" },
  "farm.hedge": { hex: "#568741", group: "scenery", note: "hedgerow" },
  "farm.leaves": { hex: "#6A9E31", group: "scenery", note: "orchards" },
  "farm.fir": { hex: "#467F69", group: "scenery", note: "woodland" },
  "farm.blue": { hex: "#558898", group: "scenery", note: "windward hills" },
  "farm.haze": { hex: "#6C9EB0", group: "scenery", note: "blue ridges" },
  "farm.tile": { hex: "#C4543B", group: "scenery", note: "terra cotta" },
  "farm.barn": { hex: "#BA4133", group: "scenery", note: "painted gables" },
  "farm.door": { hex: "#79312A", group: "scenery", note: "barn doors" },
  "farm.window": { hex: "#435063", group: "scenery", note: "windows and slate" },
  "farm.signal": { hex: "#E54619", group: "obstacles", note: "cable markers and warning bands" },
  "farm.wire": { hex: "#343441", group: "obstacles", note: "distribution lines" },

  // The waterfront (C38). Soft edges for the scenery, deeper enamel for the playable loads.
  "port.concrete": { hex: "#BCB3AF", group: "scenery", note: "quay: warm concrete" },
  "port.slab": { hex: "#B7AEAC", group: "scenery", note: "quay: alternate slab" },
  "port.joint": { hex: "#817E82", group: "scenery", note: "quay: lane expansion joints" },
  "port.edge": { hex: "#E6DFD2", group: "scenery", note: "quay: coping stone" },
  "coast.sea": { hex: "#19B6BF", group: "scenery", note: "coast: sea" },
  "coast.swell": { hex: "#27BDC6", group: "scenery", note: "coast: swell" },
  "coast.trough": { hex: "#14AFB9", group: "scenery", note: "coast: trough" },
  "coast.glint": { hex: "#78DED9", group: "scenery", note: "coast: glint" },
  "coast.grass": { hex: "#91BD54", group: "scenery", note: "coast: grass" },
  "coast.tree": { hex: "#589345", group: "scenery", note: "coast: tree" },
  "coast.chalk": { hex: "#EADFC9", group: "scenery", note: "coast: chalk" },
  "coast.slate": { hex: "#857E7D", group: "scenery", note: "coast: slate" },
  "coast.sand": { hex: "#FFD78D", group: "scenery", note: "coast: sand" },
  "coast.red": { hex: "#DC4230", group: "scenery", note: "coast: red" },

  "port.sea": { hex: "#478EB5", group: "scenery", note: "sea: open water" },
  "port.swell": { hex: "#5097B9", group: "scenery", note: "sea: light facets" },
  "port.trough": { hex: "#4087AF", group: "scenery", note: "sea: deep facets" },
  "port.glint": { hex: "#76B5CC", group: "scenery", note: "sea: wavelets" },
  "port.foam": { hex: "#B2DADB", group: "scenery", note: "sea: disturbed water" },
  "port.ship": { hex: "#B34D48", group: "scenery", note: "ship: red oxide hull" },
  "port.keel": { hex: "#803E48", group: "scenery", note: "ship: waterline" },
  "port.roof": { hex: "#657A91", group: "scenery", note: "sheds: slate blue steel" },
  "port.navy": { hex: "#354966", group: "scenery", note: "marine steel and glass" },
  "port.distant": { hex: "#92A0B2", group: "scenery", note: "hills on the far shore" },
  "port.sand": { hex: "#ECDABC", group: "scenery", note: "container: sand" },
  "port.faded": { hex: "#D58266", group: "scenery", note: "container: faded oxide" },
  "port.salt": { hex: "#83A9C0", group: "scenery", note: "container: weathered blue" },
  "port.rib": { hex: "#566F89", group: "scenery", note: "container: inset ribs" },
  "port.rust": { hex: "#A45548", group: "scenery", note: "container: red inset ribs" },
  "port.tan": { hex: "#BBA588", group: "scenery", note: "container: sand inset ribs" },
  "port.steel": { hex: "#343845", group: "obstacles", note: "dark steel frames" },
  "port.gantry": { hex: "#F46D20", group: "obstacles", note: "lifting gear: orange enamel" },
  "port.girder": { hex: "#B74619", group: "obstacles", note: "lifting gear: shadowed girders" },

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

/**
 * Linear RGB of a palette role. Unknown roles are an error listing the known
 * ones. A livery colour ("#RRGGBB", C33) is taken as it is: the crafts'
 * liveries (crafts.mjs) paint with the colours the player buys, like the
 * airliner's (plane-model.mjs); everything else names a role.
 */
export function linearColor(role) {
  if (typeof role === "string" && role.startsWith("#")) return hexToLinear(role);
  const entry = PALETTE[role];
  if (!entry)
    throw new Error(`unknown palette colour "${role}" (known: ${Object.keys(PALETTE).join(", ")})`);
  return hexToLinear(entry.hex);
}

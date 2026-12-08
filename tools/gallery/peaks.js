// What the views of the world of peaks share (cimes.html, segments.html):
// the height fog and the decor towers under the grid and beside it.
import { LANES, laneX } from "../assets/lanes.mjs";
import { CIMES } from "../assets/cimes.mjs";

/** A number in [0, 1) from two integers: the same every time. */
export const hash = (a, b) => {
  let x = Math.imul(a | 0, 374761393) + Math.imul(b | 0, 668265263);
  x = Math.imul(x ^ (x >>> 13), 1274126177);
  return ((x ^ (x >>> 16)) >>> 0) / 4294967296;
};

// The height fog of the peaks (C07, decision 14; the game's comes in T6): the
// colour of the sky, thicker downwards, opaque before the cut.
export const heightFog = { top: { value: -30 }, bottom: { value: -CIMES.cut + 30 }, amount: { value: 1 } };

export function addHeightFog(material) {
  if (material.userData.heightFog) return;
  material.userData.heightFog = true;
  material.onBeforeCompile = (shader) => {
    Object.assign(shader.uniforms, { fogTop: heightFog.top, fogBottom: heightFog.bottom, fogAmount: heightFog.amount });
    shader.vertexShader = shader.vertexShader
      .replace("#include <common>", "#include <common>\nvarying float vWorldY;")
      .replace("#include <project_vertex>", "#include <project_vertex>\nvWorldY = (modelMatrix * vec4(transformed, 1.0)).y;");
    shader.fragmentShader = shader.fragmentShader
      .replace("#include <common>", "#include <common>\nvarying float vWorldY;\nuniform float fogTop;\nuniform float fogBottom;\nuniform float fogAmount;")
      .replace("#include <fog_fragment>", "#include <fog_fragment>\ngl_FragColor.rgb = mix(gl_FragColor.rgb, fogColor, fogAmount * smoothstep(fogTop, fogBottom, vWorldY));");
  };
}

/**
 * Decor towers by blocks of 60 m from `from` to `to`: under each lane where
 * nothing stands (`occupied[lane]`: [z0, z1] ranges), with some void, and
 * beside the grid. `put(id, [x, y, z], { seed, yaw })` places a model.
 */
export function decor(occupied, from, to, put) {
  for (let block = Math.floor(from / 60); block * 60 < to; block++) {
    const z = block * 60 + 30;
    for (let lane = 0; lane < 3; lane++) {
      if (occupied[lane].some(([a, b]) => z + 30 > a && z - 30 < b)) continue;
      if (hash(block, lane + 40) < 0.3) continue; // some void under the plane
      put("tower.decor", [laneX(LANES, lane) + (hash(block, lane) - 0.5) * 6, -CIMES.cut, z], { seed: block * 7 + lane });
    }
    for (const side of [-1, 1])
      for (let column = 0; column < 7; column++) {
        const r = hash(block * 13 + column, side + 5);
        if (r < 0.15) continue; // a gap in the city
        const x = side * (1.5 * LANES.laneSpacing + 32 + column * 58 + (hash(block, column) - 0.5) * 12);
        const tall = r > (column < 2 ? 0.93 : 0.75);
        put(tall ? "tower.skyline" : "tower.decor", [x, -CIMES.cut, z + (hash(column, block) - 0.5) * 16],
          { seed: block * 31 + column * 3 + side, yaw: Math.floor(r * 4) * (Math.PI / 2) });
      }
  }
}

// The interface drawn as the engine will draw it (C12, decisions 4, 5, 7):
// one batch of quads, one shader, one draw call per screen. Each quad says
// what it is (kind): a glyph of the SDF atlas (fill — flat or a vertical
// gradient —, outline, shadow), a rounded box (gradient, border, sheen, dark
// outline, shadow), a star, our coin, or an icon (C13: gear, trophy, plus,
// flag, plane, list, play, replay, home, back, and the ribbon), all shapes
// computed by the fragment shader, without images. Anything can be drawn
// turned about a point (`rotated`, C13: the tilted logo): only the quads'
// corners turn, their local coordinates do not. Text is
// emitted twice, outlines and shadows then fills, so that a glyph's outline
// never covers its neighbour's fill. Coordinates in points, y down, from the
// screen's top left; colours sRGB, blended as they are (premultiplied).
import * as THREE from "three";

const KIND = { glyph: 0, box: 1, star: 2, coin: 3, icon: 4, pie: 5 };
/** The icons of the shader (C13), by name: their number in the fragment shader. */
export const ICONS = { gear: 0, trophy: 1, plus: 2, flag: 3, plane: 4, list: 5, play: 6, replay: 7, home: 8, back: 9, ribbon: 10, magnet: 11, flame: 12, upgrade: 13 };
const MAX_QUADS = 2048;

/** [r, g, b, a] of "#RRGGBB" and an opacity. */
export function rgba(hex, opacity = 1) {
  const n = parseInt(hex.slice(1), 16);
  return [((n >> 16) & 255) / 255, ((n >> 8) & 255) / 255, (n & 255) / 255, opacity];
}
const CLEAR = [0, 0, 0, 0];

const vertexShader = /* glsl */ `
precision highp float;
uniform vec2 viewSize;
in vec2 aPos;
in vec2 aLocal;
in float aKind;
in vec2 aHalf;
in vec4 aParams;
in vec4 aExtra;
in vec4 aC0;
in vec4 aC1;
in vec4 aC2;
in vec4 aC3;
in vec4 aC4;
out vec2 vLocal;
flat out int vKind;
out vec2 vHalf;
out vec4 vParams;
out vec4 vExtra;
out vec4 vC0;
out vec4 vC1;
out vec4 vC2;
out vec4 vC3;
out vec4 vC4;
void main() {
  vLocal = aLocal; vKind = int(aKind + 0.5); vHalf = aHalf; vParams = aParams; vExtra = aExtra;
  vC0 = aC0; vC1 = aC1; vC2 = aC2; vC3 = aC3; vC4 = aC4;
  gl_Position = vec4(aPos.x / viewSize.x * 2.0 - 1.0, 1.0 - aPos.y / viewSize.y * 2.0, 0.0, 1.0);
}`;

const fragmentShader = /* glsl */ `
precision highp float;
uniform sampler2D atlas;
uniform vec2 atlasSize;
uniform float distanceRange;
in vec2 vLocal;
flat in int vKind;
in vec2 vHalf;
in vec4 vParams;
in vec4 vExtra;
in vec4 vC0;
in vec4 vC1;
in vec4 vC2;
in vec4 vC3;
in vec4 vC4;
out vec4 fragColor;

// A straight-alpha layer over a premultiplied colour.
vec4 over(vec4 below, vec3 rgb, float alpha) {
  return vec4(rgb * alpha + below.rgb * (1.0 - alpha), alpha + below.a * (1.0 - alpha));
}
// Coverage of the shape whose signed distance (negative inside) is d, aa wide.
float inside(float d, float aa) { return clamp(0.5 - d / aa, 0.0, 1.0); }

float roundBox(vec2 p, vec2 size, float r) {
  vec2 q = abs(p) - size + r;
  return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}
// A five-pointed star pointing up (y up), outer radius r, k the depth of its hollows (Inigo Quilez's sdStar5: 0.5 a classic star).
float triangle(vec2 p, float r) { // equilateral, pointing up (y up), Inigo Quilez's sdEquilateralTriangle
  const float k = 1.7320508;
  p.x = abs(p.x) - r;
  p.y = p.y + r / k;
  if (p.x + k * p.y > 0.0) p = vec2(p.x - k * p.y, -k * p.x - p.y) / 2.0;
  p.x -= clamp(p.x, -2.0 * r, 0.0);
  return -length(p) * sign(p.y);
}
float box(vec2 p, vec2 b) { return roundBox(p, b, 0.0); }
// An icon (C13), q in [-1, 1] across its height, y up; the ribbon uses its own aspect (h: half size in points).
float icon(int id, vec2 q, vec2 h) {
  if (id == 0) { // gear: eight teeth, a hole
    float a = atan(q.y, q.x);
    float r = 0.74 + 0.2 * smoothstep(-0.25, 0.25, cos(8.0 * a));
    return max((length(q) - r) * 0.8, -(length(q) - 0.3));
  }
  if (id == 1) { // trophy: a bowl, two handles, a stem, a base
    float d = max(length(q - vec2(0.0, 0.42)) - 0.58, q.y - 0.8);
    d = min(d, abs(length(vec2(abs(q.x) - 0.55, q.y - 0.42)) - 0.2) - 0.08);
    d = min(d, box(q - vec2(0.0, -0.3), vec2(0.1, 0.3)));
    return min(d, roundBox(q - vec2(0.0, -0.74), vec2(0.42, 0.14), 0.06));
  }
  if (id == 2) return min(roundBox(q, vec2(0.62, 0.19), 0.06), roundBox(q, vec2(0.19, 0.62), 0.06)); // plus
  if (id == 3) // flag on its pole
    return min(roundBox(q - vec2(-0.52, 0.0), vec2(0.08, 0.86), 0.04), roundBox(q - vec2(0.08, 0.4), vec2(0.56, 0.34), 0.06));
  if (id == 4) { // plane seen from above, nose up: fuselage, swept wings, tail
    float d = roundBox(q, vec2(0.13, 0.9), 0.13);
    d = min(d, triangle(vec2(q.x, (q.y + 0.05) * 2.4), 0.9) / 2.4 - 0.02);
    return min(d, triangle(vec2(q.x, (q.y + 0.66) * 2.6), 0.4) / 2.6 - 0.02);
  }
  if (id == 5) { // list: three lines and their dots
    float d = 1e9;
    for (int i = 0; i < 3; i++) {
      float y = 0.55 - 0.55 * float(i);
      d = min(d, roundBox(q - vec2(0.2, y), vec2(0.5, 0.11), 0.11));
      d = min(d, length(q - vec2(-0.6, y)) - 0.14);
    }
    return d;
  }
  if (id == 6) return triangle(vec2(q.y, q.x - 0.12), 0.62) - 0.06; // play, pointing right
  if (id == 7) { // replay: a ring open at the top right, its arrow
    float ring = abs(length(q) - 0.56) - 0.15;
    ring = max(ring, min(q.x, q.y + 0.1)); // open where x > 0 and y > -0.1
    return min(ring, triangle(vec2(q.y - 0.56, q.x - 0.12), 0.32) - 0.02); // at the ring's top end, pointing right
  }
  if (id == 8) { // home: roof, walls, a door
    float d = min(triangle(q - vec2(0.0, 0.32), 0.78) - 0.04, box(q - vec2(0.0, -0.32), vec2(0.5, 0.42)));
    return max(d, -roundBox(q - vec2(0.0, -0.5), vec2(0.15, 0.26), 0.05));
  }
  if (id == 9) // back: an arrow to the left
    return min(roundBox(q - vec2(0.2, 0.0), vec2(0.52, 0.15), 0.06), triangle(vec2(q.y, -(q.x + 0.3)), 0.5) - 0.04);
  if (id == 11) { // magnet: a thick U open upwards, its poles cut off by a gap
      float arc = max(abs(length(q - vec2(0.0, 0.05)) - 0.5) - 0.19, q.y - 0.05);
      float legs = roundBox(vec2(abs(q.x) - 0.5, q.y - 0.42), vec2(0.19, 0.37), 0.04);
      float d = min(arc, legs);
      return max(d, 0.07 - abs(q.y - 0.43)); // the gap above which the poles stand
  }
  if (id == 12) { // flame: a teardrop pointing up, a smaller one cut out of its foot
      float outer = max(length(q - vec2(0.55, -0.2)) - 0.95, length(q - vec2(-0.55, -0.2)) - 0.95);
      outer = min(outer, length(q - vec2(0.0, -0.4)) - 0.48);
      float inner = max(length(q - vec2(0.42, -0.42)) - 0.62, length(q - vec2(-0.42, -0.42)) - 0.62);
      inner = min(inner, length(q - vec2(0.0, -0.56)) - 0.2);
      return max(outer, -inner);
  }
  if (id == 13) { // upgrade: an arrow rising above a bar
    float head = triangle(q - vec2(0.0, 0.30), 0.55) - 0.045;
    float stem = roundBox(q + vec2(0.0, 0.19), vec2(0.19, 0.28), 0.04);
    float bar = roundBox(q + vec2(0.0, 0.76), vec2(0.46, 0.10), 0.06);
    return min(head, min(stem, bar));
  }
  // ribbon: a band whose ends are cut in a V
  vec2 p = q * h.y;
  float n = h.y * 0.7;
  float cut = n * (1.0 - abs(p.y) / h.y) - (h.x - abs(p.x));
  return max(box(p, h), cut * 0.7) / h.y;
}

float star(vec2 p, float r, float k) {
  const vec2 k1 = vec2(0.809016994375, -0.587785252292);
  const vec2 k2 = vec2(-0.809016994375, -0.587785252292);
  float rf = k;
  p.x = abs(p.x);
  p -= 2.0 * max(dot(k1, p), 0.0) * k1;
  p -= 2.0 * max(dot(k2, p), 0.0) * k2;
  p.x = abs(p.x);
  p.y -= r;
  vec2 ba = rf * vec2(-k1.y, k1.x) - vec2(0.0, 1.0);
  float h = clamp(dot(p, ba) / dot(ba, ba), 0.0, r);
  return length(p - ba * h) * sign(p.y * ba.x - p.x * ba.y);
}

void main() {
  vec4 color = vec4(0.0);
  if (vKind == 0) {
    // Glyph: vLocal is its atlas coordinate; distances in atlas texels.
    float aa = max(length(fwidth(vLocal * atlasSize)) * 0.7071, 1e-3); // texels per screen pixel
    float d = (texture(atlas, vLocal).r - 0.5) * distanceRange;
    float outline = vParams.x;
    if (vC2.a > 0.0) {
      float s = (texture(atlas, vLocal - vParams.yz / atlasSize).r - 0.5) * distanceRange + outline;
      color = over(color, vC2.rgb, vC2.a * smoothstep(-vParams.w - aa * 0.5, vParams.w + aa * 0.5, s));
    }
    if (vC1.a > 0.0) color = over(color, vC1.rgb, vC1.a * clamp((d + outline) / aa + 0.5, 0.0, 1.0));
    // The fill: flat, or a vertical gradient (C13) from vC0 to vC3 down the line's capitals (vExtra.z).
    vec4 fill = vC3.a > 0.0 ? mix(vC0, vC3, clamp(vExtra.z, 0.0, 1.0)) : vC0;
    if (fill.a > 0.0) color = over(color, fill.rgb, fill.a * clamp(d / aa + 0.5, 0.0, 1.0));
  } else if (vKind == 1) {
    // Box: radius, border width, shadow offset, shadow blur; extra: dark outline width, sheen.
    float aa = max(length(fwidth(vLocal)) * 0.7071, 1e-3);
    float r = min(vParams.x, min(vHalf.x, vHalf.y));
    float border = vParams.y;
    if (vC3.a > 0.0) {
      float s = roundBox(vLocal - vec2(0.0, vParams.z), vHalf, r);
      color = over(color, vC3.rgb, vC3.a * (1.0 - smoothstep(-vParams.w, vParams.w, s)));
    }
    float d = roundBox(vLocal, vHalf, r);
    if (vC4.a > 0.0) color = over(color, vC4.rgb, vC4.a * inside(d - vExtra.x, aa));
    vec4 body = mix(vC0, vC1, clamp(vLocal.y / (2.0 * vHalf.y) + 0.5, 0.0, 1.0));
    if (vExtra.y > 0.0) {
      // The sheen: the upper half of the face, inside the border, lighter.
      vec2 upper = vec2(vHalf.x - border - 1.0, vHalf.y * 0.5 - border * 0.5);
      float sheen = inside(roundBox(vLocal + vec2(0.0, vHalf.y * 0.5), upper, max(r - border - 1.0, 1.0)), aa);
      body.rgb = mix(body.rgb, vec3(1.0), vExtra.y * sheen);
    }
    vec4 face = border > 0.0 ? mix(vC2, body, inside(d + border, aa)) : body;
    color = over(color, face.rgb, face.a * inside(d, aa));
  } else if (vKind == 2) {
    // Star: inner ratio, outline width; colours top, bottom, outline.
    float aa = max(length(fwidth(vLocal)) * 0.7071, 1e-3);
    float rounding = vHalf.x * 0.08;
    float d = star(vec2(vLocal.x, -vLocal.y), vHalf.x - vParams.y - rounding, vParams.x) - rounding;
    color = over(color, vC2.rgb, vC2.a * inside(d - vParams.y, aa));
    vec4 face = mix(vC0, vC1, clamp(vLocal.y / (2.0 * vHalf.x) + 0.5, 0.0, 1.0));
    // One side of each branch a little darker: the star in relief, like the coin's.
    face.rgb *= 1.0 - 0.12 * step(0.0, vLocal.x * 0.3 + vLocal.y);
    color = over(color, face.rgb, face.a * inside(d, aa));
  } else if (vKind == 4) {
    // Icon: id, outline width; colours top, bottom, outline. Distances in points.
    float aa = max(length(fwidth(vLocal)) * 0.7071, 1e-3);
    float d = icon(int(vParams.x + 0.5), vec2(vLocal.x, -vLocal.y) / vHalf.y, vHalf) * vHalf.y;
    if (vC2.a > 0.0) color = over(color, vC2.rgb, vC2.a * inside(d - vParams.y, aa));
    vec4 face = mix(vC0, vC1, clamp(vLocal.y / (2.0 * vHalf.y) + 0.5, 0.0, 1.0));
    color = over(color, face.rgb, face.a * inside(d, aa));
  } else if (vKind == 5) {
    // HUD gauge: the spent sector grows clockwise from noon (shaders/ui.glsl).
    float aa = max(length(fwidth(vLocal)) * 0.7071, 1e-3);
    float r = vHalf.x, l = length(vLocal), share = vParams.x;
    float disc = inside(l - r, aa);
    color = over(color, vC4.rgb, vC4.a * inside(l - r - vExtra.x, aa));
    color = over(color, vC2.rgb, vC2.a * disc);
    float turn = fract(atan(vLocal.x, -vLocal.y) / 6.28318531 + 1.0);
    float sector = (1.0 - share - turn) * 6.28318531 * l;
    vec4 face = mix(vC0, vC1, clamp(vLocal.y / (2.0 * r) + 0.5, 0.0, 1.0));
    color = over(color, face.rgb, face.a * inside(max(l - r, sector), aa));
    color = over(color, vC3.rgb, vC3.a * disc * (1.0 - inside(l - r + vParams.y, aa)));
  } else {
    // Coin: outline width; colours rim, disc, groove, star, outline.
    float aa = max(length(fwidth(vLocal)) * 0.7071, 1e-3);
    float R = vHalf.x, ow = vParams.y, l = length(vLocal);
    color = over(color, vC4.rgb, vC4.a * inside(l - R, aa));
    color = over(color, vC0.rgb, vC0.a * inside(l - (R - ow), aa));
    color = over(color, vC2.rgb, vC2.a * inside(l - R * 0.7, aa));
    color = over(color, vC1.rgb, vC1.a * inside(l - R * 0.62, aa));
    float s = star(vec2(vLocal.x, -vLocal.y + R * 0.03), R * 0.46, 0.45);
    vec3 starColor = vC3.rgb * (1.0 - 0.1 * step(0.0, vLocal.x * 0.3 + vLocal.y));
    color = over(color, starColor, vC3.a * inside(s, aa));
  }
  fragColor = color;
}`;

/** A font: its atlas data (assets/fonts/<id>.json) and texture, with lookups for layout. */
export class Font {
  constructor(data, texture) {
    this.data = data;
    this.texture = texture;
    this.glyphs = new Map(data.glyphs.map((g) => [g.unicode, g]));
    this.kerning = new Map(data.kerning.map((k) => [`${k.unicode1},${k.unicode2}`, k.advance]));
    this.digitAdvance = Math.max(...[..."0123456789"].map((c) => this.glyphs.get(c.codePointAt(0)).advance));
  }

  static async load(id) {
    const data = await (await fetch(`/assets/fonts/${id}.json`, { cache: "no-store" })).json();
    const texture = await new THREE.TextureLoader().loadAsync(`/assets/fonts/${data.atlas.image}?${Date.now()}`);
    texture.flipY = false; // atlasBounds count from the top
    texture.colorSpace = THREE.NoColorSpace;
    texture.generateMipmaps = false;
    texture.minFilter = texture.magFilter = THREE.LinearFilter;
    texture.needsUpdate = true;
    return new Font(data, texture);
  }

  /**
   * The pen positions of `text` at em size `size`: [{ glyph, x }] and the
   * width. `tabular`: every digit takes the widest digit's advance, centred.
   */
  layout(text, size, tabular = false) {
    const out = [];
    let x = 0, previous = null;
    for (const char of text) {
      const code = char.codePointAt(0);
      const glyph = this.glyphs.get(code) ?? this.glyphs.get(63); // "?"
      const digit = tabular && code >= 48 && code <= 57;
      if (previous !== null && !(digit && tabular && previous >= 48 && previous <= 57))
        x += (this.kerning.get(`${previous},${code}`) ?? 0) * size;
      const advance = digit ? this.digitAdvance : glyph.advance;
      out.push({ glyph, x: x + (digit ? ((this.digitAdvance - glyph.advance) * size) / 2 : 0) });
      x += advance * size;
      previous = code;
    }
    return { glyphs: out, width: x };
  }
}

const ATTRIBUTES = { aPos: 2, aLocal: 2, aKind: 1, aHalf: 2, aParams: 4, aExtra: 4, aC0: 4, aC1: 4, aC2: 4, aC3: 4, aC4: 4 };

export class UiBatch {
  constructor() {
    this.geometry = new THREE.BufferGeometry();
    this.arrays = {};
    for (const [name, size] of Object.entries(ATTRIBUTES)) {
      this.arrays[name] = new Float32Array(MAX_QUADS * 4 * size);
      this.geometry.setAttribute(name, new THREE.BufferAttribute(this.arrays[name], size).setUsage(THREE.DynamicDrawUsage));
    }
    const index = new Uint16Array(MAX_QUADS * 6);
    for (let q = 0; q < MAX_QUADS; q++) index.set([0, 1, 2, 2, 1, 3].map((v) => q * 4 + v), q * 6);
    this.geometry.setIndex(new THREE.BufferAttribute(index, 1));
    this.material = new THREE.RawShaderMaterial({
      glslVersion: THREE.GLSL3,
      vertexShader,
      fragmentShader,
      uniforms: {
        viewSize: { value: new THREE.Vector2(1, 1) },
        atlas: { value: null },
        atlasSize: { value: new THREE.Vector2(1, 1) },
        distanceRange: { value: 1 },
      },
      transparent: true,
      side: THREE.DoubleSide, // y down: the quads wind clockwise
      depthTest: false,
      depthWrite: false,
      blending: THREE.CustomBlending,
      blendSrc: THREE.OneFactor,
      blendDst: THREE.OneMinusSrcAlphaFactor,
      blendSrcAlpha: THREE.OneFactor,
      blendDstAlpha: THREE.OneMinusSrcAlphaFactor,
    });
    this.mesh = new THREE.Mesh(this.geometry, this.material);
    this.mesh.frustumCulled = false;
    this.scene = new THREE.Scene();
    this.scene.add(this.mesh);
    this.camera = new THREE.OrthographicCamera(); // unused by the shader
    this.count = 0;
    this.turn = null; // { cos, sin, cx, cy } while drawing turned
  }

  /** Draws what `draw()` adds turned by `angle` radians (clockwise on the screen, y down) about (cx, cy). */
  rotated(angle, cx, cy, draw) {
    const previous = this.turn;
    this.turn = angle ? { cos: Math.cos(angle), sin: Math.sin(angle), cx, cy } : previous;
    try {
      return draw();
    } finally {
      this.turn = previous;
    }
  }

  /** Starts a frame of `width` × `height` points, text in `font`. */
  begin(width, height, font) {
    this.count = 0;
    this.font = font;
    const u = this.material.uniforms;
    u.viewSize.value.set(width, height);
    u.atlas.value = font.texture;
    u.atlasSize.value.set(font.data.atlas.width, font.data.atlas.height);
    u.distanceRange.value = font.data.atlas.distanceRange;
  }

  /**
   * A quad from (x0, y0) to (x1, y1); local coordinates at its corners; the
   * rest per quad, but extra[2], which runs from `ramp[0]` at the top to
   * `ramp[1]` at the bottom (a glyph's gradient).
   */
  quad(kind, [x0, y0, x1, y1], [l0, m0, l1, m1], half, params, extra, colors, ramp = null) {
    if (this.count >= MAX_QUADS) return;
    const v = this.count * 4;
    const a = this.arrays, t = this.turn;
    const corners = [[x0, y0, l0, m0], [x1, y0, l1, m0], [x0, y1, l0, m1], [x1, y1, l1, m1]];
    corners.forEach(([x, y, l, m], i) => {
      const at = t ? [t.cx + (x - t.cx) * t.cos - (y - t.cy) * t.sin, t.cy + (x - t.cx) * t.sin + (y - t.cy) * t.cos] : [x, y];
      a.aPos.set(at, (v + i) * 2);
      a.aLocal.set([l, m], (v + i) * 2);
      a.aKind[v + i] = kind;
      a.aHalf.set(half, (v + i) * 2);
      a.aParams.set(params, (v + i) * 4);
      a.aExtra.set(extra, (v + i) * 4);
      if (ramp) a.aExtra[(v + i) * 4 + 2] = i < 2 ? ramp[0] : ramp[1];
      for (let c = 0; c < 5; c++) a[`aC${c}`].set(colors[c] ?? CLEAR, (v + i) * 4);
    });
    this.count++;
  }

  /**
   * A rounded box at (x, y), w × h: { top, bottom, radius, border: [width,
   * colour], shadow: [offset, blur, colour], outline: [width, colour], sheen }.
   */
  box(x, y, w, h, { top, bottom = top, radius = 0, border, shadow, outline, sheen = 0 }) {
    const grow = Math.max(outline?.[0] ?? 0, shadow ? shadow[0] + shadow[1] : 0) + 2;
    const cx = x + w / 2, cy = y + h / 2, hw = w / 2 + grow, hh = h / 2 + grow;
    this.quad(KIND.box, [cx - hw, cy - hh, cx + hw, cy + hh], [-hw, -hh, hw, hh], [w / 2, h / 2],
      [radius, border?.[0] ?? 0, shadow?.[0] ?? 0, shadow?.[1] ?? 0], [outline?.[0] ?? 0, sheen, 0, 0],
      [top, bottom, border?.[1], shadow?.[2], outline?.[1]]);
  }

  /** A star centred on (cx, cy), outer diameter d: { top, bottom, inner, outline: [width, colour] }. */
  star(cx, cy, d, { top, bottom, inner, outline }) {
    const r = d / 2, g = r + 2;
    this.quad(KIND.star, [cx - g, cy - g, cx + g, cy + g], [-g, -g, g, g], [r, r], [inner, outline[0], 0, 0], [0, 0, 0, 0],
      [top, bottom, outline[1]]);
  }

  /** The HUD power-up clock, with a coloured fraction remaining. */
  pie(cx, cy, d, share, { top, bottom, spent, border, outline }) {
    const r = d / 2, g = r + outline[0] + 2;
    this.quad(KIND.pie, [cx - g, cy - g, cx + g, cy + g], [-g, -g, g, g], [r, r],
      [share, border[0], 0, 0], [outline[0], 0, 0, 0], [top, bottom, spent, border[1], outline[1]]);
  }

  /** Our coin centred on (cx, cy), diameter d: { rim, disc, groove, star, outline: [width, colour] }. */
  coin(cx, cy, d, { rim, disc, groove, star, outline }) {
    const r = d / 2, g = r + 2;
    this.quad(KIND.coin, [cx - g, cy - g, cx + g, cy + g], [-g, -g, g, g], [r, r], [0, outline[0], 0, 0], [0, 0, 0, 0],
      [rim, disc, groove, star, outline[1]]);
  }

  /**
   * An icon of ICONS centred on (cx, cy), `w` × `h` (square but for the
   * ribbon): { top, bottom, outline: [width, colour] }.
   */
  icon(name, cx, cy, w, h, { top, bottom = top, outline }) {
    const g = (outline?.[0] ?? 0) + 2, hw = w / 2 + g, hh = h / 2 + g;
    this.quad(KIND.icon, [cx - hw, cy - hh, cx + hw, cy + hh], [-hw, -hh, hw, hh], [w / 2, h / 2], [ICONS[name], outline?.[0] ?? 0, 0, 0],
      [0, 0, 0, 0], [top, bottom, outline?.[1]]);
  }

  /**
   * A line of text, its pen starting at x on the baseline y, em size `size`:
   * { color, bottom (the fill's colour at the bottom of the capitals: a
   * vertical gradient), outline: [em, colour], shadow: [dx em, dy em,
   * softness em, colour], tabular }. Returns its width.
   */
  text(text, x, y, size, { color, bottom = null, outline = [0, CLEAR], shadow = [0, 0, 0, CLEAR], tabular = false }) {
    const font = this.font, atlas = font.data.atlas;
    const { glyphs, width } = font.layout(text, size, tabular);
    const texels = atlas.size; // atlas texels per em
    const params = [outline[0] * texels, shadow[0] * texels, shadow[1] * texels, shadow[2] * texels];
    for (const pass of [0, 1]) // outlines and shadows, then fills
      for (const { glyph, x: pen } of glyphs) {
        if (!glyph.planeBounds) continue;
        const p = glyph.planeBounds, a = glyph.atlasBounds;
        // The gradient runs over the capitals: 0 at the cap height, 1 on the baseline.
        const cap = font.data.metrics.capHeight;
        const ramp = bottom ? [(cap - p.top) / cap, (cap - p.bottom) / cap] : null;
        this.quad(KIND.glyph,
          [x + pen + p.left * size, y - p.top * size, x + pen + p.right * size, y - p.bottom * size],
          [a.left / atlas.width, a.top / atlas.height, a.right / atlas.width, a.bottom / atlas.height],
          [0, 0], params, [0, 0, 0, 0],
          pass === 0 ? [CLEAR, outline[1], shadow[3]] : [color, CLEAR, CLEAR, bottom ?? CLEAR], ramp);
      }
    return width;
  }

  /** The width of `text` at em size `size`. */
  measure(text, size, tabular = false) {
    return this.font.layout(text, size, tabular).width;
  }

  end() {
    for (const attribute of Object.values(this.geometry.attributes)) {
      attribute.clearUpdateRanges?.();
      attribute.needsUpdate = true;
    }
    this.geometry.setDrawRange(0, this.count * 6);
  }
}

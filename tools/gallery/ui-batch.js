// The interface drawn as the engine will draw it (C12, decisions 4, 5, 7):
// one batch of quads, one shader, one draw call per screen. Each quad says
// what it is (kind): a glyph of the SDF atlas (fill, outline, shadow), a
// rounded box (gradient, border, sheen, dark outline, shadow), a star or our
// coin, all shapes computed by the fragment shader, without images. Text is
// emitted twice, outlines and shadows then fills, so that a glyph's outline
// never covers its neighbour's fill. Coordinates in points, y down, from the
// screen's top left; colours sRGB, blended as they are (premultiplied).
import * as THREE from "three";

const KIND = { glyph: 0, box: 1, star: 2, coin: 3 };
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
    if (vC0.a > 0.0) color = over(color, vC0.rgb, vC0.a * clamp(d / aa + 0.5, 0.0, 1.0));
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

  /** A quad from (x0, y0) to (x1, y1); local coordinates at its corners; the rest per quad. */
  quad(kind, [x0, y0, x1, y1], [l0, m0, l1, m1], half, params, extra, colors) {
    if (this.count >= MAX_QUADS) return;
    const v = this.count * 4;
    const a = this.arrays;
    const corners = [[x0, y0, l0, m0], [x1, y0, l1, m0], [x0, y1, l0, m1], [x1, y1, l1, m1]];
    corners.forEach(([x, y, l, m], i) => {
      a.aPos.set([x, y], (v + i) * 2);
      a.aLocal.set([l, m], (v + i) * 2);
      a.aKind[v + i] = kind;
      a.aHalf.set(half, (v + i) * 2);
      a.aParams.set(params, (v + i) * 4);
      a.aExtra.set(extra, (v + i) * 4);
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

  /** Our coin centred on (cx, cy), diameter d: { rim, disc, groove, star, outline: [width, colour] }. */
  coin(cx, cy, d, { rim, disc, groove, star, outline }) {
    const r = d / 2, g = r + 2;
    this.quad(KIND.coin, [cx - g, cy - g, cx + g, cy + g], [-g, -g, g, g], [r, r], [0, outline[0], 0, 0], [0, 0, 0, 0],
      [rim, disc, groove, star, outline[1]]);
  }

  /**
   * A line of text, its pen starting at x on the baseline y, em size `size`:
   * { color, outline: [em, colour], shadow: [dx em, dy em, softness em, colour],
   * tabular }. Returns its width.
   */
  text(text, x, y, size, { color, outline = [0, CLEAR], shadow = [0, 0, 0, CLEAR], tabular = false }) {
    const font = this.font, atlas = font.data.atlas;
    const { glyphs, width } = font.layout(text, size, tabular);
    const texels = atlas.size; // atlas texels per em
    const params = [outline[0] * texels, shadow[0] * texels, shadow[1] * texels, shadow[2] * texels];
    for (const pass of [0, 1]) // outlines and shadows, then fills
      for (const { glyph, x: pen } of glyphs) {
        if (!glyph.planeBounds) continue;
        const p = glyph.planeBounds, a = glyph.atlasBounds;
        this.quad(KIND.glyph,
          [x + pen + p.left * size, y - p.top * size, x + pen + p.right * size, y - p.bottom * size],
          [a.left / atlas.width, a.top / atlas.height, a.right / atlas.width, a.bottom / atlas.height],
          [0, 0], params, [0, 0, 0, 0],
          pass === 0 ? [CLEAR, outline[1], shadow[3]] : [color, CLEAR, CLEAR]);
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

/** Shared parts of the four C48 aircraft. Metres, +z forward, +x to port. */
import { Mesh, lathe, loft, merge, repeat } from "../modeling/index.mjs";
import { alongX, alongZ, round } from "./craft-shapes.mjs";
import { paintedHalf } from "./craft-paint.mjs";
import { build as biplane } from "./craft-biplane.mjs";

export const mirror = (half) => merge(half, half.scale([-1, 1, 1]));
export const pair = (x, y, z) => [[x, y, z], [-x, y, z]];

// One existing part and pivot for every livery of both propeller aircraft.
export const propeller = () => biplane({ piece: "propeller", body: "#D7263D", accent: "#1B2A41" });

/**
 * [z, width, height, centre height, rise of the stripes in radians].
 * Slide the rings' vertices along each ellipse, keeping the top and keel
 * fixed. The two painted bands thus follow the skin without extra decals.
 */
export function fuselage(p, stations) {
  const sections = stations.map(([z, w, h, y, rise = 0]) => ({
    z,
    points: Array.from({ length: 32 }, (_, i) => {
      const t = i * Math.PI / 16, a = t - rise * Math.sin(t);
      return [-w * Math.sin(a) / 2, y + h * Math.cos(a) / 2];
    }),
  }));
  return loft(sections, {
    color: (k) => {
      const side = Math.min(k, 31 - k);
      if (side === 8) return p.accent;
      if (side === 9 || side === 10) return p.main;
      return p.body;
    },
    back: "intake.dark", front: p.main,
  });
}

/** Raised cockpit with a painted roof, panoramic glazing and thin pillars. */
export function cockpit(p, stations) {
  return loft(stations.map((s) => round(...s, 24)), {
    color: (k, j) => {
      const side = Math.min(k + 1, 23 - k);
      if (j === 0 || j === 2 || side > 6) return p.body;
      if (j === 1 && side < 3) return p.body;
      if (j >= 3 && (side === 0 || side === 4)) return "chrome";
      if (j === 1 && side === 3) return "chaser.canopy";
      return side < 4 ? "port.navy" : "intake.dark";
    },
  });
}

/** Convex oval portholes, with a bright bezel and shaded glass on both sides. */
export function windows({ x, y, from, count, pitch, width, height }) {
  const lens = alongX(lathe([[1, -0.3], [1, 0], [0.83, 0.06], [0, 0.11]], {
    sides: 12, color: (k, j) => j < 2 ? "chrome" : k > 6 && k < 10 ? "glazing.dark" : "port.navy",
  })).map(([u, v, w]) => [u - 0.17 * v * height / 2, v * height / 2, w * width / 2]);
  return mirror(repeat(count, (i) => lens.translate([x, y, from + i * pitch])));
}

/** Stand a half-wing upright to carry the motif across the fin. */
export const fin = (p, sections) => paintedHalf(p, sections).map(([x, y, z]) => [-y, x, z]);

/** Rounded tyre sidewalls, inset silver hubs. Bottom exactly on the runway. */
export function tyre(x, z, radius, width) {
  const shape = [[0, -0.44], [0.44, -0.5], [0.86, -0.5], [1, -0.31],
    [1, 0.31], [0.86, 0.5], [0.44, 0.5], [0, 0.44]];
  const wheel = lathe(shape.map(([r, u]) => [r * radius, u * width]), {
    sides: 16, rotation: 0,
    color: (k, j) => j === 0 || j === 6 ? "chrome" : "intake.dark",
  });
  return alongX(wheel, [x, radius, z]);
}

/** A recessed exhaust cone and intake joined by a single nacelle skin. */
export function turbofan(p, x, y, rear, length, radius, sides = 20) {
  // Radii and axial positions relative to the nacelle. Colours start here.
  const profile = [
    [0, 0.02, "chrome.dark"], [0.26, 0.15, "intake.dark"], [0.52, 0.15, "intake"],
    [0.55, 0, "chrome"], [0.63, 0, "chaser"], [0.73, 0.14, "chrome"],
    [0.84, 0.17, p.main], [0.97, 0.4, p.main], [1, 0.68, p.accent],
    [1, 0.78, p.body], [0.98, 0.91, "chrome"], [0.94, 0.98, "chrome.light"],
    [0.87, 1, "chrome"], [0.78, 0.99, "chrome.dark"], [0.73, 0.95, "intake.dark"],
    [0.73, 0.82, "intake"], [0.2, 0.82, "chrome.dark"], [0, 0.94],
  ];
  const shell = alongZ(lathe(profile, { sides, color: (k, j) => profile[j][2] }));
  const blades = new Mesh();
  const point = (r, a) => [r * Math.cos(a), r * Math.sin(a), 0.835];
  for (let i = 0; i < 12; i++) {
    const a = i * Math.PI / 6;
    blades.quad(point(0.17, a), point(0.73, a + 0.23),
      point(0.73, a + 0.44), point(0.17, a + 0.31), "chaser");
  }
  return merge(shell, blades).scale([radius, radius, length]).translate([x, y, rear]);
}

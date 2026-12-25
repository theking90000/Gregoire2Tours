/** Mast and nacelle. The rotor is a separate instanced model on the -z face. */
import { box, cylinder, merge } from "../modeling/index.mjs";

export const DEFAULTS = { hub: 111 }; // above the ground

export function mast(hub, baseRadius) {
  return merge(
    cylinder({ radius: baseRadius, height: hub, radiusTop: 3.6, sides: 10, color: "trim" }),
    cylinder({ radius: baseRadius + 1, height: 3, sides: 10, color: "metal" }),
    box({ size: [10, 9, 20], at: [0, hub - 4.5, 0], color: "trim", bottom: "metal", topScale: 0.88 }),
    box({ size: [8, 1, 13], at: [0, hub + 4.5, 0], color: "rooftop" }),
  );
}

export function build(params) {
  const { hub } = { ...DEFAULTS, ...params };
  return mast(hub, 6);
}

export const silhouette = build;

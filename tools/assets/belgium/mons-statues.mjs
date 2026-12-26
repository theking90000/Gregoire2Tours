// The polished iron monkey by the town hall door and the bronze figure
// in the courtyard beyond it. Keep their asymmetric poses legible at a distance.
import { cylinder, lathe, merge, prism, repeat, tube } from "../modeling/index.mjs";
import { block, cream, iron, limestone, panel, sides, stone, wood, zinc } from "./masonry.mjs";

function oval(at, radii, color, sides = 6) {
  return lathe([[0, -1], [0.85, -0.5], [1, 0.1], [0.75, 0.68], [0, 1]], { sides, color })
    .scale(radii).translate(at);
}

function limb(path, radius, color) {
  return tube(path, { radius, sides: 6, color });
}

export function monkey() {
  const patina = "hangar.inside";
  const head = merge(
    lathe([[0, -0.047], [0.036, -0.032], [0.058, 0.008], [0.051, 0.043], [0.034, 0.06], [0, 0.065]],
      { sides: 10, color: (_, band) => [wood, wood, patina, "trunk", "trunk"][band] }),
    sides.map((s) => merge(
      oval([s * 0.052, 0.003, -0.001], [0.014, 0.022, 0.012], wood),
      oval([s * 0.021, 0, 0.043], [0.019, 0.02, 0.01], iron),
    )),
    oval([0, -0.028, 0.053], [0.03, 0.024, 0.032], wood, 8),
    oval([0, -0.033, 0.081], [0.011, 0.005, 0.006], iron, 5),
  );
  return merge(
    block(0, 0, -0.049, 0.32, 0.517, 0.097, stone),
    block(0, 0.025, -0.03, 0.33, 0.068, 0.124, limestone),
    block(0, 0.439, -0.019, 0.335, 0.065, 0.126, limestone),
    block(0, 0.056, 0.059, 0.183, 0.03, 0.156, wood),
    oval([0, 0.241, 0.034], [0.108, 0.153, 0.068], patina, 9),
    oval([-0.009, 0.355, 0.048], [0.103, 0.068, 0.064], wood, 7),
    head.rotateY(0.23).translate([-0.029, 0.39, 0.123]),
    // One arm is missing. The other hand rests against the cheek.
    limb([[0.071, 0.364, 0.07], [0.132, 0.28, 0.082], [0.133, 0.264, 0.116],
      [0.088, 0.315, 0.149], [0.048, 0.362, 0.159]], 0.021, wood),
    oval([0.04, 0.36, 0.159], [0.026, 0.014, 0.016], wood, 5),
    sides.map((s) => merge(
      oval([s * 0.053, 0.207, 0.098], [0.033, 0.042, 0.037], wood),
      limb([[s * 0.053, 0.201, 0.099], [s * 0.054, 0.116, 0.078]], 0.024, wood),
      oval([s * 0.053, 0.107, 0.104], [0.029, 0.022, 0.04], wood),
      repeat(3, (i) => panel(s * 0.053 + (i - 1) * 0.011, 0.099, 0.14, 0.003, 0.012, patina)),
    )),
  );
}

function ropieur() {
  const bronze = "farm.fir";
  return merge(
    // The standing leg and the lifted shoe make the figure lean towards the tap.
    limb([[-0.66, 0.17, 0.07], [-0.66, 0.46, 0.13], [-0.6, 0.69, 0.03]], 0.053, bronze),
    limb([[-0.48, 0.68, 0.03], [-0.46, 0.48, -0.01], [-0.46, 0.36, -0.24]], 0.051, bronze),
    oval([-0.65, 0.174, 0.123], [0.076, 0.057, 0.128], iron),
    oval([-0.46, 0.33, -0.23], [0.068, 0.073, 0.117], iron),
    sides.map((s) => cylinder({ at: [-0.56 + s * 0.085, 0.532, 0.04], height: 0.247,
      radius: 0.086, radiusTop: 0.095, color: iron })),
    limb([[-0.55, 0.73, 0.04], [-0.51, 0.894, 0.073], [-0.426, 1.058, 0.128]], 0.153, bronze),
    limb([[-0.438, 1.092, 0.17], [-0.371, 1.19, 0.201]], 0.07, bronze),
    oval([-0.36, 1.254, 0.228], [0.109, 0.131, 0.116], bronze, 8),
    oval([-0.361, 1.336, 0.211], [0.125, 0.075, 0.125], iron, 8),
    oval([-0.349, 1.227, 0.333], [0.019, 0.022, 0.032], bronze),
    sides.map((s) => panel(-0.352 + s * 0.038, 1.253, 0.344, 0.035, 0.011, iron)),
    limb([[-0.39, 1.078, 0.088], [-0.194, 1.182, 0.059], [-0.068, 1.218, 0], [-0.047, 1.008, 0]], 0.045, bronze),
    oval([0.006, 1.01, 0.02], [0.101, 0.039, 0.06], bronze),
    oval([-0.471, 1.061, 0.196], [0.113, 0.086, 0.074], bronze),
    limb([[-0.504, 1.08, 0.19], [-0.484, 0.904, 0.251], [-0.375, 0.726, 0.307],
      [-0.097, 0.719, 0.343]], 0.055, bronze),
    oval([-0.022, 0.729, 0.344], [0.102, 0.041, 0.053], bronze),
  );
}

export function fountain() {
  return merge(
    cylinder({ at: [-0.23, 0, 0.18], radius: 0.998, height: 0.122, color: limestone, sides: 12 })
      .scale([1, 1, 0.87]),
    prism([[-0.181, 0], [0.181, 0], [0.181, 0.919], [0.119, 0.989], [-0.119, 0.989], [-0.181, 0.919]],
      { length: 0.305, color: stone }),
    block(0, 0.75, 0.16, 0.128, 0.103, 0.035, zinc),
    limb([[0, 0.812, 0.149], [0, 0.812, 0.257], [0, 0.747, 0.344]], 0.026, wood),
    block(0, 0.884, 0.158, 0.095, 0.058, 0.027, cream),
    panel(0, 0.891, 0.174, 0.083, 0.041, "coast.red"),
    oval([0, 0.124, 0.446], [0.388, 0.031, 0.316], "water", 10),
    lathe([[0.414, 0.119], [0.414, 0.223], [0.316, 0.223], [0.316, 0.119]], {
      sides: 10, at: [0, 0, 0.458], color: (i) => i % 2 ? stone : limestone,
    }),
    ropieur(),
  );
}

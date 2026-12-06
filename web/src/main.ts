// Web shell entry: picks the WebGPU or WebGL2 build of the game and starts it.
// No game logic lives here: everything past loading happens in the Wasm module.

import type { CreateGame } from "./game-module";

const canvas = document.querySelector<HTMLCanvasElement>("#canvas")!;
const loader = document.querySelector<HTMLElement>("#loader")!;
const status = document.querySelector<HTMLElement>("#loader-status")!;

// Edge-to-edge trials on iOS Safari (C21), compared without rebuilding:
// ?edge=b selects the variant of style.css, and the game logs it.
const edge = new URLSearchParams(location.search).get("edge");
if (edge) {
  document.documentElement.dataset.edge = edge;
}

// The canvas belongs to the game: no context menu (long press on a phone,
// right click), and no pinch zoom on iOS Safari, which ignores
// `user-scalable=no` and sends its own non-standard gesture events. Scrolling
// and double-tap zoom are prevented in style.css (`touch-action: none`), and
// sokol_app cancels the browser's default handling of touches on the canvas.
canvas.addEventListener("contextmenu", (event) => event.preventDefault());
for (const type of ["gesturestart", "gesturechange", "gestureend"]) {
  document.addEventListener(type, (event) => event.preventDefault());
}

async function supportsWebGPU(): Promise<boolean> {
  try {
    return (await navigator.gpu?.requestAdapter()) != null;
  } catch {
    return false;
  }
}

async function loadGame(): Promise<CreateGame> {
  const module = (await supportsWebGPU())
    ? await import("./generated/g2t-webgpu.mjs")
    : await import("./generated/g2t-webgl2.mjs");
  return module.default;
}

async function start(): Promise<void> {
  const createGame = await loadGame();
  await createGame({
    canvas,
    print: (text) => console.log(text),
    printErr: (text) => console.error(text),
  });
  // Gone once faded out: a page-sized element left over the canvas could
  // still make iOS Safari tint its bars with the loader colour.
  loader.addEventListener("transitionend", () => loader.remove(), { once: true });
  loader.classList.add("loader--hidden");
  canvas.focus();
}

start().catch((error: unknown) => {
  console.error(error);
  status.textContent = "Impossible de lancer le jeu sur ce navigateur.";
});

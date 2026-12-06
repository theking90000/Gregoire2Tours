// Web shell entry: picks the WebGPU or WebGL2 build of the game and starts it.
// No game logic lives here: everything past loading happens in the Wasm module.

import type { CreateGame } from "./game-module";

const canvas = document.querySelector<HTMLCanvasElement>("#canvas")!;
const loader = document.querySelector<HTMLElement>("#loader")!;
const status = document.querySelector<HTMLElement>("#loader-status")!;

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
  loader.classList.add("loader--hidden");
  canvas.focus();
}

start().catch((error: unknown) => {
  console.error(error);
  status.textContent = "Impossible de lancer le jeu sur ce navigateur.";
});

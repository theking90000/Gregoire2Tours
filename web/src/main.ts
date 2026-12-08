// Web shell entry: picks the WebGPU or WebGL2 build of the game and starts it.
// No game logic lives here: everything past loading happens in the Wasm module.

import type { CreateGame } from "./game-module";

const canvas = document.querySelector<HTMLCanvasElement>("#canvas")!;
const loader = document.querySelector<HTMLElement>("#loader")!;
const status = document.querySelector<HTMLElement>("#loader-status")!;
const bar = document.querySelector<HTMLElement>(".loader__bar")!;
const fill = document.querySelector<HTMLElement>("#loader-fill")!;
const detail = document.querySelector<HTMLElement>("#loader-detail")!;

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

const params = new URLSearchParams(location.search);

// TEMPORARY (C19 T3, the swipe lag of the installed app on iPhone): fixes
// to try one by one, `?touchfix=prevent,noextra,fixed`. Each adds a
// `touchfix-<name>` class to <html> (style.css); a small menu of links
// switches between them without leaving the installed app. To be removed
// once the cause is known.
//   prevent: cancel every touch's default handling on the whole page;
//   noextra: no canvas taller than the screen (the 4 rem under Safari's
//            toolbar, useless without a toolbar);
//   fixed:   the page pinned in place (position: fixed).
const kTouchFixes = ["prevent", "noextra", "fixed"];
const touchFix = params.get("touchfix");
if (touchFix !== null) {
  const active = touchFix.split(",").filter((name) => kTouchFixes.includes(name));
  for (const name of active) {
    document.documentElement.classList.add(`touchfix-${name}`);
  }
  const menu = document.createElement("nav");
  menu.className = "touchfix";
  if (active.includes("prevent")) {
    const cancel = (event: Event) => {
      if (!menu.contains(event.target as Node)) {
        event.preventDefault();
      }
    };
    for (const type of ["touchstart", "touchmove", "touchend"]) {
      document.addEventListener(type, cancel, { passive: false });
    }
  }
  for (const choice of [[], ...kTouchFixes.map((name) => [name]), kTouchFixes]) {
    const link = document.createElement("a");
    const next = new URLSearchParams(params);
    next.set("touchfix", choice.join(","));
    link.href = `?${next.toString()}`;
    link.textContent = choice.length === 0 ? "aucun" : choice.length > 1 ? "tous" : choice[0];
    if (choice.length === active.length && choice.every((name) => active.includes(name))) {
      link.className = "touchfix__active";
    }
    menu.append(link);
  }
  document.body.append(menu);
}

// `?webgl2` in the URL forces the WebGL2 build, to check it on a browser
// that has WebGPU.
const forceWebGL2 = params.has("webgl2");

// Launch options for the game's main() (app/main.cpp reads and checks them):
// `?start_km=100` starts the flight 100 km from the world's origin;
// `?invincible` lets the plane through everything (contacts are logged);
// `?seed=1234` (or `?seed=0x4d2`) plays that world again (C07);
// `?perf=1` shows the performance counter (C19); `?debug=1` turns on the
// debug keys (C19); `?segment=gate-carrier` plays that segment again and
// again (C19).
const gameArguments: string[] = [];
const startKm = params.get("start_km");
if (startKm !== null) {
  gameArguments.push(`--start-km=${startKm}`);
}
const seed = params.get("seed");
if (seed !== null) {
  gameArguments.push(`--seed=${seed}`);
}
if (params.has("invincible")) {
  gameArguments.push("--invincible");
}
// A debug tool is on with `?name` or `?name=1`, off with `?name=0`.
function flag(name: string): boolean {
  const value = params.get(name);
  return value !== null && value !== "0" && value !== "false";
}
if (flag("perf")) {
  gameArguments.push("--perf");
}
if (flag("debug")) {
  gameArguments.push("--debug");
}
const segment = params.get("segment");
if (segment !== null && segment !== "") {
  gameArguments.push(`--segment=${segment}`);
}

async function loadGame(): Promise<CreateGame> {
  const module = !forceWebGL2 && (await supportsWebGPU())
    ? await import("./generated/g2t-webgpu.mjs")
    : await import("./generated/g2t-webgl2.mjs");
  return module.default;
}

// The game reports the loading of its essential assets
// (engine/platform/src/web/bridge.cpp): the loader stays until it is ready.
interface LoadingDetail {
  progress: number;
  message: string;
}

function showProgress(progress: number): void {
  const percent = Math.round(progress * 100);
  fill.style.transform = `scaleX(${progress})`;
  bar.setAttribute("aria-valuenow", String(percent));
  status.textContent = `Chargement… ${percent} %`;
}

function hideLoader(): void {
  showProgress(1);
  // Gone once faded out: a page-sized element left over the canvas could
  // still make iOS Safari tint its bars with the loader colour.
  loader.addEventListener("transitionend", () => loader.remove(), { once: true });
  loader.classList.add("loader--hidden");
  canvas.focus();
}

function showError(text: string, message = ""): void {
  status.textContent = text;
  detail.textContent = message;
  detail.hidden = message === "";
  bar.hidden = true;
}

window.addEventListener("g2t:loading", (event) => {
  showProgress((event as CustomEvent<LoadingDetail>).detail.progress);
});
window.addEventListener("g2t:ready", hideLoader, { once: true });
window.addEventListener("g2t:error", (event) => {
  showError("Impossible de charger le jeu.", (event as CustomEvent<LoadingDetail>).detail.message);
});

async function start(): Promise<void> {
  const createGame = await loadGame();
  await createGame({
    canvas,
    arguments: gameArguments,
    print: (text) => console.log(text),
    printErr: (text) => console.error(text),
  });
}

start().catch((error: unknown) => {
  console.error(error);
  showError("Impossible de lancer le jeu sur ce navigateur.");
});

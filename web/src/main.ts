// Web shell entry: picks the WebGPU or WebGL2 build of the game and starts it.
// No game logic lives here: everything past loading happens in the Wasm module.

import type { CreateGame, GameOptions } from "./game-module";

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

// The installed app (home screen, `display: standalone`) has no browser
// bars: style.css then keeps the canvas to the screen's height (C19 T3).
const standalone =
  (navigator as Navigator & { standalone?: boolean }).standalone === true ||
  window.matchMedia("(display-mode: standalone)").matches;
document.documentElement.classList.toggle("standalone", standalone);

// `?webgl2` in the URL forces the WebGL2 build, to check it on a browser
// that has WebGPU.
const forceWebGL2 = params.has("webgl2");

// Launch options for the game's main() (app/main.cpp reads and checks them):
// `?start_km=100` starts the flight 100 km from the world's origin;
// `?invincible` lets the plane through everything (contacts are logged);
// `?seed=1234` (or `?seed=0x4d2`) plays that world again (C07);
// `?perf=1` shows the performance counter (C19); `?debug=1` turns on the
// debug keys (C19); `?segment=gate-carrier` plays that segment again and
// again (C19); `?start_time=180` starts each game 180 s into the game's
// progression, its speed and tiers included (C09); `?ambiance=cimes-golden`
// dresses the world with assets/world/ambiances/cimes-golden.json (C16);
// `?shadows=1024` (or 512, 2048, blob, off) sets the sun's shadows (C16 T4);
// `?curve=80,300` the world's curvature: metres down 1 km past its start,
// and its start in metres ahead of the plane (C16 T7); `?bump_at=3,6`
// bumps at 3 and 6 s of flight of each game, without hitting anything, to
// see the fighter jets (C10); `?crash_at=3` crashes at 3 s of flight of each
// game, without hitting anything, to see the explosion (C18); `?bonus=magnet`
// (afterburner, double, super-jump, shield; several: `?bonus=magnet,shield`) starts each
// game with that power-up (C25); `?mute` runs the game without any sound
// (C17); `?engine=0.1` the plane's engine at that level for a try (removed
// by the user: none by default), `?music=0.6` the music at that level (0.65
// by default), `?audio_buffer=2048` with another audio buffer (frames: the
// latency, C17 decision 18); `?save=memory` keeps the save in memory only,
// nothing written in the browser's storage, `?save_dump` logs the save as
// it is at start-up (C30). The options that change the game (start_km,
// start_time, segment, bonus, invincible, bump_at, crash_at, moves, debug) keep
// the save in memory: their games never count (C14 T5).
const gameArguments: string[] = [];
const startKm = params.get("start_km");
if (startKm !== null) {
  gameArguments.push(`--start-km=${startKm}`);
}
const startTime = params.get("start_time");
if (startTime !== null) {
  gameArguments.push(`--start-time=${startTime}`);
}
const seed = params.get("seed");
if (seed !== null) {
  gameArguments.push(`--seed=${seed}`);
}
if (params.has("invincible")) {
  gameArguments.push("--invincible");
}
if (flag("mute")) {
  gameArguments.push("--mute");
}
const engine = params.get("engine");
if (engine !== null && engine !== "") {
  gameArguments.push(`--engine=${engine}`);
}
const music = params.get("music");
if (music !== null && music !== "") {
  gameArguments.push(`--music=${music}`);
}
const audioBuffer = params.get("audio_buffer");
if (audioBuffer !== null && audioBuffer !== "") {
  gameArguments.push(`--audio-buffer=${audioBuffer}`);
}
// `?audio=worklet` (C20 T6, a trial): the mixer on the browser's audio
// thread, in an AudioWorklet, instead of the page's ScriptProcessorNode.
// The game loads the processor and its module from these URLs.
const audioWorklet = params.get("audio") === "worklet";
if (audioWorklet) {
  gameArguments.push("--audio=worklet");
}
async function audioWorkletUrls(): Promise<GameOptions["g2tAudioWorklet"]> {
  if (!audioWorklet) return undefined;
  const [processor, wasm] = await Promise.all([
    // A file of its own (not inlined as a data: URL, which addModule may refuse).
    import("./audio-worklet.js?url&no-inline"),
    import("./generated/g2t-audio.wasm?url"),
  ]);
  return { processor: processor.default, wasm: wasm.default };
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

const shadows = params.get("shadows");
if (shadows !== null && shadows !== "") {
  gameArguments.push(`--shadows=${shadows}`);
}
const curve = params.get("curve");
if (curve !== null && curve !== "") {
  gameArguments.push(`--curve=${curve}`);
}
const bumpAt = params.get("bump_at");
if (bumpAt !== null && bumpAt !== "") {
  gameArguments.push(`--bump-at=${bumpAt}`);
}
const crashAt = params.get("crash_at");
if (crashAt !== null && crashAt !== "") {
  gameArguments.push(`--crash-at=${crashAt}`);
}
// `?moves=updown` (or `?moves=updown@0.5`): up and down without end, with
// no finger on the screen, to measure the moves apart from the swipes (C20
// T2); `?moves=left@2,up@3.5` those moves at those seconds of flight (C18).
const moves = params.get("moves");
if (moves !== null && moves !== "") {
  gameArguments.push(`--moves=${moves}`);
}
// `?quality=low` (medium, high) forces the quality profile, which then
// never drops (C20 T3); without it, chosen for the device.
const quality = params.get("quality");
if (quality !== null && quality !== "") {
  gameArguments.push(`--quality=${quality}`);
}
const bonus = params.get("bonus");
if (bonus !== null && bonus !== "") {
  gameArguments.push(`--bonus=${bonus}`);
}
const save = params.get("save");
if (save !== null && save !== "") {
  gameArguments.push(`--save=${save}`);
}
if (flag("save_dump")) {
  gameArguments.push("--save-dump");
}
const ambiance = params.get("ambiance");
if (ambiance !== null && ambiance !== "") {
  gameArguments.push(`--ambiance=${ambiance}`);
}

interface LoadedGame {
  createGame: CreateGame;
  wasmUrl: string;
}

async function loadGame(): Promise<LoadedGame> {
  const webgpu = !forceWebGL2 && (await supportsWebGPU());
  // Which build runs, in the console: a phone on plain http:// often has no WebGPU.
  console.info(`g2t: ${webgpu ? "WebGPU" : "WebGL2"} build${window.isSecureContext ? "" : " (not a secure context)"}`);
  const [module, wasm] = webgpu
    ? await Promise.all([import("./generated/g2t-webgpu.mjs"), import("./generated/g2t-webgpu.wasm?url")])
    : await Promise.all([import("./generated/g2t-webgl2.mjs"), import("./generated/g2t-webgl2.wasm?url")]);
  return { createGame: module.default, wasmUrl: wasm.default };
}

// The loading bar counts the .wasm's download too (C20 T4): its first
// WASM_SHARE, then the game's essential assets (g2t:loading). About their
// share of the bytes: the .wasm is ~500 KB compressed, the essential
// assets ~300 KB.
const WASM_SHARE = 0.6;

// Downloads and compiles the .wasm for Emscripten (`instantiateWasm`),
// counting the bytes as they arrive, still compiled while downloading.
async function instantiateWasm(url: string, imports: WebAssembly.Imports): Promise<WebAssembly.WebAssemblyInstantiatedSource> {
  const response = await fetch(url, { credentials: "same-origin" });
  if (!response.ok || response.body === null) {
    throw new Error(`${response.status} : ${url}`);
  }
  // The compressed size when the server compresses: the bytes read are more,
  // hence the cap at 1.
  const total = Number(response.headers.get("Content-Length")) || 0;
  let received = 0;
  const counted = response.body.pipeThrough(
    new TransformStream<Uint8Array, Uint8Array>({
      transform(chunk, controller) {
        received += chunk.byteLength;
        if (total > 0) {
          showProgress(WASM_SHARE * Math.min(received / total, 1));
        }
        controller.enqueue(chunk);
      },
    }),
  );
  const wasm = new Response(counted, { headers: { "Content-Type": "application/wasm" } });
  const source =
    typeof WebAssembly.instantiateStreaming === "function"
      ? await WebAssembly.instantiateStreaming(wasm, imports)
      : await WebAssembly.instantiate(await wasm.arrayBuffer(), imports);
  showProgress(WASM_SHARE);
  return source;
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
  showProgress(WASM_SHARE + (1 - WASM_SHARE) * (event as CustomEvent<LoadingDetail>).detail.progress);
});
window.addEventListener("g2t:ready", hideLoader, { once: true });
window.addEventListener("g2t:error", (event) => {
  showError("Impossible de charger le jeu.", (event as CustomEvent<LoadingDetail>).detail.message);
});

async function start(): Promise<void> {
  const [{ createGame, wasmUrl }, worklet] = await Promise.all([loadGame(), audioWorkletUrls()]);
  await createGame({
    canvas,
    g2tAudioWorklet: worklet,
    instantiateWasm: (imports, ready) => {
      instantiateWasm(wasmUrl, imports)
        .then((source) => ready(source.instance, source.module))
        .catch((error: unknown) => {
          console.error(error);
          showError("Impossible de lancer le jeu sur ce navigateur.");
        });
      return {}; // the exports arrive through ready()
    },
    arguments: gameArguments,
    print: (text) => console.log(text),
    printErr: (text) => console.error(text),
  });
}

start().catch((error: unknown) => {
  console.error(error);
  showError("Impossible de lancer le jeu sur ce navigateur.");
});

/**
 * Dev server of the model gallery (`just gallery`). A development tool only:
 * never built, never shipped with the game.
 *
 * - Serves the repository's assets/ under /assets/ (catalog.json, models,
 *   ambiances, font atlases), uncached, so the page always sees the last generation.
 * - Watches the asset tools (tools/assets/**.mjs): on a change it runs the
 *   generation (`bun tools/assets/optimize-models.mjs`, what `just assets`
 *   runs) and tells the page; a failure (budget exceeded, bad setting…) is
 *   shown in the page.
 * - Watches assets/catalog.json, so a `just assets` run by hand reloads the
 *   page's models too.
 * - Serves build/world/ under /world/ (the validator's report, for the
 *   board of segments) and, when a lot of segments changes (tools/world/),
 *   runs `just segments --seeds 100` and tells the page (g2t:segments).
 * - Sounds (C17, /sons.html): when the sound tool changes (tools/audio/),
 *   runs `just sounds` and tells the page (g2t:sounds); serves each OGG
 *   decoded to WAV under /sounds-wav/ (sox), for browsers that cannot
 *   decode Vorbis (older Safari).
 */
import { spawn } from "node:child_process";
import { readFile, stat } from "node:fs/promises";
import { dirname, join, normalize, relative, resolve, sep } from "node:path";
import { fileURLToPath } from "node:url";
import { defineConfig } from "vite";

const here = dirname(fileURLToPath(import.meta.url));
const repo = resolve(here, "../..");
const assets = join(repo, "assets");
const tools = join(repo, "tools/assets");
const worldTools = join(repo, "tools/world");
const worldReport = join(repo, "build/world");
const audioTools = join(repo, "tools/audio");

const TYPES = { ".json": "application/json", ".glb": "model/gltf-binary", ".png": "image/png", ".ogg": "audio/ogg" };

/** Serves `dir` at `/prefix` without caching. */
function serveDir(server, prefix, dir) {
  server.middlewares.use(prefix, async (req, res, next) => {
    const path = normalize(join(dir, decodeURIComponent(req.url.split("?")[0])));
    if (!path.startsWith(dir + sep)) return next();
    try {
      if (!(await stat(path)).isFile()) return next();
      const ext = path.slice(path.lastIndexOf("."));
      res.setHeader("Content-Type", TYPES[ext] ?? "application/octet-stream");
      res.setHeader("Cache-Control", "no-store");
      res.end(await readFile(path));
    } catch {
      next();
    }
  });
}

/** Runs the generation on tool changes, one run at a time, and reports to the page. */
function regenerateOnChange(server) {
  let running = false, again = false, timer = null;
  let failure = null; // the last failed generation, shown to pages opened later
  const send = (data) => server.ws.send({ type: "custom", event: "g2t:build", data });
  server.ws.on("connection", (socket) => {
    if (failure) socket.send(JSON.stringify({ type: "custom", event: "g2t:build", data: failure }));
  });

  const run = () => {
    if (running) {
      again = true;
      return;
    }
    running = true;
    send({ state: "running" });
    const started = Date.now();
    const child = spawn("bun", ["tools/assets/optimize-models.mjs"], { cwd: repo });
    let output = "";
    child.stdout.on("data", (d) => (output += d));
    child.stderr.on("data", (d) => (output += d));
    child.on("close", (code) => {
      running = false;
      const seconds = ((Date.now() - started) / 1000).toFixed(1);
      if (code === 0) {
        server.config.logger.info(`gallery: models regenerated in ${seconds} s`, { timestamp: true });
        failure = null;
        send({ state: "done", seconds });
      } else {
        // The first "error:" line is the readable one (bun prints the stack after it).
        const lines = output.split("\n").map((l) => l.trim()).filter(Boolean);
        const message = lines.find((l) => /^(error|Error)\b/.test(l)) ?? lines.at(-1) ?? `exit code ${code}`;
        server.config.logger.error(`gallery: generation failed: ${message}`, { timestamp: true });
        failure = { state: "failed", message };
        send(failure);
      }
      if (again) {
        again = false;
        run();
      }
    });
  };

  server.watcher.add([tools, join(assets, "catalog.json")]);
  server.watcher.on("change", (file) => {
    const rel = relative(repo, file);
    if (rel === join("assets", "catalog.json")) {
      if (!running) send({ state: "done" });
      return;
    }
    if (!rel.startsWith(join("tools", "assets") + sep) || !rel.endsWith(".mjs")) return;
    if (rel.includes(`${sep}node_modules${sep}`) || rel.includes(`${sep}tests${sep}`)) return;
    clearTimeout(timer);
    timer = setTimeout(run, 150);
  });
}

/** Runs `just segments` (build, check, report) when a lot changes; tells the board. */
function checkSegmentsOnChange(server) {
  let running = false, again = false, timer = null;
  const send = (data) => server.ws.send({ type: "custom", event: "g2t:segments", data });
  const run = () => {
    if (running) {
      again = true;
      return;
    }
    running = true;
    send({ state: "running" });
    const child = spawn("just", ["segments", "--seeds", "100"], { cwd: repo });
    let output = "";
    child.stdout.on("data", (d) => (output += d));
    child.stderr.on("data", (d) => (output += d));
    child.on("close", (code) => {
      running = false;
      const lines = output.split("\n").map((l) => l.trim()).filter(Boolean);
      if (code === 0) {
        server.config.logger.info(`gallery: ${lines.at(-1) ?? "segments checked"}`, { timestamp: true });
        send({ state: "done" });
      } else {
        const message = lines.filter((l) => /error|BLOCKED|world-check:/.test(l)).join("\n") || lines.at(-1);
        server.config.logger.error(`gallery: just segments failed: ${message}`, { timestamp: true });
        send({ state: "failed", message });
      }
      if (again) {
        again = false;
        run();
      }
    });
  };
  server.watcher.add(worldTools);
  server.watcher.on("change", (file) => {
    const rel = relative(worldTools, file);
    if (rel.startsWith("..") || !rel.endsWith(".mjs") || rel.includes("node_modules") || rel.startsWith("tests")) return;
    clearTimeout(timer);
    timer = setTimeout(run, 150);
  });
}

/** /sounds-wav/<name>.wav: assets/sounds/<name>.ogg decoded by sox (what the game will hear). */
function serveDecodedSounds(server) {
  server.middlewares.use("/sounds-wav", (req, res, next) => {
    const name = /^\/([a-z0-9-]+)\.wav$/.exec(req.url.split("?")[0])?.[1];
    if (!name) return next();
    const child = spawn("sox", ["-R", join(assets, "sounds", `${name}.ogg`), "-t", "wav", "-b", "16", "-"]);
    const chunks = [];
    child.stdout.on("data", (d) => chunks.push(d));
    child.on("error", () => next());
    child.on("close", (code) => {
      if (code !== 0) return next();
      res.setHeader("Content-Type", "audio/wav");
      res.setHeader("Cache-Control", "no-store");
      res.end(Buffer.concat(chunks));
    });
  });
}

/** Runs `just sounds` when the sound tool changes, one run at a time; tells the page. */
function rebuildSoundsOnChange(server) {
  let running = false, again = false, timer = null;
  const send = (data) => server.ws.send({ type: "custom", event: "g2t:sounds", data });
  const run = () => {
    if (running) {
      again = true;
      return;
    }
    running = true;
    send({ state: "running" });
    const child = spawn("just", ["sounds"], { cwd: repo });
    let output = "";
    child.stdout.on("data", (d) => (output += d));
    child.stderr.on("data", (d) => (output += d));
    child.on("close", (code) => {
      running = false;
      const lines = output.split("\n").map((l) => l.trim()).filter(Boolean);
      if (code === 0) {
        server.config.logger.info(`gallery: sounds rebuilt, ${lines.at(-1) ?? ""}`, { timestamp: true });
        send({ state: "done" });
      } else {
        const message = lines.find((l) => /^(error|Error)\b/.test(l)) ?? lines.at(-1) ?? `exit code ${code}`;
        server.config.logger.error(`gallery: just sounds failed: ${message}`, { timestamp: true });
        send({ state: "failed", message });
      }
      if (again) {
        again = false;
        run();
      }
    });
  };
  server.watcher.add(audioTools);
  server.watcher.on("change", (file) => {
    const rel = relative(audioTools, file);
    if (rel.startsWith("..") || !rel.endsWith(".mjs") || rel.includes("node_modules") || rel.startsWith("tests")) return;
    clearTimeout(timer);
    timer = setTimeout(run, 150);
  });
}

export default defineConfig({
  root: here,
  clearScreen: false,
  server: {
    port: 5180,
    // The page imports the model list and the palette from tools/assets.
    fs: { allow: [repo] },
  },
  plugins: [
    {
      name: "g2t-gallery",
      configureServer(server) {
        serveDir(server, "/assets", assets);
        serveDir(server, "/world", worldReport);
        regenerateOnChange(server);
        checkSegmentsOnChange(server);
        serveDecodedSounds(server);
        rebuildSoundsOnChange(server);
      },
      // The addresses to open from a phone on the same network.
      transformIndexHtml(html, { server }) {
        const urls = server?.resolvedUrls?.network ?? [];
        const text = urls.length
          ? `Sur un téléphone du même réseau : ${urls.map((u) => `<b>${u}</b>`).join(" ou ")}`
          : "Pas d'adresse réseau trouvée (le serveur n'écoute que sur cet ordinateur).";
        return html.replace('<p class="hint" id="url"></p>', `<p class="hint" id="url">${text}</p>`);
      },
      // Editing a model's source must not reload the page: the generation
      // runs first, then the page reloads its models (g2t:build).
      handleHotUpdate({ file }) {
        if (file.startsWith(tools + sep) || file.startsWith(worldTools + sep) || file.startsWith(audioTools + sep)) return [];
      },
    },
  ],
});

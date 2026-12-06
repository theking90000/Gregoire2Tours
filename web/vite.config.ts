import { createReadStream, cpSync, statSync } from "node:fs";
import { extname, resolve, sep } from "node:path";
import { fileURLToPath } from "node:url";
import { defineConfig, type Plugin } from "vite";

// The game's assets (models, catalog) live in the repository's assets/, next
// to the shell. The game reads them under <base>assets/ (C02, FileLoader).
const GAME_ASSETS = fileURLToPath(new URL("../assets", import.meta.url));

const CONTENT_TYPES: Record<string, string> = {
  ".glb": "model/gltf-binary",
  ".json": "application/json",
  ".webp": "image/webp",
};

// Serves assets/ under <base>assets/ in dev, and copies it into dist/ for a
// release build. A missing file is a real 404: never the page's HTML, which
// the game would take for a model.
function gameAssets(): Plugin {
  let base = "/";
  let outDir = "dist";
  return {
    name: "g2t-game-assets",
    configResolved(config) {
      base = config.base;
      outDir = resolve(config.root, config.build.outDir);
    },
    configureServer(server) {
      const prefix = `${base}assets/`;
      server.middlewares.use((request, response, next) => {
        const url = request.url?.split("?")[0] ?? "";
        if (!url.startsWith(prefix)) return next();
        const path = resolve(GAME_ASSETS, decodeURIComponent(url.slice(prefix.length)));
        const stats = path.startsWith(GAME_ASSETS + sep) ? statSync(path, { throwIfNoEntry: false }) : undefined;
        if (!stats?.isFile()) {
          response.statusCode = 404;
          response.end("Not found");
          return;
        }
        response.setHeader("Content-Type", CONTENT_TYPES[extname(path)] ?? "application/octet-stream");
        response.setHeader("Content-Length", stats.size);
        response.setHeader("Cache-Control", "no-cache");
        createReadStream(path).pipe(response);
      });
    },
    closeBundle() {
      cpSync(GAME_ASSETS, resolve(outDir, "assets"), { recursive: true });
    },
  };
}

export default defineConfig({
  // Set by `just web` / `just build` (G2T_WEB_BASE); must match the base the
  // Wasm build was configured with (engine/platform/CMakeLists.txt).
  base: process.env.G2T_WEB_BASE ?? "/greg/",
  plugins: [gameAssets()],
  build: {
    outDir: "../dist",
    emptyOutDir: true,
    target: "es2022",
  },
  server: {
    // The Wasm build lands in src/generated: reload the page when it changes.
    watch: { ignored: ["!**/src/generated/**"] },
  },
});

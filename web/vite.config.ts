import { createReadStream, cpSync, readdirSync, readFileSync, statSync, writeFileSync } from "node:fs";
import { extname, join, relative, resolve, sep } from "node:path";
import { fileURLToPath } from "node:url";
import basicSsl from "@vitejs/plugin-basic-ssl";
import { defineConfig, type Plugin } from "vite";

// The game's assets (models, catalog) live in the repository's assets/, next
// to the shell. The game reads them under <base>assets/ (C02, FileLoader).
const GAME_ASSETS = fileURLToPath(new URL("../assets", import.meta.url));
// The player's changelog, at the repository's root: the news screen reads
// it as it is (C13 T5) at <base>CHANGELOG.md, next to assets/.
const CHANGELOG = fileURLToPath(new URL("../CHANGELOG.md", import.meta.url));
// The published build (`just build` sets it: `git describe`, « 0.24.0 » or
// « 0.24.0-3-g1a2b3c4 »); unset in dev. A release build puts the game's data
// under <base>v/<build>/ (C34, decision 6: a new version never reads an old
// catalogue kept by a cache), the Wasm builds being configured with that
// folder as their base; it also gets a service worker and version.json.
const BUILD = process.env.G2T_WEB_BUILD ?? "";
const DATA_DIR = BUILD === "" ? "" : `v/${BUILD}/`;
// The service worker's code; the build prepends the build and its files.
const SERVICE_WORKER = fileURLToPath(new URL("src/service-worker.js", import.meta.url));

const CONTENT_TYPES: Record<string, string> = {
  ".glb": "model/gltf-binary",
  ".json": "application/json",
  ".webp": "image/webp",
  ".ogg": "audio/ogg",
  ".md": "text/markdown; charset=utf-8",
};

// Serves assets/ under <base>assets/ and CHANGELOG.md at <base>CHANGELOG.md
// in dev, and copies them into dist/ (under v/<build>/) for a release build.
// A missing file is a real 404: never the page's HTML, which the game would
// take for a model.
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
        let path: string;
        if (url === `${base}CHANGELOG.md`) path = CHANGELOG;
        else if (url.startsWith(prefix)) path = resolve(GAME_ASSETS, decodeURIComponent(url.slice(prefix.length)));
        else return next();
        const stats =
          path === CHANGELOG || path.startsWith(GAME_ASSETS + sep) ? statSync(path, { throwIfNoEntry: false }) : undefined;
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
      cpSync(GAME_ASSETS, resolve(outDir, DATA_DIR, "assets"), { recursive: true });
      cpSync(CHANGELOG, resolve(outDir, DATA_DIR, "CHANGELOG.md"));
    },
  };
}

// Every file of the site under dir, as paths relative to it ("assets/x.js"),
// dot files left out (a stray .DS_Store).
function siteFiles(dir: string): string[] {
  return readdirSync(dir, { recursive: true, withFileTypes: true })
    .filter((entry) => entry.isFile() && !entry.name.startsWith("."))
    .map((entry) => relative(dir, join(entry.parentPath, entry.name)).split(sep).join("/"))
    .sort();
}

// A release build is an installable app that plays offline and updates at
// start-up (C34, decision 7): the page carries its build (meta g2t-build,
// read by main.ts and checked by the service worker), and dist/ gets
// version.json (the published build, asked by main.ts at start-up, never
// cached) and sw.js (web/src/service-worker.js, after the build and the list
// of the site's files with their sizes, for its loading bar). Nothing in dev.
function publication(): Plugin {
  let outDir = "dist";
  let base = "/";
  return {
    name: "g2t-publication",
    apply: () => BUILD !== "",
    configResolved(config) {
      base = config.base;
      outDir = resolve(config.root, config.build.outDir);
    },
    transformIndexHtml() {
      return [{ tag: "meta", attrs: { name: "g2t-build", content: BUILD }, injectTo: "head" }];
    },
    closeBundle: {
      order: "post",
      sequential: true,
      handler() {
        // The installed app's ID is origin-relative. Set it before sw.js records the file size.
        const path = resolve(outDir, "site.webmanifest");
        const manifest = JSON.parse(readFileSync(path, "utf8"));
        if (manifest.id !== base) {
          manifest.id = base;
          writeFileSync(path, JSON.stringify(manifest, null, 4) + "\n");
        }
        const files = siteFiles(outDir).filter((file) => file !== "sw.js" && file !== "version.json");
        const list = files.map((file) => [file, statSync(resolve(outDir, file)).size]);
        const header =
          `// Generated by web/vite.config.ts (publication) from web/src/service-worker.js.\n` +
          `const BUILD = ${JSON.stringify(BUILD)};\n` +
          `const FILES = ${JSON.stringify(list)};\n\n`;
        writeFileSync(resolve(outDir, "sw.js"), header + readFileSync(SERVICE_WORKER, "utf8"));
        writeFileSync(resolve(outDir, "version.json"), `${JSON.stringify({ build: BUILD })}\n`);
      },
    },
  };
}

export default defineConfig({
  // Set by `just web` / `just build` (G2T_WEB_BASE); must match the base the
  // Wasm build was configured with (engine/platform/CMakeLists.txt), plus
  // v/<build>/ for a release build (DATA_DIR).
  base: process.env.G2T_WEB_BASE ?? "/greg/",
  // `just web-https` (G2T_WEB_HTTPS=1): HTTPS with a self-signed certificate,
  // so that a phone on the LAN gets a secure context, hence WebGPU (C20 T1).
  // The phone shows a certificate warning to accept once.
  plugins: [gameAssets(), publication(), ...(process.env.G2T_WEB_HTTPS === "1" ? [basicSsl({ name: "g2t-dev" })] : [])],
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

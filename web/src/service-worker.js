// Service worker of the published site (C34, decision 7): keeps the whole
// installed version to play offline. It never decides to update: at
// start-up, main.ts asks the network for version.json and, when another
// version is published, has this worker's successor installed, then reloads
// (web/src/main.ts, « Update at start-up »). Never in dev.
//
// `just build` (web/vite.config.ts, publication) writes it as dist/sw.js,
// after two constants:
//   BUILD  the build it belongs to (« 0.24.0-3-g1a2b3c4 »),
//   FILES  [path, bytes] of every file of the site, relative to it.
// Each build has its own cache, g2t-<build>, filled whole at install (or the
// install fails and the installed version stays).

/* global BUILD, FILES */
const CACHE_PREFIX = "g2t-";
const CACHE = `${CACHE_PREFIX}${BUILD}`;
const SCOPE = new URL("./", self.location.href);
const PAGE = new URL("index.html", SCOPE).href;
const VERSION = new URL("version.json", SCOPE).href;
// Files whose address changes with their content (Vite's hashed files): an
// older version's copy can be taken as it is, saving the phone's data.
const HASHED = new URL("assets/", SCOPE).href;
// Downloads at once while installing.
const PARALLEL = 6;

self.addEventListener("install", (event) => {
  // Active as soon as it is installed: main.ts only has a new version
  // installed at start-up, before the game runs, and reloads at once. A page
  // still running an older version keeps its files (activate keeps the
  // previous cache).
  event.waitUntil(install().then(() => self.skipWaiting()));
});

self.addEventListener("activate", (event) => {
  event.waitUntil(
    (async () => {
      // Caches are listed in creation order: keep this build's and the one
      // before (a page still running it may yet load a file), drop the rest.
      const others = (await caches.keys()).filter((name) => name.startsWith(CACHE_PREFIX) && name !== CACHE);
      await Promise.all(others.slice(0, -1).map((name) => caches.delete(name)));
      await self.clients.claim();
    })(),
  );
});

self.addEventListener("fetch", (event) => {
  const request = event.request;
  if (request.method !== "GET") return;
  const url = new URL(request.url);
  // version.json always goes to the network (main.ts asks it uncached).
  if (url.origin !== SCOPE.origin || url.href.split("?")[0] === VERSION) return;
  if (request.mode === "navigate" && (url.pathname === SCOPE.pathname || url.href.split("?")[0] === PAGE)) {
    // The page of the installed version, URL parameters (?perf=1) aside.
    event.respondWith(fromCache(PAGE, CACHE).then((page) => page ?? fetch(request)));
    return;
  }
  event.respondWith(fromCache(request).then((response) => response ?? fetch(request)));
});

async function fromCache(request, cacheName) {
  return (await caches.match(request, cacheName === undefined ? undefined : { cacheName })) ?? null;
}

// Fills this build's cache with every file of the site, telling the pages
// how far it is (main.ts shows it on the loading bar).
async function install() {
  const cache = await caches.open(CACHE);
  const total = FILES.reduce((sum, [, bytes]) => sum + bytes, 0);
  let done = 0;
  const queue = [...FILES];
  const worker = async () => {
    for (let file = queue.shift(); file !== undefined; file = queue.shift()) {
      const [path, bytes] = file;
      const url = new URL(path, SCOPE).href;
      const kept = url.startsWith(HASHED) ? await caches.match(url) : undefined;
      if (kept !== undefined) {
        await cache.put(url, kept);
      } else {
        // Revalidated with the server: never a copy the browser kept from an
        // older version (index.html and the icons keep their address).
        const response = await fetch(url, { cache: "no-cache" });
        if (!response.ok) throw new Error(`${response.status} : ${url}`);
        if (url === PAGE) await checkPage(response.clone());
        await cache.put(url, response);
      }
      done += bytes;
      await report(total > 0 ? done / total : 1);
    }
  };
  await Promise.all(Array.from({ length: PARALLEL }, worker));
}

// The page must be this build's: a publication arriving during the install
// would mix two versions in the cache. The install then fails, and the next
// start-up installs the newer version.
async function checkPage(response) {
  const html = await response.text();
  if (!html.includes(`name="g2t-build" content="${BUILD}"`)) {
    throw new Error(`index.html is not build ${BUILD}`);
  }
}

async function report(progress) {
  const pages = await self.clients.matchAll({ type: "window", includeUncontrolled: true });
  for (const page of pages) page.postMessage({ type: "g2t:update", build: BUILD, progress });
}

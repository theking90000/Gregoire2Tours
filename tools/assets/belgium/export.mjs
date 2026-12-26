// A separate collection. Adding entries to the live catalog would also
// allocate silhouettes for them on every device, even outside these cities.
import { mkdir, stat, writeFile } from "node:fs/promises";
import { join } from "node:path";
import { createIO, meshDocument, writeGlb } from "../modeling/glb.mjs";
import { fitModel } from "../scale.mjs";
import { brussels } from "./brussels.mjs";
import { ixelles } from "./ixelles.mjs";
import { mons } from "./mons.mjs";
import { campus } from "./solbosch-campus.mjs";
import { janson } from "./solbosch-janson.mjs";
import { solboschMain } from "./solbosch-main.mjs";
import { solboschSquare } from "./solbosch-square.mjs";
import { solboschTower } from "./solbosch-tower.mjs";
import { atomium, carousel, sign } from "./squares.mjs";
import { station } from "./station.mjs";
import { stop, street } from "./street.mjs";
import { train, tram } from "./transport.mjs";

const groups = {
  mons: [
    ...mons, { id: "carousel", name: "Carrousel de la Grand-Place", build: carousel },
    ...station, { id: "sign", name: "I ♥ MONS", build: sign },
    { id: "local-train", name: "Automotrice à nez jaune", build: train },
  ],
  brussels: [...brussels, { id: "atomium", name: "Atomium", build: atomium }],
  ixelles: [
    ...ixelles, { id: "tram", name: "Tram de Flagey", build: tram },
    { id: "stop", name: "Arrêt du tram", build: stop },
  ],
  solbosch: [
    { id: "building-j", name: "Auditoire Paul-Émile Janson · Bâtiment J", build: janson },
    ...campus, ...solboschMain, ...solboschTower, ...solboschSquare,
  ],
  street,
};

const directory = "assets-src/models/belgium";
const editable = "build/belgium";
const io = createIO();
const catalog = [];
await mkdir(directory, { recursive: true });
await mkdir(editable, { recursive: true });

for (const [area, models] of Object.entries(groups)) {
  for (const { id, name, build } of models) {
    const key = area + "." + id;
    if (!/^[a-z0-9]+(-[a-z0-9]+)*$/.test(id) || catalog.some((m) => m.id === key))
      throw new Error(`Invalid or duplicate model id: ${key}`);
    const path = join(directory, key + ".glb");
    const mesh = build();
    const triangles = mesh.triangleCount;
    const doc = meshDocument(mesh, key);
    // Keep an uncompressed glTF 2.0 copy for editors without meshopt support.
    const raw = join(editable, key + ".glb");
    await io.write(raw, doc);
    await fitModel(io, raw);
    await writeGlb(io, doc, path);
    const { size } = await fitModel(io, path);
    if (!size.every((value) => Number.isFinite(value) && value > 0) || !triangles)
      throw new Error(`${key}: empty or invalid mesh`);
    const { size: bytes } = await stat(path);
    catalog.push({ id: key, name, size: size.map((v) => +v.toFixed(3)), triangles, bytes });
  }
}
await writeFile(join(directory, "index.json"), JSON.stringify(catalog, null, 2) + "\n");
console.log(`${directory}: ${catalog.length} GLBs, ${catalog.reduce((n, m) => n + m.bytes, 0)} bytes`);

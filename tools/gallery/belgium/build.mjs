// The whole board opens directly from disk, including on an offline laptop.
// Keep dependencies, licenses and the actual GLBs together in one local file.
import { mkdir, readFile, writeFile } from "node:fs/promises";

const dir = "assets-src/models/belgium";
const gallery = "tools/gallery/belgium";
const models = JSON.parse(await readFile(dir + "/index.json", "utf8"));
for (const model of models) {
  model.data = await readFile(dir + "/" + model.id + ".glb", "base64");
}

const result = await Bun.build({ entrypoints: [gallery + "/viewer.js"], target: "browser", minify: true });
if (!result.success) throw new AggregateError(result.logs, "Gallery build failed");

const licenses = [
  await readFile("tools/gallery/node_modules/three/LICENSE", "utf8"),
  await readFile("tools/assets/node_modules/meshoptimizer/LICENSE.md", "utf8"),
];
const code = await result.outputs[0].text();
const html = (await readFile(gallery + "/template.html", "utf8"))
  .replace("<!-- licenses -->", () => "<!--\n" + licenses.join("\n") + "\n-->")
  .replace("<!-- models -->", () => JSON.stringify(models).replaceAll("<", "\\u003c"))
  .replace("<!-- viewer -->", () => code.replaceAll("</script", "<\\/script"));
await mkdir("build", { recursive: true });
await writeFile("build/belgium.html", html);
console.log("Open build/belgium.html");

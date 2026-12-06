import { defineConfig } from "vite";

export default defineConfig({
  base: "/greg/",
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

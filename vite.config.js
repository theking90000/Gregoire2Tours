import { defineConfig } from "vite";

export default defineConfig({
  css: {
    preprocessorOptions: {
      scss: {
        additionalData: `@import "./styles/_utils.scss";\n@import "./styles/_config.scss";\n`,
      },
    },
  },
});

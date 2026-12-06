// The Wasm builds in src/generated/ are produced by CMake (`just web` /
// `just build`) and are not versioned: declare them for the type checker.

declare module "*/g2t-webgpu.mjs" {
  const createGame: import("./game-module").CreateGame;
  export default createGame;
}

declare module "*/g2t-webgl2.mjs" {
  const createGame: import("./game-module").CreateGame;
  export default createGame;
}

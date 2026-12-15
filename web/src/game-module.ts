// Shape of the ES6 modules produced by Emscripten (MODULARIZE + EXPORT_ES6,
// EXPORT_NAME=createGame). Only the options the shell uses are listed.

export interface GameOptions {
  canvas: HTMLCanvasElement;
  arguments?: string[]; // passed to main(), after the program's name
  print?: (text: string) => void;
  printErr?: (text: string) => void;
  // Downloads and instantiates the .wasm in place of Emscripten (C20 T4: the
  // loading bar counts its bytes); the instance goes to `ready`.
  instantiateWasm?: (
    imports: WebAssembly.Imports,
    ready: (instance: WebAssembly.Instance, module: WebAssembly.Module) => void,
  ) => object;
}

export type CreateGame = (options: GameOptions) => Promise<unknown>;

// Shape of the ES6 modules produced by Emscripten (MODULARIZE + EXPORT_ES6,
// EXPORT_NAME=createGame). Only the options the shell uses are listed.

export interface GameOptions {
  canvas: HTMLCanvasElement;
  arguments?: string[]; // passed to main(), after the program's name
  print?: (text: string) => void;
  printErr?: (text: string) => void;
}

export type CreateGame = (options: GameOptions) => Promise<unknown>;

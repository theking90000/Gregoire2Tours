/// <reference types="vite/client" />

import type { GameEngine } from "./game/engine";

declare global {
  module globalThis {
    function _onLoad();

    function startGame(): void;
  }
}

export {};

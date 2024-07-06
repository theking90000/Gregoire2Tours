/// <reference types="vite/client" />

declare global {
  module globalThis {
    function _onLoad();

    function startGame(): void;
  }
}

export {};

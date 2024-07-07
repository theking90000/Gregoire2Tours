import { Renderer, WebGLRenderer } from "three";
import { World } from "./world";
import { Listenable } from "./utils";
import { translateKey, translateTouch } from "./input";
import { Hud } from "./hud";

export enum EngineState {
  RUNNING,
  STOPPED,
}

export class GameEngine extends Listenable {
  private renderer: Renderer;

  private _state = EngineState.STOPPED;
  private _world: World | null = null;
  private t0: number = 0;

  private _keys: { [key: string]: number } = {};

  private _tSx: number = 0;
  private _tSy: number = 0;
  private _tSwipe: boolean = false;
  private _tSwipeKey: string | undefined;

  public readonly hud: Hud;

  constructor(element: HTMLCanvasElement) {
    super();
    this.renderer = new WebGLRenderer({ canvas: element });
    this.hud = new Hud(element.parentElement as HTMLDivElement);

    this._resize();
    this.listen(window, "resize", this._resize.bind(this));
    this.listen(window, "keydown", this._onKeyDown.bind(this));
    this.listen(window, "keyup", this._onKeyUp.bind(this));

    this.listen(window, "touchstart", this._onTouchStart.bind(this));
    this.listen(window, "touchend", this._onTouchEnd.bind(this));
    this.listen(window, "touchmove", this._onTouchMove.bind(this));
  }

  private _resize(): void {
    const width = window.innerWidth;
    const height = window.innerHeight;
    //const { width, height } = this.renderer.domElement.getBoundingClientRect();
    this.renderer.setSize(width, height);
    if (this.renderer instanceof WebGLRenderer)
      this.renderer.setPixelRatio(window.devicePixelRatio);
    this._world?.resize(width, height);
  }

  public setWorld(world: World): void {
    world._injectEngine(this);
    this._world = world;
  }

  public start(): void {
    this.t0 = performance.now();

    this._state = EngineState.RUNNING;

    this._render();
  }

  private _render(): void {
    const t = performance.now() - this.t0;

    if (this._world) {
      this._world.tick(t);
      this._world.render(this.renderer);
    }

    if (this._state === EngineState.RUNNING) {
      requestAnimationFrame(this._render.bind(this));
    }
  }

  private _onKeyDown(e: KeyboardEvent): void {
    const key = translateKey(e.code);
    this._keys[key] = performance.now() - this.t0;
  }

  private _onKeyUp(e: KeyboardEvent): void {
    const key = translateKey(e.code);
    delete this._keys[key];
  }

  /** return the time elapsed since keydown else 0 */
  public isKeyDown(key: string): number {
    return this._keys[key] || 0;
  }

  public _onTouchStart(e: TouchEvent): void {
    // gather
    this._tSx = e.touches[0].clientX;
    this._tSy = e.touches[0].clientY;
  }

  public _onTouchMove(e: TouchEvent): void {
    const dx = e.touches[0].clientX - this._tSx;
    const dy = e.touches[0].clientY - this._tSy;
    console.log("move", dx, dy);
    if (Math.abs(dx) >= 50 || Math.abs(dy) >= 50) {
      const key = translateTouch(dx, dy);
      console.log("key", key, dx, dy);
      if (key) {
        this._keys[key] = performance.now() - this.t0;
        this._tSwipeKey = key;
        this._tSwipe = true;
      }
    }
  }

  public _onTouchEnd(e: TouchEvent): void {
    delete this._keys[this._tSwipeKey!];

    this._tSwipe = false;
    this._tSwipeKey = undefined;
  }

  destroy(): void {
    this._state = EngineState.STOPPED;
    this.hud.destroy();
    this.cleanUp();
  }
}

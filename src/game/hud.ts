export class Hud {
  private _elements = new Set<HudElement<HTMLElement>>();
  constructor(protected _container: HTMLElement) {}

  createChild(): HudElement {
    const element = new HudElement(this._container);
    this._elements.add(element);
    return element;
  }

  createCanvas(): HudCanvasElement {
    const element = new HudCanvasElement(this._container);
    this._elements.add(element);
    return element;
  }

  destroy() {
    console.log("destroy", this._elements.size);
    for (const element of this._elements) {
      element.destroy();
    }
    this._elements.clear();
  }
}

type Position = { x: number; y: number };
type Size = { width: number; height: number };

export class HudElement<T extends HTMLElement = HTMLDivElement> extends Hud {
  protected _element: T = null!;
  protected position: Position = { x: 0, y: 0 };
  protected size: Size = { width: 0, height: 0 };

  constructor(_container: HTMLElement) {
    super(_container);
    this.createElement();
    this._container.appendChild(this._element);
  }

  destroy(): void {
    super.destroy();
    this._element.remove();
  }

  protected createElement() {
    // @ts-ignore
    this._element = document.createElement("div");
  }

  setSize(width: number, height: number) {
    this.size = { width, height };
    this.updateStyle();
  }

  setPosition(x: number, y: number) {
    this.position = { x, y };
    this.updateStyle();
  }

  public updateStyle() {
    this._element.style.position = "absolute";
    this._element.style.top = `${this.position.y}px`;
    if (this.position.x < 0) {
      this._element.style.right = `${-this.position.x}px`;
      this._element.style.left = "auto";
    } else {
      this._element.style.left = `${this.position.x}px`;
      this._element.style.right = "auto";
    }
    this._element.style.width = `${this.size.width}px`;
    this._element.style.height = `${this.size.height}px`;
    this._element.style.display = "flex";
    this._element.style.justifyContent = "center";
    this._element.style.alignItems = "center";
    this._element.style.zIndex = "100";
  }

  public setText(text: string) {
    if (this._element.innerText === text) return;
    this._element.innerText = text;
  }

  public style(style: Partial<CSSStyleDeclaration>) {
    Object.assign(this._element.style, style);
  }
}

export class HudCanvasElement extends HudElement<HTMLCanvasElement> {
  private _context: CanvasRenderingContext2D = null!;

  protected createElement(): void {
    console.log("createElement", this);
    this._element = document.createElement("canvas");
    // // @ts-ignore
    // this._element = this._canvas;

    this._context = this._element.getContext("2d") as CanvasRenderingContext2D;
    console.log("createElement", this._context);
  }

  public updateStyle(): void {
    super.updateStyle();
    console.log("updateStyle", this);
    if (!this.size.width || !this.size.height) return;
    this._element.width = this.size.width;
    this._element.height = this.size.height;
  }

  public render(
    render?: (context: CanvasRenderingContext2D, size: Size) => void
  ) {
    if (!this._context) {
      this._context = this._element.getContext(
        "2d"
      ) as CanvasRenderingContext2D;
    }

    this._context.clearRect(0, 0, this.size.width, this.size.height);
    render?.(this._context, this.size);
  }
}

export type AnimateFn = ReturnType<typeof AnimateGif>;

export function AnimateGif(frameTemplate: string, count: number, fps: number) {
  const frameCache = new Map<number, HTMLImageElement>();
  let lastSuccessImg: HTMLImageElement | undefined = undefined;

  return (t: number) => {
    const frame = 1 + (Math.floor((fps * t) / 1000) % count);
    let img = frameCache.get(frame);
    if (!img) {
      const nImg = new Image();
      nImg.src = frameTemplate.replace("%d", frame.toString());
      nImg.onload = () => {
        lastSuccessImg = nImg;
      };
      frameCache.set(frame, nImg);
      img = lastSuccessImg ? lastSuccessImg : nImg;
    }

    return (context: CanvasRenderingContext2D, size: Size) => {
      context.fillStyle = "red";
      context.rect(0, 0, size.width, size.height);
      context.drawImage(
        img as HTMLImageElement,
        0,
        0,
        img.width,
        img.height,

        0,
        0,
        size.width,
        size.height
      );
    };
  };
}

export class Hud {
  private _elements = new Set<HudElement>();
  constructor(protected _container: HTMLElement) {}

  createChild(): HudElement {
    const element = new HudElement(this._container);
    this._elements.add(element);
    return element;
  }
}

type Position = { x: number; y: number };
type Size = { width: number; height: number };

export class HudElement extends Hud {
  private _element: HTMLDivElement;
  private position: Position = { x: 0, y: 0 };
  private size: Size = { width: 0, height: 0 };

  constructor(_container: HTMLElement) {
    super(_container);
    this._element = document.createElement("div");
    this._container.appendChild(this._element);
    this.updateStyle();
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
    this._element.innerText = text;
  }

  public style(style: Partial<CSSStyleDeclaration>) {
    Object.assign(this._element.style, style);
  }
}

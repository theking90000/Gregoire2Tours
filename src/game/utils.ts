type Callback<T = void> = (t: T) => void;

export class Cleanable {
  private _clean: Callback[] = [];

  protected onCleanUp(callback: Callback): void {
    this._clean.push(callback);
  }

  protected cleanUp(): void {
    for (const callback of this._clean) {
      callback();
    }
    this._clean = [];
  }
}

interface EventSubscriber<A extends any, B extends any> {
  addEventListener: (type: A, listener: B | any) => void;
  removeEventListener: (type: A, listener: B | any) => void;
}

export class Listenable extends Cleanable {
  protected listen<A, B, X extends EventSubscriber<A, B>>(e: X, k: A, cb: B) {
    e.addEventListener(k, cb);

    this.onCleanUp(() => {
      e.removeEventListener(k, cb);
    });
  }
}

/**
 * Manage the load management of the game
 */

export interface Resource<T> {
  loaded: boolean;
  loading: boolean;
  onLoad: (q: (t: T) => void) => void;
  load: () => Promise<T>;
  value: T | null;
}

export type ResourceLoader<T = any> = () => Promise<T>;

let ResourceInfo = {
  loading: 0,
  loaded: 0,
  total: 0,
  ready: false,
};
const ResourceInfoQ: ((t: typeof ResourceInfo) => void)[] = [];

export function onResourceInfoUpdate(q: (t: typeof ResourceInfo) => void) {
  q(ResourceInfo);
  ResourceInfoQ.push(q);
}

function createResource<T>(load: ResourceLoader<T>): Resource<T> {
  const q: ((t: T) => void)[] = [];

  ResourceInfo.loading++;
  ResourceInfo.total++;
  ResourceInfoQ.forEach((r) => r(ResourceInfo));

  q.push(() => {
    ResourceInfo.loaded++;
    ResourceInfo.loading--;
    if (ResourceInfo.loaded === ResourceInfo.loading) {
      ResourceInfo.ready = true;
    }
    ResourceInfoQ.forEach((r) => r(ResourceInfo));
  });

  return {
    loaded: false,
    loading: false,
    value: null,
    onLoad: function (r) {
      this.loaded ? r(this.value!) : q.push(r);
    },
    load: function () {
      this.loading = true;
      return load().then((a) => {
        this.loaded = true;
        this.value = a;
        q.forEach((r) => r(a));
        return a;
      });
    },
  };
}

let resourceLock: () => void;
let concurrency = 0;
let wakeUp: (() => void) | null = null;
const ResourceQueue: Resource<any>[] = [
  createResource(() => new Promise<void>((r) => (resourceLock = r))),
];

export function pushResource<T>(load: ResourceLoader<T>): Resource<T> {
  const resource = createResource(load);
  ResourceQueue.push(resource);
  if (wakeUp) wakeUp();
  return resource;
}

export function releaseLock() {
  resourceLock?.();
}

export function startLoading(maxConcurrency: number) {
  function next() {
    if (concurrency >= maxConcurrency) return;

    const resource = ResourceQueue.shift();
    if (!resource) return;
    concurrency++;
    resource.load().then(() => {
      concurrency--;
      next();
    });
  }

  next();
  wakeUp = next;
}

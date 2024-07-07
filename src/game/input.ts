const KeyBindings = {
  KeyW: "FORWARD",
  KeyS: "BACKWARD",
  KeyA: "LEFT",
  KeyD: "RIGHT",

  ArrowUp: "FORWARD",
  ArrowDown: "BACKWARD",
  ArrowLeft: "LEFT",
  ArrowRight: "RIGHT",
} as const;

export function translateKey(key: string): string {
  return key in KeyBindings
    ? (KeyBindings[key as keyof typeof KeyBindings] as string)
    : key;
}

export function translateTouch(dx: number, dy: number): string | undefined {
  if (Math.abs(dx) > Math.abs(dy)) {
    if (dx > 50) {
      return "RIGHT";
    } else if (dx < -50) {
      return "LEFT";
    }
  } else {
    if (dy > 50) {
      return "BACKWARD";
    } else if (dy < -50) {
      return "FORWARD";
    }
  }
  return undefined;
}

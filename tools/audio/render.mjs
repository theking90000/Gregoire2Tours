/** Renders a sound of the list (sounds.mjs) to channels of floats at SAMPLE_RATE. */
import { readFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { MUSIC_SOURCES } from "./sounds.mjs";
import { SAMPLE_RATE, renderEffect, renderSteadyLoop } from "./synth.mjs";
import { decodeWav } from "./wav.mjs";

const repo = resolve(dirname(fileURLToPath(import.meta.url)), "../..");

/** The user's WAV of a music (C17 decision 15), in the repository. */
export const sourceOf = (sound) => join(repo, MUSIC_SOURCES, sound.source);

export function renderSound(sound) {
  switch (sound.kind) {
    case "effect": return renderEffect(sound);
    case "loop": return renderSteadyLoop(sound);
    case "music": {
      const wav = decodeWav(readFileSync(sourceOf(sound)));
      if (wav.sampleRate !== SAMPLE_RATE) throw new Error(`${sound.id}: ${sound.source} is at ${wav.sampleRate} Hz, not ${SAMPLE_RATE}`);
      return wav.channels;
    }
    default: throw new Error(`${sound.id}: unknown kind ${sound.kind}`);
  }
}

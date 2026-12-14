/** Renders a sound of the list (sounds.mjs) to channels of floats at SAMPLE_RATE. */
import { renderSong } from "./sequencer.mjs";
import { renderEffect, renderSteadyLoop } from "./synth.mjs";

export function renderSound(sound) {
  switch (sound.kind) {
    case "effect": return renderEffect(sound);
    case "loop": return renderSteadyLoop(sound);
    case "music": return renderSong(sound.song);
    default: throw new Error(`${sound.id}: unknown kind ${sound.kind}`);
  }
}

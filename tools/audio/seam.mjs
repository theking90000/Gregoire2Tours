/**
 * How much a loop jumps where its end meets its start: the step from its
 * last sample to its first, over the largest step among the samples around
 * the seam (on both sides). About 1 or less: the loop runs on unnoticed;
 * far more: a click at every turn.
 */
export function seamJump(channels, around = 64) {
  let worst = 0;
  for (const c of channels) {
    const n = c.length;
    const at = (i) => c[((i % n) + n) % n];
    let local = 1e-4; // silence on both sides: any jump counts
    for (let i = -around; i < around; i++) if (i !== -1) local = Math.max(local, Math.abs(at(i + 1) - at(i)));
    worst = Math.max(worst, Math.abs(at(0) - at(-1)) / local);
  }
  return worst;
}

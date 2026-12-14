/**
 * 16-bit PCM WAV, written and read without a dependency. Samples are rounded
 * (no dither): the same samples always give the same bytes.
 */

/** WAV bytes of channels of floats in [-1, 1] (interleaved on write). */
export function encodeWav(channels, sampleRate) {
  const frames = channels[0].length, count = channels.length;
  const bytes = new Uint8Array(44 + frames * count * 2);
  const view = new DataView(bytes.buffer);
  const text = (offset, s) => [...s].forEach((ch, i) => view.setUint8(offset + i, ch.charCodeAt(0)));
  text(0, "RIFF");
  view.setUint32(4, 36 + frames * count * 2, true);
  text(8, "WAVE");
  text(12, "fmt ");
  view.setUint32(16, 16, true);
  view.setUint16(20, 1, true); // PCM
  view.setUint16(22, count, true);
  view.setUint32(24, sampleRate, true);
  view.setUint32(28, sampleRate * count * 2, true);
  view.setUint16(32, count * 2, true);
  view.setUint16(34, 16, true);
  text(36, "data");
  view.setUint32(40, frames * count * 2, true);
  for (let i = 0; i < frames; i++)
    for (let c = 0; c < count; c++) {
      const x = Math.max(-1, Math.min(1, channels[c][i]));
      view.setInt16(44 + (i * count + c) * 2, Math.round(x * 32767), true);
    }
  return bytes;
}

/** Channels of floats, sample rate and frame count of a 16-bit PCM WAV. */
export function decodeWav(bytes) {
  const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  const tag = (offset) => String.fromCharCode(...bytes.subarray(offset, offset + 4));
  if (tag(0) !== "RIFF" || tag(8) !== "WAVE") throw new Error("not a WAV file");
  let offset = 12, format = null;
  while (offset + 8 <= bytes.length) {
    const id = tag(offset), size = view.getUint32(offset + 4, true);
    if (id === "fmt ") format = { count: view.getUint16(offset + 10, true), sampleRate: view.getUint32(offset + 12, true), bits: view.getUint16(offset + 22, true) };
    if (id === "data") {
      if (!format || format.bits !== 16) throw new Error("only 16-bit PCM WAV");
      const frames = size / (2 * format.count);
      const channels = Array.from({ length: format.count }, () => new Float32Array(frames));
      for (let i = 0; i < frames; i++)
        for (let c = 0; c < format.count; c++) channels[c][i] = view.getInt16(offset + 8 + (i * format.count + c) * 2, true) / 32767;
      return { channels, sampleRate: format.sampleRate, frames };
    }
    offset += 8 + size + (size & 1);
  }
  throw new Error("no data in WAV file");
}

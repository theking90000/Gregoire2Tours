/**
 * Grayscale PNG (8 bits, one channel), written and read without a
 * dependency: the font atlases (stb_image reads them in the game). Each row
 * takes the filter with the smallest sum of absolute bytes, then zlib at
 * level 9 with no timestamp: the same pixels always give the same file.
 */
import { deflateSync, inflateSync } from "node:zlib";

const CRC_TABLE = Array.from({ length: 256 }, (_, n) => {
  let c = n;
  for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1;
  return c >>> 0;
});

function crc32(bytes) {
  let c = 0xffffffff;
  for (const b of bytes) c = CRC_TABLE[(c ^ b) & 0xff] ^ (c >>> 8);
  return (c ^ 0xffffffff) >>> 0;
}

function chunk(type, data) {
  const out = new Uint8Array(12 + data.length);
  const view = new DataView(out.buffer);
  view.setUint32(0, data.length);
  out.set(new TextEncoder().encode(type), 4);
  out.set(data, 8);
  view.setUint32(8 + data.length, crc32(out.subarray(4, 8 + data.length)));
  return out;
}

const paeth = (a, b, c) => {
  const p = a + b - c, pa = Math.abs(p - a), pb = Math.abs(p - b), pc = Math.abs(p - c);
  return pa <= pb && pa <= pc ? a : pb <= pc ? b : c;
};

/** A filtered row: the filter byte then the row, `prior` the unfiltered row above (zeros for the first). */
function filterRow(row, prior) {
  let best = null, bestCost = Infinity;
  for (let type = 0; type < 5; type++) {
    const out = new Uint8Array(row.length + 1);
    out[0] = type;
    let cost = 0;
    for (let i = 0; i < row.length; i++) {
      const a = i ? row[i - 1] : 0, b = prior[i], c = i ? prior[i - 1] : 0;
      const predictor = [0, a, b, (a + b) >> 1, paeth(a, b, c)][type];
      const value = (row[i] - predictor) & 0xff;
      out[i + 1] = value;
      cost += value < 128 ? value : 256 - value;
    }
    if (cost < bestCost) [best, bestCost] = [out, cost];
  }
  return best;
}

/** PNG bytes of a width × height grayscale image (`pixels`, rows from the top). */
export function encodeGray(pixels, width, height) {
  const header = new Uint8Array(13);
  const view = new DataView(header.buffer);
  view.setUint32(0, width);
  view.setUint32(4, height);
  header.set([8, 0, 0, 0, 0], 8); // 8 bits, grayscale, deflate, adaptive filters, no interlace
  const raw = new Uint8Array(height * (width + 1));
  let prior = new Uint8Array(width);
  for (let y = 0; y < height; y++) {
    const row = pixels.subarray(y * width, (y + 1) * width);
    raw.set(filterRow(row, prior), y * (width + 1));
    prior = row;
  }
  const parts = [
    new Uint8Array([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a]),
    chunk("IHDR", header),
    chunk("IDAT", new Uint8Array(deflateSync(raw, { level: 9 }))),
    chunk("IEND", new Uint8Array(0)),
  ];
  const out = new Uint8Array(parts.reduce((n, p) => n + p.length, 0));
  let offset = 0;
  for (const p of parts) {
    out.set(p, offset);
    offset += p.length;
  }
  return out;
}

/** { width, height, pixels } of a PNG written by encodeGray (8-bit grayscale, one IDAT or more). */
export function decodeGray(bytes) {
  const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  let offset = 8, width = 0, height = 0;
  const data = [];
  while (offset < bytes.length) {
    const length = view.getUint32(offset);
    const type = new TextDecoder().decode(bytes.subarray(offset + 4, offset + 8));
    const body = bytes.subarray(offset + 8, offset + 8 + length);
    if (type === "IHDR") {
      width = view.getUint32(offset + 8);
      height = view.getUint32(offset + 12);
      if (body[8] !== 8 || body[9] !== 0) throw new Error("decodeGray: not an 8-bit grayscale PNG");
    } else if (type === "IDAT") data.push(body);
    offset += 12 + length;
  }
  const raw = new Uint8Array(inflateSync(Buffer.concat(data)));
  const pixels = new Uint8Array(width * height);
  for (let y = 0; y < height; y++) {
    const type = raw[y * (width + 1)];
    for (let i = 0; i < width; i++) {
      const a = i ? pixels[y * width + i - 1] : 0, b = y ? pixels[(y - 1) * width + i] : 0;
      const c = i && y ? pixels[(y - 1) * width + i - 1] : 0;
      const predictor = [0, a, b, (a + b) >> 1, paeth(a, b, c)][type];
      pixels[y * width + i] = (raw[y * (width + 1) + 1 + i] + predictor) & 0xff;
    }
  }
  return { width, height, pixels };
}

/**
 * The game's sound files for the gallery's pages (C17, C37): a sound of
 * tools/audio/sounds.mjs read from assets/sounds/ and decoded, through the
 * dev server's WAV (/sounds-wav/) when the browser cannot decode Vorbis.
 */
import { fileOf } from "../audio/sounds.mjs";

// Decoding needs no user gesture with an offline context.
const decoder = new OfflineAudioContext(2, 1, 44100);

/** The file's bytes and its decoded buffer: { bytes, buffer, fallback (decoded by the server) }. */
export async function loadSound(sound) {
  const name = fileOf(sound.id);
  const response = await fetch(`/assets/sounds/${name}`, { cache: "no-store" });
  if (!response.ok) throw new Error(`${name} : ${response.status} (lancer just sounds)`);
  const bytes = await response.arrayBuffer();
  try {
    return { bytes: bytes.byteLength, buffer: await decoder.decodeAudioData(bytes.slice(0)), fallback: false };
  } catch {
    const wav = await fetch(`/sounds-wav/${name.replace(/\.ogg$/, ".wav")}`, { cache: "no-store" });
    if (!wav.ok) throw new Error(`${name} : ce navigateur ne lit pas l'OGG et le serveur n'a pas pu le décoder`);
    return { bytes: bytes.byteLength, buffer: await decoder.decodeAudioData(await wav.arrayBuffer()), fallback: true };
  }
}

/**
 * The sounds page of the gallery (C17, /sons.html): every sound of
 * tools/audio/sounds.mjs, read from the game's OGG files (assets/sounds/),
 * with its usage, length, weight and a play button; loops (engine,
 * afterburner, music) play looped (the synthesised ones with a pitch slider:
 * the game moves it), and "Couture" starts 3 s before their end to hear the seam.
 * Browsers that cannot decode Vorbis get the same file decoded by the dev
 * server (/sounds-wav/). The race and the chase layer also play together,
 * in phase, as the game will (C17 decision 16). C37: the end of the game's
 * score counting (sfx.tally, higher and higher) and the whole end of a game
 * that celebrates everything, on the mock-up's timing (overPlan, menus.js).
 */
import { BEAT_FRAMES, SOUNDS, coinPitch, fileOf } from "../audio/sounds.mjs";
import { overPlan } from "./menus.js";
import { loadSound as load } from "./sound-files.js";

const BUDGET = 1024 * 1024; // C17: under 1 MB in all
const SEAM_LEAD = 3; // seconds before the end, to hear the seam

const number = (x, digits = 1) => x.toLocaleString("fr-FR", { minimumFractionDigits: digits, maximumFractionDigits: digits });
const kb = (bytes) => `${number(bytes / 1024)} Ko`;
const status = document.querySelector("#status");
const gameVolume = document.querySelector("#game-volume");

// Playing waits for the first touch.
let context = null;
function audio() {
  context ??= new AudioContext();
  if (context.state === "suspended") context.resume();
  return context;
}

const voices = new Set(); // every playing source, to stop them all

/** Plays a buffer now (or `when` s later), at the game's volume if asked. */
function play(sound, buffer, { rate = 1, loop = false, offset = 0, when = 0 } = {}) {
  const ctx = audio();
  const source = ctx.createBufferSource();
  source.buffer = buffer;
  source.loop = loop;
  source.playbackRate.value = rate;
  const gain = ctx.createGain();
  gain.gain.value = gameVolume.checked ? sound.volume : 1;
  source.connect(gain).connect(ctx.destination);
  source.start(ctx.currentTime + when, offset);
  const voice = { source, gain, sound, startedAt: ctx.currentTime + when, offset };
  voices.add(voice);
  source.onended = () => voices.delete(voice);
  return voice;
}

function stop(voice) {
  if (!voice) return;
  try {
    voice.source.stop();
  } catch {
    // already stopped
  }
  voices.delete(voice);
}

gameVolume.addEventListener("change", () => {
  for (const v of voices) v.gain.gain.value = gameVolume.checked ? v.sound.volume : 1;
});

const element = (tag, props = {}, ...children) => {
  const e = Object.assign(document.createElement(tag), props);
  e.append(...children);
  return e;
};
const button = (text, onClick, className = "") => element("button", { type: "button", textContent: text, className, onclick: onClick });

const loopCards = []; // { voice(), bar, buffer, rate() } to draw the position of each loop

function card(sound, { bytes, buffer, fallback }) {
  const seconds = buffer.length / buffer.sampleRate;
  const channels = sound.kind === "music" ? "stéréo" : "mono";
  const facts = [
    `${number(seconds, 2)} s`, channels, kb(bytes), `volume prévu ${number(sound.volume, 2)}`, fileOf(sound.id),
    ...(fallback ? ["(décodé par le serveur : ce navigateur ne lit pas l'OGG)"] : []),
  ].join(" · ");
  const buttons = element("div", { className: "buttons" });
  const root = element("article", { className: "card" },
    element("div", { className: "name", textContent: sound.id }),
    element("div", { className: "usage", textContent: sound.usage }),
    element("div", { className: "facts", textContent: facts }),
    buttons);

  if (sound.kind === "effect") {
    buttons.append(button("▶ Écouter", () => play(sound, buffer), "primary"));
    if (sound.id === "sfx.tally") {
      // As the end of the game plays it (C37): faster then slower, higher and higher.
      buttons.append(button("Score qui compte", () => {
        for (const cue of overPlan({ score: 1, coins: 0 }).cues) play(sound, buffer, { rate: cue.pitch, when: cue.at });
      }));
    }
    if (sound.id === "sfx.coin") {
      buttons.append(button("File de 8 pièces", () => {
        for (let i = 0; i < 8; i++) play(sound, buffer, { rate: coinPitch(i), when: i * 0.15 });
      }));
    }
    return root;
  }

  // Loops: start / stop, the seam, the position, and the pitch the game
  // moves (the engine's with the speed, the afterburner's with the climb).
  let voice = null, rate = 1;
  const toggle = button("▶ En boucle", () => start(0), "primary");
  const start = (offset) => {
    stop(voice);
    voice = play(sound, buffer, { loop: true, offset, rate });
    toggle.textContent = "■ Arrêter";
    toggle.onclick = () => {
      stop(voice);
      voice = null;
      toggle.textContent = "▶ En boucle";
      toggle.onclick = () => start(0);
    };
  };
  buttons.append(toggle, button(`Couture (${SEAM_LEAD} s avant la fin)`, () => start(Math.max(0, seconds - SEAM_LEAD))));
  if (sound.kind === "loop") {
    const value = element("span", { textContent: "× 1,00" });
    const slider = element("input", { type: "range", min: "0.6", max: "1.8", step: "0.01", value: "1" });
    slider.oninput = () => {
      rate = Number(slider.value);
      value.textContent = `× ${number(rate, 2)}`;
      if (voice) voice.source.playbackRate.value = rate;
    };
    buttons.append(element("label", {}, "Vitesse (hauteur)", slider, value));
  }
  const bar = element("div");
  root.append(element("div", { className: "bar" }, bar));
  loopCards.push({ voice: () => voice, bar, seconds, rate: () => rate });
  return root;
}

/**
 * The race and its chase layer started together, looped (three chase turns
 * per race turn), and the chase faded in and out over two beats with the
 * gains of the spec (C17 decision 16): race × (1 − 0.28 j), chase × j.
 */
function chaseCard(race, chase) {
  const ramp = (2 * BEAT_FRAMES) / 44100;
  let pair = null, j = 0;
  const level = (sound) => (gameVolume.checked ? sound.volume : 1);
  const toggle = button("▶ Course + poursuite, en phase", () => start(), "primary");
  const layer = button("Poursuite : non", () => {
    j = 1 - j;
    layer.textContent = `Poursuite : ${j ? "oui" : "non"}`;
    layer.className = j ? "on" : "";
    if (!pair) return;
    const now = context.currentTime;
    for (const [voice, gain] of [[pair[0], level(race.sound) * (1 - 0.28 * j)], [pair[1], level(chase.sound) * j]]) {
      voice.gain.gain.cancelScheduledValues(now);
      voice.gain.gain.setValueAtTime(voice.gain.gain.value, now); // from where it is, never from an end
      voice.gain.gain.linearRampToValueAtTime(gain, now + ramp);
    }
  });
  const start = () => {
    audio();
    const when = 0.05; // the same instant for both
    pair = [play(race.sound, race.buffer, { loop: true, when }), play(chase.sound, chase.buffer, { loop: true, when })];
    pair[0].gain.gain.value = level(race.sound) * (1 - 0.28 * j);
    pair[1].gain.gain.value = level(chase.sound) * j;
    toggle.textContent = "■ Arrêter";
    toggle.onclick = () => {
      pair.forEach(stop);
      pair = null;
      toggle.textContent = "▶ Course + poursuite, en phase";
      toggle.onclick = start;
    };
  };
  return element("article", { className: "card" },
    element("div", { className: "name", textContent: "music.race + music.jet-chase" }),
    element("div", { className: "usage", textContent: "La partie et sa couche de poursuite, lancées au même instant comme dans le jeu ; « Poursuite » fait entrer ou sortir la couche sur deux temps (0,83 s)." }),
    element("div", { className: "buttons" }, toggle, layer));
}

/**
 * C37: the end of a game that celebrates everything (a record, three
 * missions, the daily challenge, a series ended), its sounds on the
 * mock-up's timing (overPlan of menus.js; the page « Interface »,
 * ?celebrate=over, shows the same).
 */
function celebrationCard(loaded) {
  const values = { score: 48210, coins: 127, previousBest: 18250, newBest: true, missions: { done: ["a", "b", "c"], challenge: 250, series: 5, coins: 0 } };
  const run = () => {
    for (const cue of overPlan(values).cues) {
      const found = loaded(cue.sound);
      if (found) play(found.sound, found.buffer, { rate: cue.pitch, when: cue.at });
    }
  };
  return element("article", { className: "card" },
    element("div", { className: "name", textContent: "Fin de partie fêtée (C37)" }),
    element("div", { className: "usage", textContent: "Toute la suite d'une fin de partie qui fête tout (record, trois missions, défi du jour, série finie), au rythme de la maquette : le score qui compte, les pièces, le record, les étoiles, le défi, la fanfare de la série." }),
    element("div", { className: "buttons" }, button("▶ Écouter la suite", run, "primary")));
}

// The position of each looping sound (approximate for the engine when its pitch changes).
function drawPositions() {
  for (const c of loopCards) {
    const v = c.voice();
    const at = v && context ? (((context.currentTime - v.startedAt) * c.rate() + v.offset) % c.seconds + c.seconds) % c.seconds : 0;
    c.bar.style.width = `${(100 * at) / c.seconds}%`;
  }
  requestAnimationFrame(drawPositions);
}

document.querySelector("#stop-all").onclick = () => {
  for (const v of [...voices]) stop(v);
  for (const b of document.querySelectorAll("button")) if (b.textContent === "■ Arrêter") b.click();
};

async function main() {
  const results = await Promise.allSettled(SOUNDS.map(load));
  let total = 0;
  const failures = [];
  SOUNDS.forEach((sound, i) => {
    const r = results[i];
    const list = document.querySelector(sound.kind === "effect" ? "#effects" : "#loops");
    if (r.status === "rejected") {
      failures.push(`${sound.id} : ${r.reason.message}`);
      list.append(element("article", { className: "card" }, element("div", { className: "name", textContent: sound.id }), element("div", { className: "error", textContent: r.reason.message })));
      return;
    }
    total += r.value.bytes;
    list.append(card(sound, r.value));
  });
  const loaded = (id) => {
    const i = SOUNDS.findIndex((s) => s.id === id);
    return results[i]?.status === "fulfilled" ? { sound: SOUNDS[i], buffer: results[i].value.buffer } : null;
  };
  const race = loaded("music.race"), chase = loaded("music.jet-chase");
  if (race && chase) document.querySelector("#loops").append(chaseCard(race, chase));
  document.querySelector("#effects").append(celebrationCard(loaded));
  const totalLine = document.querySelector("#total");
  totalLine.className = `hint total${total > BUDGET ? " over" : ""}`;
  totalLine.textContent = `Poids total : ${kb(total)} pour ${SOUNDS.length} sons (cible < ${kb(BUDGET)}, soit 1 Mo).`;
  if (failures.length) {
    status.className = "failed";
    status.textContent = failures.join("\n");
  }
  requestAnimationFrame(drawPositions);
}

// `just gallery` rebuilds the sounds when tools/audio/ changes, then the page reloads them.
import.meta.hot?.on("g2t:sounds", ({ state, message }) => {
  status.className = state === "failed" ? "failed" : "";
  if (state === "running") status.textContent = "Fabrication des sons (just sounds)…";
  else if (state === "failed") status.textContent = `just sounds a échoué : ${message}`;
  else location.reload();
});

main();

// The game's mixer on the browser's audio thread (C20 T6, decision 5: a
// measured trial, `?audio=worklet`). Loaded by the game itself
// (engine/platform/src/web/bridge.cpp, g2t_start_audio_worklet) with
// audioWorklet.addModule; the mixer is g2t-audio.wasm (app/audio_worklet.cpp),
// whose bytes come in processorOptions.wasm. No Wasm threads: the game's
// orders and sounds arrive as messages, applied between two quanta.
//
// Messages from the game:
//   {type: "clip", sound, channels, frames, samples: Int16Array}
//   {type: "orders", count, bytes: Uint8Array, stamp: Date.now() of the first order}
// Messages to the game:
//   {type: "ended", words: Uint32Array}   voices that ended (index | generation << 16)
//   {type: "wait", last, worst, count}    the orders' wait, in ms, a few times a second
//   {type: "error", message}

// Date.now() steps by a millisecond: the wait is measured to that.
const REPORT_EVERY = 0.1; // s of audio between two wait reports

class G2tMixer extends AudioWorkletProcessor {
  constructor(options) {
    super();
    this.ready = false;
    try {
      const module = new WebAssembly.Module(options.processorOptions.wasm);
      // The module's only import: told when its memory grows (views are
      // taken anew at each use anyway).
      const instance = new WebAssembly.Instance(module, {
        env: { emscripten_notify_memory_growth: () => {} },
      });
      this.wasm = instance.exports;
      this.wasm._initialize();
      this.wasm.g2t_worklet_start(sampleRate);
      this.ready = true;
    } catch (error) {
      this.port.postMessage({ type: "error", message: String(error) });
    }
    this.stamps = []; // of the batches applied since the last quantum
    this.last = 0;
    this.worst = 0;
    this.count = 0;
    this.reported = 0;
    this.port.onmessage = (event) => this.receive(event.data);
  }

  heap() {
    return this.wasm.memory.buffer;
  }

  receive(message) {
    if (!this.ready) return;
    if (message.type === "clip") {
      const at = this.wasm.g2t_worklet_clip(message.sound, message.channels, message.frames);
      if (at) new Int16Array(this.heap(), at, message.samples.length).set(message.samples);
    } else if (message.type === "orders") {
      const at = this.wasm.g2t_worklet_orders(message.count);
      if (!at) return;
      new Uint8Array(this.heap(), at, message.bytes.length).set(message.bytes);
      this.wasm.g2t_worklet_apply(message.count);
      this.stamps.push(message.stamp);
    }
  }

  process(_inputs, outputs) {
    const out = outputs[0];
    if (!this.ready || out.length < 2) return true;
    const frames = out[0].length;
    // The orders applied since the last quantum are heard in this one.
    if (this.stamps.length > 0) {
      const now = Date.now();
      for (const stamp of this.stamps) {
        const wait = Math.max(0, now - stamp);
        this.last = wait;
        this.worst = Math.max(this.worst, wait);
        this.count += 1;
      }
      this.stamps.length = 0;
    }
    const at = this.wasm.g2t_worklet_render(frames);
    const mixed = new Float32Array(this.heap(), at, frames * 2);
    const left = out[0];
    const right = out[1];
    for (let i = 0; i < frames; ++i) {
      left[i] = mixed[2 * i];
      right[i] = mixed[2 * i + 1];
    }
    const ended = this.wasm.g2t_worklet_take_ended();
    if (ended > 0) {
      const words = new Uint32Array(this.heap(), this.wasm.g2t_worklet_ended_words(), ended).slice();
      this.port.postMessage({ type: "ended", words }, [words.buffer]);
    }
    if (currentTime - this.reported >= REPORT_EVERY && this.count > 0) {
      this.port.postMessage({ type: "wait", last: this.last, worst: this.worst, count: this.count });
      this.worst = 0;
      this.reported = currentTime;
    }
    return true;
  }
}

registerProcessor("g2t-mixer", G2tMixer);

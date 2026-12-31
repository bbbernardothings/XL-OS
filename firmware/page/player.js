/* XL OS in the browser: runs the firmware's WebAssembly 32 frames at a time and reports the screen, the lights and the
 * knobs back. The class must stay self-contained: its source text is also handed to the audio thread. */
class Firmware {
  constructor(bytes, post) {
    const x = this.x = new WebAssembly.Instance(new WebAssembly.Module(bytes), {}).exports;
    x.boot(0); this.post = post; this.at = 32; this.buf = null; this.n = 0; this.seen = -1; this.was = ''; this.queue = [];
  }
  str(p) { const b = new Uint8Array(this.x.memory.buffer); let s = ''; while (b[p]) s += String.fromCharCode(b[p++]); return s; }
  sounds() { const x = this.x, r = []; for (let i = 0; i < x.snd_n(); i++) r.push({n: this.str(x.snd_name(i)), k: x.snd_kind(i)}); return r; }
  screen() { return new Uint16Array(this.x.memory.buffer, this.x.screen(), 57600).slice(); }
  state() {
    const x = this.x, v = []; for (let i = 0; i < 18; i++) v.push(x.get(i)); v.push(x.get(19), x.get(20), x.get(21), x.get(23), x.get(24), x.get(25), x.get(26), x.get(27), x.get(28), x.get(29), x.get(30), x.get(31));
    return {v, names: [0, 1, 2, 3, 4, 5, 6, 7].map(k => this.str(x.name(k))), text: [0, 1, 2, 3, 4].map(k => this.str(x.text(k)))};
  }
  apply(m) { this.queue.push(m); }
  one(m) {
    const x = this.x;
    if (m.t === 'key') x.key(m.k, m.on);
    else if (m.t === 'btn') x.btn(m.b, m.on);
    else if (m.t === 'enc') x.enc(m.e, m.n);
    else if (m.t === 'pick') x.pick(m.i);
  }
  step() {
    const x = this.x;
    if (x.get(99) > 1000) while (this.queue.length) this.one(this.queue.shift());   // (it reads the panel after its splash)
    this.buf = new Float32Array(x.memory.buffer, x.step(), 64); this.at = 0;
    if (++this.n % 44 === 0) {                                                       // ~31 times a second
      const s = this.state(), j = JSON.stringify(s), f = x.screen_n(), m = {};
      if (j !== this.was) { this.was = j; m.state = s; }
      if (f !== this.seen) { this.seen = f; m.fb = this.screen(); }
      if (m.state || m.fb) this.post(m);
    }
  }
  fill(L, R) {
    for (let i = 0; i < L.length; i++) {
      if (this.at === 32) this.step();
      L[i] = this.buf[2 * this.at]; R[i] = this.buf[2 * this.at + 1]; this.at++;
    }
  }
}

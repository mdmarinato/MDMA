// SPDX-License-Identifier: GPL-3.0-only
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import {readFileSync} from 'node:fs';
import {resolve} from 'node:path';
import {pathToFileURL} from 'node:url';

const [dir, image, ...extra] = process.argv.slice(2);
assert(dir && image && !extra.length, 'usage: node glo-live-fx.mjs EMU_DIST FIRMWARE.fwsc');
const {jitImports} = await import(pathToFileURL(resolve(dir, 'jit.js')));
const wasm = readFileSync(resolve(dir, 'fm1_web.wasm'));
const module = await WebAssembly.compile(wasm);
const firmware = readFileSync(image);
const sha = data => createHash('sha256').update(data).digest('hex');
const FX = 2, GLO = 7, PLAY = 12, TONE = 2; // FM-1 button and encoder matrix IDs
const QUANTUM = 128, RATE = 44100;

async function take({help = false, fx = true, releaseInside = false, releaseShift = 0} = {}) {
  let x;
  x = (await WebAssembly.instantiate(module, {env: jitImports(() => x)})).exports;
  const ptr = x.fm1_alloc(firmware.length);
  new Uint8Array(x.memory.buffer, ptr, firmware.length).set(firmware);
  assert.equal(x.fm1_boot_fwsc(ptr, firmware.length, 0, 0, 100), 0, 'FM-1 boot');
  x.fm1_jit(1, 16);
  x.fm1_ahead(1024);
  const phases = new Map();
  function tick(ms, label, releaseAt = -1) {
    const blocks = Math.ceil(ms * RATE / 1000 / QUANTUM);
    const pcm = label ? Buffer.alloc(blocks * QUANTUM * 2 * 4) : null;
    for (let i = 0; i < blocks; i++) {
      if(i === releaseAt && fx) x.fm1_key(FX, 0);
      const n = x.fm1_render(QUANTUM, 50_000_000);
      assert.equal(x.fm1_halted(), 0, 'CPU halted');
      if (!pcm) continue;
      assert.equal(n, QUANTUM, label + ': short audio callback at ' + i);
      // Preserve all float bits, both channels in each callback, no rounding.
      for (const [channel, address] of [x.fm1_out_l(), x.fm1_out_r()].entries()) {
        pcm.set(new Uint8Array(x.memory.buffer, address, QUANTUM * 4),
          (i * 2 + channel) * QUANTUM * 4);
      }
    }
    if (pcm) phases.set(label, pcm);
  }
  tick(3000);
  x.fm1_key(PLAY, 1); tick(120); x.fm1_key(PLAY, 0); tick(150);
  if (fx) x.fm1_key(FX, 1);
  tick(360);
  if (fx) x.fm1_enc(TONE, -25);
  tick(550, 'establish FX');
  if (help) x.fm1_key(GLO, 1);
  tick(190, 'GLO down before overlay');
  tick(520, 'cross 500 ms; overlay open');
  if (releaseInside) {
    if (fx) x.fm1_key(FX, 0);
    tick(340, 'FX released while overlay remains open');
    if (help) x.fm1_key(GLO, 0);
    tick(400, 'GLO released after FX');
  } else {
    if (help) x.fm1_key(GLO, 0);
    const blocks = Math.ceil(340 * RATE / 1000 / QUANTUM);
    tick(340, 'GLO released while FX remains held', releaseShift < 0 ? blocks + releaseShift : -1);
    tick(400, 'FX released after GLO', releaseShift < 0 ? -1 : releaseShift);
  }
  return phases;
}
function rms(pcm) {
  let energy = 0;
  for (let i = 0; i < pcm.length; i += 4) energy += pcm.readFloatLE(i) ** 2;
  return Math.sqrt(energy / (pcm.length / 4));
}
console.log('FM-1 100 MHz: firmware', sha(firmware), 'WASM', sha(wasm));
const dry = await take({fx: false});
for (const releaseInside of [false, true]) {
  const control = await take({releaseInside});
  const withHelp = await take({help: true, releaseInside});
  const active = control.get('cross 500 ms; overlay open');
  const untreated = dry.get('cross 500 ms; overlay open');
  assert(rms(active) > .01 && rms(untreated) > .01, 'FX and dry controls must both produce audio');
  assert(rms(active) < rms(untreated) * .6, 'TONE must measurably attenuate PCM vs dry');
  for (const [phase, reference] of control) {
    const candidate = withHelp.get(phase);
    let matched = reference.equals(candidate), shift = 0;
    // After closing an overlay, the same host input edge can land on the
    // next firmware/audio scan. Only at this physical key-up boundary, try
    // neighbouring input timestamps, never shift the PCM or crop a tail.
    if(!matched && phase === 'FX released after GLO'){
      for(const n of [1, -1]){
        const neighbour = await take({releaseShift: n});
        if([...withHelp].every(([label, data]) => data.equals(neighbour.get(label)))){
          matched = true;
          shift = n;
          break;
        }
      }
    }
    assert(matched,
      phase + ': GLO changed PCM (control ' + sha(reference) + ', GLO ' + sha(candidate) + ')');
    console.log('PASS', releaseInside ? 'FX-up first' : 'GLO-up first', phase,
      candidate.length / 8, 'stereo frames', sha(candidate), 'control key-up shift (frames)', shift * QUANTUM);
  }
}

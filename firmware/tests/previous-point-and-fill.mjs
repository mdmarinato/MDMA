import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { resolve } from 'node:path';
import { pathToFileURL } from 'node:url';
import { flashPair, latestSave } from './emulator-flash.mjs';

const [webDir, firmware, currentFirmware] = process.argv.slice(2);
assert(webDir && firmware && currentFirmware, 'Usage: node previous-point-and-fill.mjs WEB_DIR PREVIOUS.fwsc CURRENT.fwsc');
const { jitImports } = await import(pathToFileURL(resolve(webDir, 'jit.js')));
let x;
const { instance } = await WebAssembly.instantiate(
  readFileSync(resolve(webDir, 'fm1_web.wasm')), { env: jitImports(() => x) });
x = instance.exports;
let bytes = readFileSync(firmware);
function copy(data) {
  const address = x.fm1_alloc(data.length);
  new Uint8Array(x.memory.buffer, address, data.length).set(data);
  return address;
}
function boot() {
  assert.equal(x.fm1_boot_fwsc(copy(bytes), bytes.length, 0, 0, 100), 0);
  x.fm1_jit(1, 16);
  x.fm1_ahead(1024);
  x.fm1_lcd_timed?.(1);
}
boot();

function level(seconds) {
  let sum = 0;
  let samples = 0;
  for (let i = 0; i < seconds * 44100; i += 128) {
    const n = x.fm1_render(128, 50_000_000);
    const pcm = new Float32Array(x.memory.buffer, x.fm1_out_l(), n);
    for (const value of pcm) sum += value * value;
    samples += n;
  }
  assert.equal(x.fm1_halted(), 0);
  assert(samples > seconds * 44100 * 0.75, 'Insufficient audio samples');
  return Math.sqrt(sum / samples);
}

function tap(id) {
  x.fm1_key(id, 1);
  level(0.12);
  x.fm1_key(id, 0);
  level(0.12);
}

function lcd() {
  return new Uint16Array(x.memory.buffer, x.fm1_lcd(), 240 * 240);
}

function area(left, top, width, height) {
  const pixels = lcd();
  return Uint16Array.from({length: width * height}, (_, i) =>
    pixels[(top + Math.floor(i / width)) * 240 + left + (i % width)]);
}

function turn(encoder, delta, seconds = 0.4) {
  x.fm1_enc(encoder, delta);
  level(seconds);
}

const box = (top, height) => area(8, top, 224, height);
level(2);tap(9);turn(0,1);tap(1);tap(1);level(2);
const address=0xf6000, ss=4096;
const records=flashPair(x,2);
latestSave(records,'MGR6',2);
bytes=readFileSync(currentFirmware);boot();
assert.equal(x.fm1_flash_restore(copy(records),records.length),0);
level(2);tap(9);turn(0,1);turn(1,1);tap(1);tap(1);
turn(1,1);tap(1);tap(1);level(1);
const raw=Buffer.from(x.memory.buffer,x.fm1_flash()+address,ss*2);
assert(raw.includes(Buffer.from('MGR6')) && [0,ss].some(o=>raw.readUInt32LE(o+12)===1 && raw.readUInt32LE(o+ss-4)===0xc0ffee01));
console.log('Migration POINT 2 and single-point delete passed.');

// Produce a real main save and a separate city backup with the public
// firmware. Read the sequencer cells to distinguish restored edits from
// factory defaults, even when both would produce a valid record.
// The default Prisma palette changed. Compare the 96 musical decisions,
// keeping an unexpected page, skin or cell colour a hard failure.
function grid() {
  const pixels = lcd();
  const palettes = [
    {dim:0x39e8, hits:[0xfca7,0x765f,0x2f9b,0xff08,0xfb96,0xb6ed]},
    {dim:0x41ab, hits:[0xfe6a,0xc47f,0xa53f,0xfc0e,0xfbf9,0xffaf]},
    {dim:0x498f, hits:[0xffa8,0xbc7f,0xfe6c,0xfc30,0xf61f,0xa53f]}
  ];
  const palette = palettes.find(p => pixels[78*240+100] === p.hits[0]);
  assert(palette, 'Expected Prisma or Fractal SEQ kick border');
  return Array.from({length:96}, (_, i) => {
    const lane = Math.floor(i/16), step = i%16;
    const color = pixels[(86+23*lane)*240 + 52+Math.floor(1115*step/100)];
    if (color === palette.hits[lane]) return true;
    assert.equal(color, step%4 ? palette.dim : 0x52ec, 'Unknown SEQ cell ' + i);
    return false;
  });
}
function restart(main, backup) {
  const saved = Buffer.concat([main, backup]);
  boot();
  assert.equal(x.fm1_flash_restore(copy(saved), saved.length), 0);
  level(2);
  tap(11);
}
function confirmAction() {
  tap(1); tap(1); level(2);
  assert.equal(x.fm1_flash_busy(), 0);
}
bytes = readFileSync(new URL('./fixtures/mdma-0.8.2.fwsc', import.meta.url));
boot(); level(2); tap(11);
const factory = grid();
tap(14);
const original = grid();
assert.deepEqual(original, factory.map((hit,i) => i === 0 ? !hit : hit));
tap(9); confirmAction();
turn(0, 1); confirmAction();
const main = flashPair(x), backup = flashPair(x, 2);
const legacy = latestSave(main, 'MGR6');
latestSave(backup, 'MGR6', 2);

bytes = readFileSync(currentFirmware);
restart(main, backup);
assert.deepEqual(grid(), original, 'The 0.8.2 kick edit was lost during upgrade');
const before = x.fm1_flash_revision();
tap(16);
const edited = grid();
assert.notDeepEqual(edited, original);
level(36); // Cross the 33-second silence threshold with unsaved edits.
tap(9); tap(1); tap(0);
assert.equal(x.fm1_flash_revision(), before, 'Migration wrote before Save All');
assert.deepEqual(flashPair(x), main);
assert.deepEqual(flashPair(x, 2), backup);
confirmAction();
const migrated = flashPair(x);
const project = latestSave(migrated, 'MGR7');
assert.equal(project.sequence, legacy.sequence + 1);
assert.deepEqual(migrated.subarray(legacy.offset, legacy.offset + ss), legacy.slot,
  'The first conversion erased the original slot');
assert.deepEqual(flashPair(x, 2), backup);

// Replay two damaged snapshots, never altering the real package or the
// successful conversion. Both must fall back to MGR6 and block writes.
for (const failure of ['lost commit', 'corrupt payload']) {
  const damaged = Buffer.from(migrated);
  if (failure === 'lost commit') damaged.writeUInt32LE(0xffffffff, project.offset + ss - 4);
  else damaged[project.offset + 24] ^= 1;
  restart(damaged, backup);
  assert.deepEqual(grid(), original, failure + ' did not recover the previous slot');
  tap(16); tap(9); confirmAction();
  assert.deepEqual(flashPair(x), damaged, failure + ' allowed a write');
  assert.deepEqual(flashPair(x, 2), backup);
}
console.log('Interrupted conversion and CRC corruption both recovered the protected 0.8.2 set.');

restart(migrated, backup);
assert.deepEqual(grid(), edited, 'Restart did not load the upgraded project');

// The old city backup must remain readable. Loading it changes RAM only.
tap(9); turn(0, 1); turn(1, 1); confirmAction(); tap(11);
assert.deepEqual(grid(), original, 'Legacy city backup did not restore the kick');
assert.deepEqual(flashPair(x), migrated, 'Backup load wrote to the main save');
level(36);
const automatic = flashPair(x);
assert.equal(latestSave(automatic, 'MGR7').sequence, project.sequence + 1,
  'Autosave did not resume after Save All');
assert.deepEqual(flashPair(x, 2), backup);
restart(automatic, backup);
assert.deepEqual(grid(), original, 'The autosaved city did not survive restart');
console.log('0.8.2 migration, Save All, MGR7 restart, MGR6 city restore and resumed autosave passed.');

// RC2 can create both formats. RC3 starts a blank project in MGR7.
// Check the previous firmware can reopen the changes without writing.
for (const [version, format] of [['rc2','MGR6'], ['rc2','MGR7'], ['rc3','MGR7'], ['rc4','MGR7']]) {
  const name = '0.8.5-' + version;
  const previous = readFileSync(new URL('./fixtures/mdma-' + name + '.fwsc', import.meta.url));
  bytes = previous;
  boot(); level(2);
  if (version === 'rc2' && format === 'MGR7') {
    tap(7); turn(0, 7); tap(1); turn(3, 1); tap(8);
  }
  tap(11);
  const initial = grid();
  tap(14);
  const kick = grid();
  assert.notDeepEqual(kick, initial);
  tap(9); confirmAction();
  turn(0, 1); confirmAction();
  const prior = flashPair(x), point = flashPair(x, 2);
  const saved = latestSave(prior, format);
  latestSave(point, format, 2);

  bytes = readFileSync(currentFirmware);
  restart(prior, point);
  assert.deepEqual(grid(), kick, name + ' ' + format + ' kick lost');
  tap(16);
  const change = grid();
  assert.notDeepEqual(change, kick);
  tap(9); tap(1); tap(0);
  assert.deepEqual(flashPair(x), prior, 'Canceled save wrote to ' + name + ' sectors');
  confirmAction();
  const next = flashPair(x);
  assert.equal(latestSave(next, 'MGR7').sequence, saved.sequence + 1);
  assert.deepEqual(next.subarray(saved.offset, saved.offset + ss), saved.slot);
  assert.deepEqual(flashPair(x, 2), point);

  bytes = previous;
  restart(next, point);
  assert.deepEqual(grid(), change, name + ' could not reopen the edited project');
  assert.deepEqual(flashPair(x), next);
  assert.deepEqual(flashPair(x, 2), point);
  console.log(name + ' ' + format + ' → development → ' + name + ' preserved edits and the city backup.');
}

// Exercise display gestures after all storage checks.
bytes=readFileSync(currentFirmware);
boot();level(2);tap(24);
for(let view=0;view<3;view++){
  const title=area(8,4,60,16),clear=area(88,22,55,14);
  x.fm1_key(11,1);level(.42);x.fm1_key(11,0);level(.05);
  assert.deepEqual(area(8,4,60,16),title);
  assert.notDeepEqual(area(88,22,55,14),clear);
  level(5);tap(8);
}
console.log('Held SEQ on LIST/MAP/MIXER passed.');

// SPDX-License-Identifier: GPL-3.0-only
// Test the actual compressed SRAM images through the FM-1 emulator, including
// both soft resets. This does not simulate an RF peer or a USB audio host.
import assert from 'node:assert/strict';
import {mkdirSync,readFileSync,writeFileSync} from 'node:fs';
import {createHash} from 'node:crypto';
import {resolve} from 'node:path';
import {pathToFileURL} from 'node:url';
import {flashPair} from './emulator-flash.mjs';

const [dist, path, captures]=process.argv.slice(2);
assert(dist && path,'Usage: node test-modes.mjs EMULATOR FIRMWARE.fwsc [SCREENSHOTS]');
const {jitImports}=await import(pathToFileURL(resolve(dist,'jit.js')));
const binary=readFileSync(path);
const wasm=await WebAssembly.compile(readFileSync(resolve(dist,'fm1_web.wasm')));
const pages=['Bluetooth','Wi-Fi','Mixer','USB output','EQ','Dynamics','MIDI','Visualizers'];
const screens=new Set();

for (const [row,name] of pages.entries()) {
  let x;
  x=(await WebAssembly.instantiate(wasm,{env:jitImports(()=>x)})).exports;
  const address=x.fm1_alloc(binary.length);
  new Uint8Array(x.memory.buffer,address,binary.length).set(binary);
  assert.equal(x.fm1_boot_fwsc(address,binary.length,0,0,100),0);
  x.fm1_jit(1,16);
  x.fm1_ahead(1024);
  x.fm1_lcd_timed(1);
  function advance(blocks) {
    for(let i=0;i<blocks;i++)x.fm1_render(128,50000000);
    assert.equal(x.fm1_halted(),0,name+' halted');
    assert.equal(x.fm1_cpu1_fault(),0,name+' worker fault');
  }
  function tap(key) {
    x.fm1_key(key,1);advance(42);x.fm1_key(key,0);advance(42);
  }
  function screen() {
    return createHash('sha256').update(new Uint8Array(x.memory.buffer,x.fm1_lcd()+40*480,168*480)).digest('hex');
  }
  function capture(stage) {
    if(!captures)return;
    mkdirSync(captures,{recursive:true});
    const pixels=new Uint16Array(x.memory.buffer,x.fm1_lcd(),240*240);
    const data=Buffer.alloc(3*pixels.length);
    pixels.forEach((p,i)=>{
      data[3*i]=(p>>11)*255/31;
      data[3*i+1]=((p>>5)&63)*255/63;
      data[3*i+2]=(p&31)*255/31;
    });
    writeFileSync(resolve(captures,`native-${stage}-${row}.ppm`),
      Buffer.concat([Buffer.from('P6\n240 240\n255\n'),data]));
  }
  const saves=()=>Array.from({length:5},(_,i)=>flashPair(x,i));
  advance(780);
  const home=screen(), before=saves();
  tap(7);x.fm1_enc(0,-1);advance(135);tap(1);
  x.fm1_enc(0,-1);advance(135);tap(1);
  x.fm1_enc(0,row);advance(135);
  if(captures){
    x.fm1_key(7,1);advance(240);capture("help");
    x.fm1_key(7,0);advance(45);
  }
  tap(1);capture("confirm");
  const confirmation=screen();
  tap(1);advance(500);
  const entered=screen();capture("mode");
  assert(entered!==confirmation && entered!==home && !screens.has(entered),name+' did not open');
  screens.add(entered);
  x.fm1_key(8,1);x.fm1_key(7,1);advance(445);
  x.fm1_key(7,0);advance(45);x.fm1_key(8,0);advance(950);
  assert.equal(screen(),home,name+' did not return to the normal instrument');
  assert.deepEqual(saves(),before,name+' changed an instrument save');
  console.log(name+' opened and returned. Five save pairs unchanged.');
}

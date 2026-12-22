// SPDX-License-Identifier: GPL-3.0-only
// Check the native pages and OCT back stack. This does not simulate an RF peer or a USB audio host.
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
const globalPages=['Bluetooth','Wi-Fi','Radio','USB audio','Dynamics','Scenes','MIDI','MIDI Monitor','Battery','Factory Reset'];
const cityPages=['Tempo','Sound','Mixer','EQ','FX','Sampler','Meters'];
const pages=[...globalPages,...cityPages];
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
  function checkCity(stage) {
    // Compare only the city label. Animated meters and the layer may change.
    const city=()=>{
      const pixels=new Uint16Array(x.memory.buffer,x.fm1_lcd(),240*240);
      const hash=createHash('sha256');
      for(let y=25;y<=36;y++)hash.update(pixels.subarray(y*240+8,y*240+70));
      return hash.digest('hex');
    };
    const original=city();
    x.fm1_enc(1,1);advance(120);
    assert.equal(city(),original,name+' ALGORITHM changed city in '+stage);
    x.fm1_enc(1,-1);advance(120);
    x.fm1_enc(6,1);advance(120);
    if(name==='Factory Reset' && stage==='detail')assert.equal(city(),original,'Reset review must lock PRESETS');
    else assert.notEqual(city(),original,name+' city did not change in '+stage);
    x.fm1_enc(6,-1);advance(120);
    assert.equal(city(),original,name+' PRESETS failed to return in '+stage);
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
  const cityTool=row>=globalPages.length;
  const index=cityTool?row-globalPages.length:row;
  function cityStroke(){
    const p=new Uint16Array(x.memory.buffer,x.fm1_lcd(),240*240);
    return p.subarray(31*240+8,31*240+31).every(px=>px===0xce3b);
  }
  assert(!cityStroke(),'Home must show the city without a strike');
  if(cityTool){tap(2);tap(2)}
  else if(row%2){tap(7);x.fm1_enc(0,-1);advance(135);tap(1)}
  else{tap(7);tap(7)}
  assert.equal(cityStroke(),!cityTool,'City strike does not match menu scope');
  if(row===0){
    const advanced=screen();
    tap(7);assert.notEqual(screen(),advanced,'One GLO click must return to Global');
    tap(7);tap(7);
    assert.equal(screen(),advanced,'Two GLO clicks from Global must reopen Advanced');
  }
  if(row===0){
    for(const [key,label] of [[8,"Radio"],[2,"Wi-Fi"],[3,"Bluetooth"]]){
      x.fm1_key(7,1);advance(42);tap(key);x.fm1_key(7,0);advance(42);
      assert.notEqual(screen(),home,label+" chord stayed on Home");
      tap(0);advance(90);
      const list=screen();
      tap(1);advance(90);assert.notEqual(screen(),list,label+" chord did not enter detail");
      tap(8);advance(90);assert.equal(screen(),home,label+" chord did not exit to Home");
    }
    tap(7);tap(7); // Restore the Advanced list before the existing tour.
  }
  x.fm1_enc(0,index);advance(135);
  if(captures){
    x.fm1_key(7,1);advance(240);capture("help");
    x.fm1_key(7,0);advance(45);
  }
  checkCity("Advanced list");
  capture("menu");
  const confirmation=screen();
  tap(1);advance(500);
  assert.equal(cityStroke(), !cityTool, name+' detail strike does not match scope');
  if(captures && name!=='Factory Reset'){
    const beforeHelp=screen();
    x.fm1_key(7,1);advance(620);capture("detail-help");
    assert.notEqual(screen(),beforeHelp,name+" did not open detail help");
    x.fm1_key(7,0);advance(150);
    assert.equal(screen(),beforeHelp,name+" did not restore detail after help");
    capture("mode");
  }
  if(name==='Sound'){
    assert.notEqual(screen(),confirmation,'Sound did not enter its detail page');
    x.fm1_enc(0,2);advance(120);
    const detail=screen();tap(1);assert.notEqual(screen(),detail,'LAYER EDIT did not open');
    tap(6);advance(120);assert.equal(screen(),detail,'LAYER EDIT did not return to Sound');
    tap(0);advance(120);assert.equal(screen(),confirmation,'Sound did not return to TOOLS');
    tap(8);advance(120);assert.equal(screen(),home);
    console.log('Sound and Layer Edit returned to TOOLS. Five save pairs checked.');
    for(const [i,label] of before.entries())assert.deepEqual(saves()[i],label);
    continue;
  }
  checkCity("detail");
  if(name==='Radio'){
    const pixels=new Uint16Array(x.memory.buffer,x.fm1_lcd(),240*240);
    const track=pixels.subarray(188*240+135,188*240+190);
    assert(track[0] && track.every(p=>p===track[0]),'Missing 55-pixel Radio meter at idle');
  }
  const entered=screen();
  assert(entered!==confirmation && entered!==home && !screens.has(entered),name+' did not open');
  screens.add(entered);
  if(name==='Wi-Fi'){
    x.fm1_enc(0,1);advance(90);tap(1);
    const nameEntry=screen();
    assert.notEqual(nameEntry,entered);
    for(let i=0;i<16;i++){x.fm1_enc(0,6);advance(35);}
    assert.notEqual(screen(),nameEntry);
    tap(0);advance(80);
  }
  if(name==='Sampler'){
    const chop=screen();
    x.fm1_enc(0,1);advance(95);
    const loop=screen();
    assert.notEqual(loop,chop,'SELECT did not switch capture format');
    capture('capture-loop');
    tap(6);advance(95);assert.equal(screen(),loop,'An empty Sampler entered clip edit');
    x.fm1_enc(0,-1);advance(95);assert.equal(screen(),chop);
    capture('capture-chop');
  }
  if(name==='MIDI Monitor'){
    const reports=new Set();
    for(let i=0;i<5;i++){
      capture('report-'+i);reports.add(screen());x.fm1_enc(0,1);advance(110);
    }
    assert.equal(reports.size,5);
    assert.equal(screen(),entered);
  }
  if(name==='MIDI'){
    for(let i=0;i<8;i++){x.fm1_enc(0,1);advance(40);}
    tap(1);assert.notEqual(screen(),entered);
    tap(0);advance(80);assert.equal(screen(),entered);
  }
  tap(0);advance(120);
  assert.equal(screen(),confirmation,name+' lost its row');
  tap(8);advance(120);
  assert.equal(screen(),home,name+' did not return to the normal instrument');
  if(name==='Sampler'){
    capture('list');
    x.fm1_enc(0,-2);advance(120);capture('vocal-focus');
    assert.notEqual(screen(),home,'Vocal did not receive focus');
  }
  assert.deepEqual(saves(),before,name+' changed an instrument save');
  console.log(name+' opened and returned. Five save pairs unchanged.');
}

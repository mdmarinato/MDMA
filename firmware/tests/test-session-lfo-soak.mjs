// SPDX-License-Identifier: GPL-3.0-only
// Timed-LCD performance soak with all four Vocal LFO slots active.
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {resolve} from 'node:path';
import {pathToFileURL} from 'node:url';
import {createHash} from 'node:crypto';
import {linkedElf} from './linked-elf.mjs';
const [dist,firmware,clock='100']=process.argv.slice(2);
assert(dist && firmware && ['60','100'].includes(clock), 'Usage: node test-session-lfo-soak.mjs EMU_DIR FIRMWARE.fwsc [60|100]');
const {execFileSync}=await import('node:child_process');
const {jitImports}=await import(pathToFileURL(resolve(dist,'jit.js')));
let x;
x=(await WebAssembly.instantiate(readFileSync(resolve(dist,'fm1_web.wasm')),{env:jitImports(()=>x)})).instance.exports;
const bytes=readFileSync(firmware),ptr=x.fm1_alloc(bytes.length);
new Uint8Array(x.memory.buffer,ptr,bytes.length).set(bytes);
x.fm1_lcd_timed(1);
assert.equal(x.fm1_boot_fwsc(ptr,bytes.length,0,0,+clock),0);
x.fm1_jit(1,16);x.fm1_ahead(1024);
let measured=false, total=0,energy=0,peak=0,short=0,peakTicks=0;
let meter=-1,mem=Buffer.from(x.memory.buffer);
function render(seconds){
  for(let i=0;i<seconds*44100;i+=128){
    const n=x.fm1_render(128,50000000);
    assert.equal(x.fm1_halted(),0,'emulator halted');
    assert.equal(x.fm1_cpu1_fault(),0,'worker fault');
    if(!measured)continue;
    if(n!==128)short++;
    const l=new Float32Array(x.memory.buffer,x.fm1_out_l(),n);
    const r=new Float32Array(x.memory.buffer,x.fm1_out_r(),n);
    for(let j=0;j<n;j++){
      assert(Number.isFinite(l[j])&&Number.isFinite(r[j]),'invalid PCM');
      energy+=(l[j]*l[j]+r[j]*r[j])/2;peak=Math.max(peak,Math.abs(l[j]),Math.abs(r[j]));
    }
    total+=n;
    if(mem.buffer!==x.memory.buffer)mem=Buffer.from(x.memory.buffer);
    peakTicks=Math.max(peakTicks,mem.readUInt32LE(meter+8));
  }
}
function tap(key){x.fm1_key(key,1);render(.12);x.fm1_key(key,0);render(.18)}
function turn(k,n){x.fm1_enc(k,n);render(.26)}
render(2);
tap(12);for(const key of [29,31,34,36])tap(key);
render(1);
mem=Buffer.from(x.memory.buffer);
const marker=Buffer.from('0b111da942a711f7','hex');
let cursor=-1;
while((cursor=mem.indexOf(marker,cursor+1))>=0)if(mem.readUInt32LE(cursor+12)>0)meter=cursor;
assert(meter>=0,'audio timing meter missing');
const sha=createHash('sha256').update(bytes).digest('hex');
const elf=linkedElf(firmware,sha);
const symbols=execFileSync('readelf',['-sW',elf],{encoding:'utf8'});
const address=name=>{const line=symbols.split('\n').find(l=>l.endsWith(' '+name));assert(line,name+' symbol missing');return parseInt(line.trim().split(/\s+/)[1],16)};
const addr=meter+address('session_mod')-address('audio_timing');
const byte=name=>Buffer.from(x.memory.buffer)[meter+address(name)-address('audio_timing')];
for(let i=0;i<8 && !byte('vocal_focus');i++)turn(0,1);
assert(byte('vocal_focus'),'Vocal focus not reached');
if(byte('vocal_mode')!==1)turn(1,1-byte('vocal_mode'));
tap(3);tap(5);
for(let slot=0;slot<4;slot++){turn(4,20);turn(5,4);turn(1,1);}
render(.5);
assert(byte('vocal_active'),'Vocal LOOP is not playing');
mem=Buffer.from(x.memory.buffer);
const actual=[...mem.subarray(addr+20,addr+40)];
assert([5,9,13,17].every(i=>actual[i]>0),'Vocal LFO slots not fully enabled: '+actual);
console.log('Four Vocal LFO slots verified',actual);

const blocksBefore=mem.readUInt32LE(meter+12),lateBefore=mem.readUInt32LE(meter+16);
mem.writeUInt32LE(0,meter+8); measured=true;
let minimum=Infinity;
for(let i=0;i<8;i++){
  const before=energy,samples=total;
  turn(4,5);turn(4,-5);turn(1,1);render(2);
  const rms=Math.sqrt((energy-before)/(total-samples));
  minimum=Math.min(minimum,rms);
  assert(rms>.0005,'unexpected sustained silence at cycle '+i);
}
const blocks=(mem.readUInt32LE(meter+12)-blocksBefore)>>>0;
const late=(mem.readUInt32LE(meter+16)-lateBefore)>>>0;
const margin=100*(1-peakTicks/(256*544));
console.log(JSON.stringify({clock:Number(clock),cycles:8,duration:total/44100,frames:total,shortBlocks:short,timedBlocks:blocks,lateBlocks:late,minimumRms:minimum,peak,margin,sha256:createHash('sha256').update(bytes).digest('hex')}));
assert.equal(short,0,'short audio block');
assert.equal(late,0,'late audio block');
const floor=clock==='60'?10:20;
assert(blocks>0 && peakTicks>0,'audio timing meter did not advance');
assert(margin>=floor,`audio margin ${margin}% below ${floor}% at ${clock} MHz`);

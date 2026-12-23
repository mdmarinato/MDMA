// Capture the same FM-1 gesture on two builds. Match stereo RMS without
// adding gain and retain the original levels and peak data in the report.
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { readFileSync, writeFileSync, mkdirSync } from 'node:fs';
import { resolve } from 'node:path';
import { pathToFileURL } from 'node:url';
import { createHash } from 'node:crypto';
import {linkedElf} from './linked-elf.mjs';

const [dist, reference, candidate, output, option, clock='100'] = process.argv.slice(2);
assert(dist && reference && candidate, 'Usage: compare-audio.mjs EMU_DIR REFERENCE CANDIDATE [OUTPUT_DIR] [matrix|live|baseline|exact] [60|100]');
assert(['60','100'].includes(clock));
assert(!option || ['matrix','live','baseline','exact'].includes(option),'Unknown comparison mode');
const {jitImports} = await import(pathToFileURL(resolve(dist, 'jit.js')));
const wasm = await WebAssembly.compile(readFileSync(resolve(dist, 'fm1_web.wasm')));
const db = x => +(20*Math.log10(x)).toFixed(2);

// Optional read-only trace. Locate globals relative to the live timer
// in SRAM using the symbols from this exact package, never fixed addresses.
function guardTrace(x, file, bytes) {
  if(process.env.MDMA_TRACE_GUARD!=='1')return null;
  const hash=createHash('sha256').update(bytes).digest('hex');
  const elf=linkedElf(file,hash);
  const table=execFileSync('readelf',['-sW',elf],{encoding:'utf8'});
  const address=name=>{
    const row=table.split('\n').find(line=>line.endsWith(' '+name));
    assert(row,'Missing symbol '+name);
    return parseInt(row.trim().split(/\s+/)[1],16);
  };
  const mem=Buffer.from(x.memory.buffer);
  const timer=Buffer.from('0b111da942a711f7','hex');
  let at=-1,base=-1;
  while((at=mem.indexOf(timer,at+1))>=0)if(mem.readUInt32LE(at+12))base=at;
  assert(base>=0,'No running audio timer');
  const origin=address('audio_timing');
  const offsets=['groove_enabled','drum_stride','audio_lite','compact_fx'].map(name=>base+address(name)-origin);
  let previous='',frame=0;
  return ()=>{
    const ram=Buffer.from(x.memory.buffer);
    const state=offsets.map((offset,i)=>i<2?ram.readUInt32LE(offset):ram[offset]);
    if(state.join()!==previous){
      const [layers,stride,lite,compact]=state;
      console.error('GUARD '+JSON.stringify({hash,frame,layers,stride,lite,compact}));
      previous=state.join();
    }
    frame+=128;
  };
}

async function capture(file, six, enabled=false) {
  let x;
  x = (await WebAssembly.instantiate(wasm,{env:jitImports(()=>x)})).exports;
  const bytes = readFileSync(file);
  const addr = x.fm1_alloc(bytes.length);
  new Uint8Array(x.memory.buffer,addr,bytes.length).set(bytes);
  assert.equal(x.fm1_boot_fwsc(addr,bytes.length,0,0,+clock),0);
  x.fm1_jit(1,16); x.fm1_ahead(1024); x.fm1_lcd_timed(1);
  let trace;
  function render(count, pcm=null) {
    for(let i=0;i<count;i++){
      const n=x.fm1_render(128,50000000);
      assert(!x.fm1_halted());
      if(trace)trace();
      if(!pcm)continue;
      assert.equal(n,128,'Short buffer');
      const l=new Float32Array(x.memory.buffer,x.fm1_out_l(),n);
      const r=new Float32Array(x.memory.buffer,x.fm1_out_r(),n);
      for(let j=0;j<n;j++){
        pcm[i*256+2*j]=l[j];
        pcm[i*256+2*j+1]=r[j];
      }
    }
    return pcm;
  }
  render(690);
  if(six && option==='exact')trace=guardTrace(x,file,bytes);
  if(option==='matrix'){
    // BASS is selected at startup. Both takes use the same elapsed time.
    x.fm1_key(6,1);render(42);x.fm1_key(5,1);render(100);
    x.fm1_key(5,0);render(42);x.fm1_key(6,0);render(100);
    const turn=(k,steps)=>{if(steps)x.fm1_enc(k,steps);render(70)};
    for(const [source,dest,depth,rate] of [[1,2,47,-4],[2,1,42,-7],[3,7,98,0],[1,8,9,25]]){
      turn(2,source);turn(3,dest);turn(4,enabled?depth:0);turn(5,rate);turn(0,1);
    }
  }
  // Exact comparisons start at PLAY, including every key press and release.
  // Keep the historical post-gesture window for the other modes.
  const keys=six?[12,29,31,34,36]:[12];
  const hold=42, tail=2756;
  let pcm=option==='exact'?new Float32Array((keys.length*2*hold+tail)*256):null;
  let offset=0;
  for(const key of keys){
    for(const down of [1,0]){
      x.fm1_key(key,down);
      render(hold,pcm?.subarray(offset,offset+hold*256));
      offset+=hold*256;
    }
  }
  if(option==='live'){
    // First second is identical. Hold through help, sweep all four controls,
    // release FX, then leave two seconds for the returns to decay.
    const mem=Buffer.from(x.memory.buffer);
    const timer=Buffer.from('0b111da942a711f7','hex');
    let at=-1,mark=-1;
    while((at=mem.indexOf(timer,at+1))>=0)if(mem.readUInt32LE(at+12))mark=at;
    assert(mark>=0,'No live timer');
    const before=mem.readUInt32LE(mark+12),revision=x.fm1_flash_revision();
    mem.writeUInt32LE(0,mark+8);
    pcm=new Float32Array(8*345*256);
    for(let second=0;second<8;second++){
      if(second===1)x.fm1_key(2,1);
      if(enabled && second>=2 && second<6)x.fm1_enc(second,[-20,16,20,9][second-2]);
      if(second===6)x.fm1_key(2,0);
      render(345,pcm.subarray(second*345*256,(second+1)*345*256));
    }
    const end=Buffer.from(x.memory.buffer);
    const blocks=end.readUInt32LE(mark+12)-before,overruns=end.readUInt32LE(mark+16);
    const maxUs=end.readUInt32LE(mark+8)/24,budgetUs=256*544/24;
    assert(blocks>=1360 && maxUs>0 && !overruns,'Late or missing audio blocks');
    assert.equal(x.fm1_flash_revision(),revision,'Gesture changed flash');
    if(enabled)console.log('TIMING '+JSON.stringify({label:'live',blocks,overruns,editing:0,
      maxUs,budgetUs,marginPercent:+((1-maxUs/budgetUs)*100).toFixed(2)}));
  }else if(pcm)render(tail,pcm.subarray(offset));
  else pcm=render(tail,new Float32Array(tail*256));
  let sum=0,peak=0,squares=0,clipped=0;
  for(const v of pcm){
    peak=Math.max(peak,Math.abs(v));
    if(Math.abs(v)>=1)clipped++;
    squares+=v*v; sum+=v;
  }
  const rms=Math.sqrt(squares/pcm.length);
  assert(Number.isFinite(rms) && rms>0.001,'Invalid or silent output');
  return {pcm,rms,metrics:{
    sha256:createHash('sha256').update(bytes).digest('hex'),
    rmsDbFS:db(rms),peakDbFS:db(peak),dc:+(sum/pcm.length).toFixed(6),clipped
  }};
}

function writeWav(path, pcm, gain){
  const wav=Buffer.alloc(44+2*pcm.length);
  wav.write('RIFF');wav.writeUInt32LE(wav.length-8,4);wav.write('WAVEfmt ',8);
  wav.writeUInt32LE(16,16);wav.writeUInt16LE(1,20);wav.writeUInt16LE(2,22);
  wav.writeUInt32LE(44100,24);wav.writeUInt32LE(44100*4,28);
  wav.writeUInt16LE(4,32);wav.writeUInt16LE(16,34);
  wav.write('data',36);wav.writeUInt32LE(2*pcm.length,40);
  pcm.forEach((v,i)=>wav.writeInt16LE(Math.round(Math.max(-1,Math.min(1,v*gain))*32767),44+i*2));
  writeFileSync(path,wav);
}

if(output)mkdirSync(output,{recursive:true});
for(const scenario of option==='live'?['six']:['play','six']){
  const a=await capture(reference,scenario==='six');
  const b=await capture(candidate,scenario==='six',option==='matrix'||option==='live');
  if(option==='live'){
    const samples=345*256;
    assert(a.pcm.subarray(0,samples).every((v,i)=>v===b.pcm[i]),'Neutral playback differs');
    const changed=b.pcm.subarray(2*samples,6*samples).some((v,i)=>Math.abs(v-a.pcm[i+2*samples])>0.01);
    assert(changed,'EDIT gestures did not change the mix');
    assert.equal(b.metrics.clipped,0);
  }
  if(option==='baseline'||option==='exact'){
    // Compare raw samples before RMS matching or WAV quantization. The
    // adaptive guard may switch modes at different times on different builds.
    assert.equal(a.pcm.length,b.pcm.length);
    const first=a.pcm.findIndex((v,i)=>v!==b.pcm[i]);
    if(option==='exact' && first>=0){
      console.error(`${scenario}: PCM mismatch at frame ${first>>1}, channel ${first%2?'R':'L'} (${a.pcm[first]} vs ${b.pcm[first]})`);
      process.exitCode=1;
    }
    const delta=20*Math.log10(b.rms/a.rms);
    console.log(JSON.stringify({scenario,clockMHz:+clock,frames:a.pcm.length/2,
      identical:first<0,firstChangedFrame:first<0?null:Math.floor(first/2),rmsDeltaDb:+delta.toFixed(4)}));
    assert.equal(b.metrics.clipped,0);
  }
  if(option==='matrix'){
    assert.notDeepEqual(a.pcm,b.pcm,'Modulation left the samples unchanged');
    assert.equal(b.metrics.clipped,0);
  }
  const target=Math.min(a.rms,b.rms);
  for(const [label,take] of [['reference',a],['candidate',b]]){
    const gain=target/take.rms;
    console.log(JSON.stringify({scenario,label,...take.metrics,matchDb:db(gain)}));
    if(output)writeWav(resolve(output,scenario+'-'+label+'.wav'),take.pcm,gain);
  }
}

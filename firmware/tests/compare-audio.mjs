// Capture the same FM-1 gesture on two builds. Match stereo RMS without
// adding gain and retain the original levels and peak data in the report.
import assert from 'node:assert/strict';
import { readFileSync, writeFileSync, mkdirSync } from 'node:fs';
import { resolve } from 'node:path';
import { pathToFileURL } from 'node:url';
import { createHash } from 'node:crypto';

const [dist, reference, candidate, output] = process.argv.slice(2);
assert(dist && reference && candidate, 'Usage: compare-audio.mjs EMU_DIR REFERENCE CANDIDATE [OUTPUT_DIR]');
const {jitImports} = await import(pathToFileURL(resolve(dist, 'jit.js')));
const wasm = await WebAssembly.compile(readFileSync(resolve(dist, 'fm1_web.wasm')));
const db = x => +(20*Math.log10(x)).toFixed(2);

async function capture(file, six) {
  let x;
  x = (await WebAssembly.instantiate(wasm,{env:jitImports(()=>x)})).exports;
  const bytes = readFileSync(file);
  const addr = x.fm1_alloc(bytes.length);
  new Uint8Array(x.memory.buffer,addr,bytes.length).set(bytes);
  assert.equal(x.fm1_boot_fwsc(addr,bytes.length,0,0,100),0);
  x.fm1_jit(1,16); x.fm1_ahead(1024); x.fm1_lcd_timed(1);
  function render(count, record=false) {
    const pcm = record ? new Float32Array(count*256) : null;
    for(let i=0;i<count;i++){
      const n=x.fm1_render(128,50000000);
      assert(!x.fm1_halted());
      if(!record)continue;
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
  for(const key of six?[12,29,31,34,36]:[12]){
    x.fm1_key(key,1);render(42);
    x.fm1_key(key,0);render(42);
  }
  const pcm=render(2756,true);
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
for(const scenario of ['play','six']){
  const a=await capture(reference,scenario==='six');
  const b=await capture(candidate,scenario==='six');
  const target=Math.min(a.rms,b.rms);
  for(const [label,take] of [['reference',a],['candidate',b]]){
    const gain=target/take.rms;
    console.log(JSON.stringify({scenario,label,...take.metrics,matchDb:db(gain)}));
    if(output)writeWav(resolve(output,scenario+'-'+label+'.wav'),take.pcm,gain);
  }
}

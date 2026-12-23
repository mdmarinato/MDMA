import fs from 'node:fs';
import {createHash} from 'node:crypto';
import {resolve} from 'node:path';
import {pathToFileURL} from 'node:url';
import {createWindowMetrics} from './audio-window-metrics.mjs';
const [dist,fw,mhz='100']=process.argv.slice(2);
const mode=process.argv[5]??'dry';
if(!dist || !fw || !['60','100'].includes(mhz) || !['dry','eq','roll','stress','lab','studio','city'].includes(mode))
  throw Error('usage: audio-budget.mjs emulator-dir firmware.fwsc [60|100] [dry|eq|roll|stress|lab|studio|city]');
const sha256=bytes=>createHash('sha256').update(bytes).digest('hex');
const {jitImports}=await import(pathToFileURL(resolve(dist,'jit.js')));
let x;
x=(await WebAssembly.instantiate(fs.readFileSync(resolve(dist,'fm1_web.wasm')),{env:jitImports(()=>x)})).instance.exports;
const bytes=fs.readFileSync(fw),ptr=x.fm1_alloc(bytes.length);new Uint8Array(x.memory.buffer,ptr,bytes.length).set(bytes);
// This setting is sampled when the emulator boots the next SoC.
const lcdTimed=process.env.MDMA_LCD_TIMED==='1';
// Diagnostic writes reset the exported high-water mark after each observed block.
// Leave disabled for baseline PCM/timing comparisons and LAB display checks.
const blockTiming=process.env.MDMA_BLOCK_TIMING==='1';
x.fm1_lcd_timed(Number(lcdTimed));
if(x.fm1_boot_fwsc(ptr,bytes.length,0,0,+mhz))throw Error('boot');
x.fm1_jit(1,16);x.fm1_ahead(1024);
const budgetUs=256*544/24;
console.log({mhz,mode,lcdTimed,blockTiming,firmware:sha256(bytes),wasm:sha256(fs.readFileSync(resolve(dist,'fm1_web.wasm'))),
  jit:sha256(fs.readFileSync(resolve(dist,'jit.js')))});
let previousLate=0;
function measure(label,seconds){
  mem=Buffer.from(x.memory.buffer);
  const before=mem.readUInt32LE(found+12),late=mem.readUInt32LE(found+16);
  const editing=(late-previousLate)>>>0;
  mem.writeUInt32LE(0,found+8);
  // Sample the high-water mark without resetting it between callbacks.
  // LAB may clear its display counter while the measurement is in progress.
  const goal=mhz==='60'?25:45;
  let peakTicks=0,peakAt=null,firstBelowGoal=null;
  const diagnostic=blockTiming?createWindowMetrics(before):null;
  render(seconds,(l,r)=>{
    if(mem.buffer!==x.memory.buffer)mem=Buffer.from(x.memory.buffer);
    const ticks=mem.readUInt32LE(found+8);
    const block=mem.readUInt32LE(found+12);
    if(diagnostic && diagnostic.observe(block,ticks,l,r))mem.writeUInt32LE(0,found+8);
    if(ticks<=peakTicks)return;
    peakTicks=ticks;
    peakAt=(mem.readUInt32LE(found+12)-before)>>>0;
    if(firstBelowGoal===null && ticks*100>256*544*(100-goal))firstBelowGoal=peakAt;
  });
  mem=Buffer.from(x.memory.buffer);
  previousLate=mem.readUInt32LE(found+16);
  const overruns=(previousLate-late)>>>0,blocks=(mem.readUInt32LE(found+12)-before)>>>0;
  if(!peakTicks || !peakAt || peakAt>blocks)throw Error('invalid measured peak');
  const maxUs=peakTicks/24;
  const marginPercent=Number(((1-maxUs/budgetUs)*100).toFixed(2));
  console.log('TIMING '+JSON.stringify({label,budgetUs,maxUs,marginPercent,blocks,editing,overruns,peakAt,goal,firstBelowGoal}));
  if(diagnostic)console.log('BLOCK_TIMING '+JSON.stringify({label,...diagnostic.finish(blocks)}));
  if(editing || overruns || blocks<seconds*170)process.exitCode=1;
}
function render(sec,measure=null){
  let left=0,right=0;
  for(let i=0;i<sec*44100;i+=128){
    const n=x.fm1_render(128,50000000);
    if(x.fm1_halted())throw Error('halted');
    if(!measure)continue;
    if(n!==128)throw Error('short measured block at frame '+i);
    const l=new Float32Array(x.memory.buffer,x.fm1_out_l(),n);
    const r=new Float32Array(x.memory.buffer,x.fm1_out_r(),n);
    measure(l,r);
    for(let j=0;j<n;j++){
      left+=l[j]*l[j];
      right+=r[j]*r[j];
    }
  }
  if(measure){
    for(const [channel,energy] of [['L',left],['R',right]])
      if(!Number.isFinite(energy) || energy<=0)throw Error('invalid or silent output on '+channel);
  }
}
render(1.5);
function tap(key){x.fm1_key(key,1);render(.12);x.fm1_key(key,0);render(.12)}
if(mode!=='dry'){
  tap(2);render(.4);tap(2);
  for(let layer=0;layer<6;++layer){
    for(let k=2;k<=5;++k){x.fm1_enc(k,k%2?-3:3);render(.2)}
    x.fm1_enc(0,1);render(.2);
  }
}
let mem=Buffer.from(x.memory.buffer),marker=Buffer.from('0b111da942a711f7','hex');
let idx=-1,found=-1;
while((idx=mem.indexOf(marker,idx+1))>=0)if(mem.readUInt32LE(idx+12)>0)found=idx;
if(found<0)throw Error('no live timer');
if(mode==='studio' || mode==='city'){
  for(const lane of [24,27,29,31,34,36])tap(lane);
  x.fm1_key(6,1);render(.05);tap(5);x.fm1_key(6,0);render(.12);
  for(let i=0;i<5;i++)tap(13);
  const turn=(encoder,by)=>{x.fm1_enc(encoder,by);render(.13)};
  const banks=[[75,15,38,85],[0,0,80,75],[45,64,88,105],[22,30,5,1],
    [5,3,64,72],[16,88,40,12],[7,3,5,7],[4,5,16,2],[45,82,2,1],
    [80,87,75,90],[75,84,2,2],[0,0,1,1],[1,90,86,85],[1,72,82,88]];
  if(mode==='city')banks[12][0]=banks[13][0]=6;
  // The emulator queues detents. Let each bank finish before switching pages,
  // otherwise a long turn can silently edit the following bank.
  for(const [i,values] of banks.entries()){
    if(i)turn(0,1);
    values.forEach((v,k)=>{if(v)x.fm1_enc(k+2,v)});
    // Timed LCD can delay the panel scan at either clock. Drain this bank before
    // issuing another SELECT detent; the byte guard below still must pass.
    render(.15+.004*values.reduce((a,b)=>a+b,0)+(lcdTimed ? .8 : 0));
  }
  // Match the populated volatile Studio byte array without a linker address.
  const controls=Buffer.from(banks.flat());
  if(!Buffer.from(x.memory.buffer).includes(controls))
    throw Error('Studio workload aborted: the 56 controls do not match the requested settings');
  console.log('Studio: all 56 controls verified');
  tap(13);
  measure(mode,mode==='city'?32:12);
}else if(mode==='lab'){
  // Enable six layers, then set all 24 slots on the panel. Keep Scope active.
  for(const lane of [24,27,29,31,34,36])tap(lane);
  // Enabling the six layers leaves focus on Sparks. Start on Drums so
  // six increments cover the synth routes, before Vocal/Sample.
  tap(24);tap(24);
  x.fm1_key(6,1);render(.05);tap(5);x.fm1_key(6,0);render(.12);
  const turn=(encoder,by)=>{x.fm1_enc(encoder,by);render(.13)};
  for(let layer=0;layer<6;layer++){
    for(let slot=0;slot<4;slot++){
      x.fm1_enc(2,slot+1);
      x.fm1_enc(3,[1,2,7,8][slot]);
      x.fm1_enc(4,24);
      render(.42);
      turn(0,1);
    }
    turn(6,1);
  }
  const slots=[1,2,7,8].flatMap((dest,i)=>[i+1,dest,24,10]);
  if(!Buffer.from(x.memory.buffer).includes(Buffer.from(Array(6).fill(slots).flat())))
    throw Error('Modulation setup incomplete. Check encoder timing and slot order.');
  console.log('Verified all 24 modulation routes before playback');
  for(let i=0;i<4;i++)tap(13);
  measure('lab',12);
}else if(mode==='roll'||mode==='stress'){
  // Reproduce the dense six-lane case with all mixer strips active.
  for(const lane of [24,27,29,31,34,36])tap(lane);
  tap(11);tap(4);
  for(let i=0;i<6;i++){
    x.fm1_key(14,1);render(.33);x.fm1_enc(4,3);render(.25);
    x.fm1_key(14,0);render(.1);x.fm1_enc(0,1);render(.2);
  }
  if(mode==='stress'){
    tap(11);tap(2);render(.4);tap(2); // Leave SEQ and select FX.
    for(let i=0;i<6;i++){
      for(let k=2;k<=5;k++)for(let turn=0;turn<4;turn++){x.fm1_enc(k,40);render(.13)}
      x.fm1_enc(0,1);render(.15);
    }
    x.fm1_key(1,1);render(3.6); // Hold OCT+ through the measurement.
  }
  measure(mode,mode==='stress'?40:8);
}else for(const [label,key] of [['drums',24],['drums+bass',27],['+amb',29],['+pluck',31],['+lead',34],['all six',36],['GROOVE',17],['TENSION',19],['PEAK',22]]){
 x.fm1_key(key,1);render(.15);x.fm1_key(key,0);render([17,19,22].includes(key)?2.1:.2);
 measure(label,4);
}

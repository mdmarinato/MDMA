import fs from 'node:fs';
import {resolve} from 'node:path';
import {pathToFileURL} from 'node:url';
const [dist,fw,clock='100']=process.argv.slice(2),hz=Number(clock);
if(!dist || !fw || !Number.isInteger(hz))throw Error('Usage: node playback-profile.mjs WEB_DIST PACKAGE.fwsc CLOCK_MHZ');
const {jitImports}=await import(pathToFileURL(resolve(dist,'jit.js')));
const bytes=fs.readFileSync(fw);
let x;
x=(await WebAssembly.instantiate(fs.readFileSync(resolve(dist,'fm1_web.wasm')),{env:jitImports(()=>x)})).instance.exports;
x.fm1_jit(1,16);x.fm1_ahead(1024);
const ptr=x.fm1_alloc(bytes.length);
new Uint8Array(x.memory.buffer,ptr,bytes.length).set(bytes);
if(x.fm1_boot_fwsc(ptr,bytes.length,0,0,hz))throw Error('boot');
let playing=false,mark;
// Match the web worklet budgets. Speed depends on the host running this script.
function render(sec,label){
 const read=()=>{const mem=Buffer.from(x.memory.buffer);return {ms:x.fm1_ms(),idle:x.fm1_idle_ms(),starved:x.fm1_starved(),count:mem.readUInt32LE(mark+12),late:mem.readUInt32LE(mark+16),max:mem.readUInt32LE(mark+8)/24}};
 if(label)Buffer.from(x.memory.buffer).writeUInt32LE(0,mark+8);
 const start=label&&read(),now=performance.now();
 let peak=0,short=0,sum=0,len=0;
 for(let i=0;i<sec*44100;i+=128){
   const n=x.fm1_render(128,hz*1e6*(playing?1.5*128/44100:.02)); if(n>0)playing=true;
   if(x.fm1_halted())throw Error("halted");
   if(n<128)short++;
   for(const value of new Float32Array(x.memory.buffer,x.fm1_out_l(),n)){
     peak=Math.max(peak,Math.abs(value));sum+=value*value;len++}
 }
 const time=performance.now()-now;
 if(label){
   const end=read(),ms=end.ms-start.ms,idle=(end.idle-start.idle)/ms;
   if(end.late!==start.late || end.starved!==start.starved || short || !len || !Number.isFinite(sum) || (label==="idle"?peak>0:sum===0))process.exitCode=1;
   console.log(label,JSON.stringify({clock:hz,ms,idle:Math.round(100*idle),busyMHz:Math.round(hz*(1-idle)*10)/10,short,starved:end.starved-start.starved,peak:+peak.toFixed(4),rms:+Math.sqrt(sum/len).toFixed(4),blocks:end.count-start.count,late:end.late-start.late,peakUs:Math.round(end.max),speed:+(ms/time).toFixed(2)}));
 }
 return {peak,len};
}
// A clean image announces itself at boot. Observe that signal and its end
// before starting the independent, four-second idle measurement.
let heardIntro=false, quietWindows=0;
for(let window=0;window<24 && quietWindows<2;window++){
 const {peak,len}=render(.25);
 if(peak>.0005)heardIntro=true;
 quietWindows=heardIntro && len && peak===0?quietWindows+1:0;
}
if(!heardIntro || quietWindows<2)throw Error('Boot announcement missing or did not finish');
const mem=Buffer.from(x.memory.buffer);let pos=-1;
while((pos=mem.indexOf(Buffer.from('0b111da942a711f7','hex'),pos+1))>=0)if(mem.readUInt32LE(pos+12))mark=pos;
if(!mark)throw Error('missing timing counters');
function tap(k){x.fm1_key(k,1);render(.12);x.fm1_key(k,0);render(.12)}
render(4,'idle');tap(12);render(8,'play');for (const k of [29,31,34,36])tap(k); render(8,'six');

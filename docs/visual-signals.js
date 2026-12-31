/* SPDX-License-Identifier: GPL-3.0-only */
/* Bounded, receive-only MIDI visual adapter. No audio synthesis or MIDI output. */
(function(root){
'use strict';
const MAX_TICKS=24*64*4;
class Signals{
 constructor(){this.notes=new Uint8Array(16*128);this.reset();}
 reset(){this.notes.fill(0);this.ticks=0;this.running=false;this.lastClock=-Infinity;this.interval=0;this.lastEvent=-Infinity;this.attack=-Infinity;this.velocity=0;this.pitch=60;this.control=64;this.program=null;this.count=0;}
 accept(data,now){
  if(!data||!data.length||data.length>3||!Number.isFinite(now)||now<this.lastEvent)return false;
  const d=Array.from(data);if(d.some(n=>!Number.isInteger(n)||n<0||n>255))return false;
  const [status,a,b]=d;
  if(status>=0xf8){
   if(d.length!==1||![0xf8,0xfa,0xfb,0xfc].includes(status))return false;
   if(status===0xf8){
    const elapsed=now-this.lastClock;
    if(elapsed>=5&&elapsed<=125)this.interval=this.interval?this.interval*.8+elapsed*.2:elapsed;
    else if(elapsed>500)this.interval=0;
    this.lastClock=now;if(this.running)this.ticks=(this.ticks+1)%MAX_TICKS;
   }else if(status===0xfa){this.running=true;this.ticks=0;this.lastClock=-Infinity;this.interval=0;}
   else if(status===0xfb){this.running=true;this.lastClock=-Infinity;this.interval=0;}
   else if(status===0xfc){this.running=false;this.notes.fill(0);this.velocity=0;this.attack=-Infinity;}
  }else{
   const cmd=status&0xf0,ch=status&15;
   if(![0x80,0x90,0xb0,0xc0].includes(cmd)||d.length!==(cmd===0xc0?2:3)||a>127||(b!==undefined&&b>127))return false;
   if(cmd===0x90&&b>0){this.notes[ch*128+a]=b;this.pitch=a;this.velocity=b/127;this.attack=now;}
   else if(cmd===0x80||cmd===0x90)this.notes[ch*128+a]=0;
   else if(cmd===0xb0){
    if(a===120||a===123){this.notes.fill(0,ch*128,(ch+1)*128);this.velocity=0;this.attack=-Infinity;}
    else this.control=b;
   }else if(cmd===0xc0)this.program={channel:ch+1,value:a};
  }
  this.lastEvent=now;this.count=Math.min(Number.MAX_SAFE_INTEGER,this.count+1);return true;
 }
 snapshot(now){
  if(!Number.isFinite(now))now=Number.isFinite(this.lastEvent)?this.lastEvent:0;
  const activeClock=now-this.lastClock<=500;
  const holding=this.notes.some(v=>v>0);
  const clock=activeClock&&this.interval>0;
  const beat=(this.ticks+(this.running&&clock?Math.min(1,Math.max(0,(now-this.lastClock)/this.interval)):0))/24;
  const energy=Math.min(1,this.velocity*Math.exp(-Math.max(0,now-this.attack)/350)+(holding?.12:0));
  return {running:this.running,clock,tempo:clock?60000/(24*this.interval):null,beat,energy,pitch:this.pitch,control:this.control,program:this.program,count:this.count,held:holding,stale:now-this.lastEvent>500};
 }
 geometry(out,now){
  const s=this.snapshot(now),amplitude=.12+s.energy*.72;
  const cycles=1+(s.pitch%12)/3+((s.program?.value||0)%7)*.25;
  for(let i=0;i<out.length;i++){const p=i/Math.max(1,out.length-1)*Math.PI*2;out[i]=amplitude*Math.sin(p*cycles+s.beat*Math.PI*2)+amplitude*.22*Math.sin(p*2+s.control/127*Math.PI*2);}
  return s;
 }
}
// Fixed silent fixture: 120 BPM, clock/notes/CC/program, repeating 4 bars.
class Fixture{
 constructor(state){this.state=state;this.reset();}
 reset(){this.state.reset();this.step=-1;this.cycle=-1;}
 advance(ms){
  const interval=60000/120/24,tick=Math.max(0,Math.floor(ms/interval)),target=tick%(24*16+1),cycle=Math.floor(tick/(24*16+1));
  if(cycle!==this.cycle){this.reset();this.cycle=cycle;}
  for(let i=this.step+1;i<=target;i++){
   const t=i*(60000/120/24);
   if(i===0){this.state.accept([0xfa],t);this.state.accept([0xc0,0],t);}
   if(i===24*16){this.state.accept([0xfc],t);break;}
   this.state.accept([0xf8],t);
   if(i%24===0){const pitch=48+(i/24)%8;this.state.accept([0x90,pitch,100],t);}
   if(i%24===12){const pitch=48+Math.floor(i/24)%8;this.state.accept([0x80,pitch,0],t);}
   if(i%48===0)this.state.accept([0xb0,74,Math.floor(i/48)*12%128],t);
  }
  this.step=target;return Math.max(0,ms-cycle*(24*16+1)*interval);
 }
}
// Own exactly one input listener and never touch a MIDI output. A cancelled
// pending open is closed only after it resolves; a second open is rejected.
class InputLease{
 constructor(receive){this.receive=receive;this.port=null;this.pending=null;this.closing=null;this.generation=0;}
 async connect(port){
  if(this.port||this.pending||this.closing)throw Error('A MIDI input is already selected or closing.');
  if(!port||port.type!=='input'||port.state==='disconnected')throw Error('Choose a connected MIDI input.');
  const token=++this.generation;this.pending=port;let opened=false;
  try{
   await port.open();opened=true;
   if(token!==this.generation){await port.close();return null;}
   port.addEventListener('midimessage',this.receive);this.port=port;return port;
  }catch(error){
   if(opened&&this.port!==port){try{await port.close();}catch{}}
   throw error;
  }finally{this.pending=null;}
 }
 async disconnect(){
  ++this.generation;
  const port=this.port;this.port=null;
  if(port){port.removeEventListener('midimessage',this.receive);const job=Promise.resolve().then(()=>port.close());this.closing=job;try{await job;}catch{}finally{if(this.closing===job)this.closing=null;}}
 }
}
async function midiAccess(nav){
 if(!nav||typeof nav.requestMIDIAccess!=='function')return {access:null,error:'Web MIDI is unavailable here. Use a supported desktop browser on localhost or HTTPS, or the silent signal fixture.'};
 try{return {access:await nav.requestMIDIAccess({sysex:false}),error:null};}
 catch(e){return {access:null,error:'MIDI permission or connection failed: '+(e?.message||'request denied')};}
}
const api={Signals,Fixture,InputLease,midiAccess};
if(typeof module!=='undefined'&&module.exports)module.exports=api;else root.VisualSignals=api;
})(typeof globalThis!=='undefined'?globalThis:this);

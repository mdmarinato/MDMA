/* SPDX-License-Identifier: GPL-3.0-only */
/* Experimental VS/1 USB observer. Only subscription control is transmitted. */
(function(root){
'use strict';
const LEASE=4000,KEEP=1000,FRESH=500,INITIAL_TIMEOUT=6000,RATE=44100,UINT32=4294967296;
const tokenOK=t=>Number.isInteger(t)&&t>0&&t<128;
const fm1Port=p=>!!p&&/\b(?:FM[-_\s]?1|MDMA)\b/i.test(String(p.name||''))&&!/\b(?:BLE|Bluetooth|TRS)\b/i.test(String(p.name||''))&&p.state!=='disconnected';
function request(op,token){
 if(![0,4,3].includes(op)||!tokenOK(token))throw Error('Invalid VS/1 subscription command.');
 return Uint8Array.of(0xf0,0x7d,0x56,0x53,op,1,token,0xf7);
}
function parse(data,token){
 if(!tokenOK(token)||!data||data.length!==20)return null;
 const d=Array.from(data);
 if(d[0]!==0xf0||d[1]!==0x7d||d[2]!==0x56||d[3]!==0x53||d[4]!==1||d[5]!==1||d[6]!==token||d[19]!==0xf7)return null;
 if(d.slice(1,19).some(v=>!Number.isInteger(v)||v<0||v>127)||d[11]>15||d[13]>3||d[16]>7||d[17]>15)return null;
 const bpm=d[14]+128*d[15],running=!!(d[16]&1),stepValid=!!(d[16]&2),peakValid=!!(d[16]&4);
 if(bpm>240||(!stepValid&&d[17]!==0)||(!peakValid&&d[18]!==0)||(!running&&(stepValid||peakValid)))return null;
 const frame=d[7]+128*d[8]+16384*d[9]+2097152*d[10]+268435456*d[11];
 return {frame,city:d[12],scene:d[13],bpm,running,step:stepValid?d[17]:null,peak:peakValid?d[18]:null};
}
function nextToken(previous,random){
 const v=random();if(!Number.isInteger(v)||v<0||v>255)throw Error('Invalid token entropy.');
 const token=v%127+1;return token===previous?token%127+1:token;
}
class FrameState{
 constructor(){this.reset();}
 reset(){this.latest=null;this.at=-Infinity;this.phase=0;this.count=0;this.wrapped=false;this.discontinuity=false;}
 receive(packet,now){
  if(!packet||!Number.isFinite(now)||now<this.at)return false;
  this.wrapped=this.discontinuity=false;
  if(this.latest){
   const elapsed=now-this.at,delta=(packet.frame-this.latest.frame+UINT32)%UINT32;
   // A reconnect, hidden private page or counter reset re-anchors motion. A
   // normal uint32 wrap produces a small positive delta, never a giant jump.
   const possible=RATE*(elapsed+1000)/1000*2;
   if(elapsed>FRESH||delta>possible){this.phase=0;this.discontinuity=true;}
   else{
    // The sample-frame counter can advance even when transport is stopped.
    // Keep the visual phase frozen through idle and transport edges; resume
    // only on consecutive running snapshots, not a guessed beat boundary.
    if(packet.running&&this.latest.running)this.phase=(this.phase+delta/RATE) % 100;
    this.wrapped=packet.frame<this.latest.frame;
   }
  }
  this.latest=packet;this.at=now;this.count=Math.min(Number.MAX_SAFE_INTEGER,this.count+1);return true;
 }
 snapshot(now){
  const age=Math.max(0,now-this.at),stale=!this.latest||!Number.isFinite(age)||age>FRESH;
  // Decorative interpolation only, bounded to 100 ms; this does not infer
  // sample-accurate beat edges, USB delay or a MIDI clock.
  const phase=this.phase+(!stale&&this.latest.running?Math.min(age,100)/1000:0);
  return {packet:this.latest,stale,phase:phase*Math.PI*2,count:this.count,wrapped:this.wrapped,discontinuity:this.discontinuity};
 }
 geometry(out,now){
  const s=this.snapshot(now),p=s.packet;
  if(!p||s.stale){out.fill(0);return s;}
  const energy=p.peak===null?0:p.peak/127,amp=.16+energy*.62;
  const cycles=2+p.scene*.7+(p.city%7)*.18,step=p.step===null?0:p.step*Math.PI/8;
  for(let i=0;i<out.length;i++){
   const t=i/Math.max(1,out.length-1)*Math.PI*2;
   out[i]=amp*Math.sin(t*cycles+s.phase*.17+step)+amp*.25*Math.sin(t*3+p.scene*Math.PI/2);
  }
  return s;
 }
}
async function requestAccess(nav){
 if(!nav||typeof nav.requestMIDIAccess!=='function')return {access:null,error:'Web MIDI SysEx is unavailable; use standard MIDI or the local fixture.'};
 try{
  const access=await nav.requestMIDIAccess({sysex:true});
  if(!access?.sysexEnabled)return {access:null,error:'SysEx access not granted; use standard MIDI or the local fixture.'};
  return {access,error:null};
 }catch(e){return {access:null,error:'VS/1 SysEx permission failed: '+(e?.message||'request denied')};}
}
class Observer{
 constructor(clock,status=()=>{}){this.clock=clock;this.status=status;this.state=new FrameState();this.route=null;this.pending=null;this.closing=null;this.generation=0;this.previousToken=0;}
 get busy(){return !!(this.route||this.pending||this.closing);}
 async connect(input,output,token){
  if(this.busy)throw Error('A VS/1 subscription is already active or closing.');
  if(!fm1Port(input)||!fm1Port(output)||input.type!=='input'||output.type!=='output')throw Error('Choose both identifiable FM-1 USB MIDI endpoints.');
  if(!tokenOK(token)||token===this.previousToken)throw Error('Use a new nonzero VS/1 token.');
  const generation=++this.generation,route={input,output,token,openedIn:false,openedOut:false,sent:false,started:0,renewed:0,receive:null};
  this.pending=route;this.state.reset();
  try{
   await input.open();route.openedIn=true;
   if(generation!==this.generation)return null;
   await output.open();route.openedOut=true;
   if(generation!==this.generation)return null;
   route.receive=e=>{if(this.route!==route)return;const packet=parse(e.data,token);if(packet)this.state.receive(packet,this.clock());};
   input.addEventListener('midimessage',route.receive);
   this.route=route;route.started=route.renewed=this.clock();
   route.sent=true;this.previousToken=token;output.send(request(0,token));
   this.status('VS/1 subscribed. Waiting for the experimental USB snapshot.');return route;
  }catch(e){
   if(this.route===route)this.route=null;throw e;
  }finally{
   if(this.route!==route){const job=this.closeRoute(route,route.sent);this.closing=job;try{await job;}finally{if(this.closing===job)this.closing=null;}}this.pending=null;
  }
 }
 async closeRoute(route,stop){
  if(stop&&route.sent&&route.output.state!=='disconnected'){try{route.output.send(request(3,route.token));}catch{}}
  if(route.receive){try{route.input.removeEventListener('midimessage',route.receive);}catch{}}
  const tasks=[];
  if(route.openedIn)tasks.push(Promise.resolve().then(()=>route.input.close()));
  if(route.openedOut)tasks.push(Promise.resolve().then(()=>route.output.close()));
  await Promise.allSettled(tasks);
 }
 async disconnect(reason='VS/1 disconnected.'){
  ++this.generation;const route=this.route;this.route=null;this.state.reset();
  if(route){const job=this.closeRoute(route,true);this.closing=job;try{await job;}finally{if(this.closing===job)this.closing=null;}}
  this.status(reason);
 }
 poll(){
  const r=this.route;if(!r)return '';
  const now=this.clock();
  if(r.input.state==='disconnected'||r.output.state==='disconnected'){this.disconnect('VS/1 USB endpoint disconnected.');return 'disconnected';}
  if(now-r.renewed>=LEASE){this.disconnect('VS/1 lease expired. Select and subscribe again.');return 'expired';}
  if(!this.state.latest&&now-r.started>=INITIAL_TIMEOUT){this.disconnect('No VS/1 snapshot. Confirm the lab firmware, USB route and private-page state, then subscribe again.');return 'timeout';}
  if(now-r.renewed>=KEEP){
   try{r.output.send(request(4,r.token));r.renewed=now;}
   catch(e){this.disconnect('VS/1 renew failed; check USB port ownership.');return 'failed';}
  }
  return 'active';
 }
}
const api={request,parse,nextToken,fm1Port,FrameState,Observer,requestAccess,LEASE,KEEP,FRESH,INITIAL_TIMEOUT,RATE};
if(typeof module!=='undefined'&&module.exports)module.exports=api;else root.VisualVS=api;
})(typeof globalThis!=='undefined'?globalThis:this);

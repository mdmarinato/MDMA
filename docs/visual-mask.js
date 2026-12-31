/* SPDX-License-Identifier: GPL-3.0-only */
/* MDMA local visual lab. No external requests or audio playback. */
(function(root){
'use strict';
const palettes={prisma:['#f9f06b','#54cde7','#fa61b6'],fractal:['#b48aff','#54f4c7','#fd64ab'],classic:['#f5f5f5','#a8a8a8','#ffffff']};
function rms(wave){let sum=0;for(const x of wave){const v=Number.isFinite(x)?Math.max(-1,Math.min(1,x)):0;sum+=v*v;}return wave.length?Math.min(1,Math.sqrt(sum/wave.length)):0;}
const mattes={black:'#000000',white:'#ffffff',key:'#00ff00'};
function matteColor(name){return mattes[name]||mattes.black;}
function reducedMotion(value,system){return value==='reduced'||(value==='auto'&&!!system);}
class TakeBudget{
 constructor(start,limitMs=180000,limitBytes=96*1024*1024){this.start=start;this.limitMs=limitMs;this.limitBytes=limitBytes;this.bytes=0;}
 add(n){if(Number.isFinite(n)&&n>0)this.bytes+=n;}
 reason(now){return this.bytes>=this.limitBytes?'size limit':now-this.start>=this.limitMs?'time limit':'';}
}
// Match Live Visual's event fields. Store button presses only, never MIDI
// traffic, device names, program values or raw samples.
class TakeMarkers{
 constructor(start){this.start=start;this.events=[];}
 get full(){return this.events.length>=256;}
 add(now){
  const ms=Math.round(now-this.start);
  if(this.full||!Number.isSafeInteger(ms)||now<this.start||ms<(this.events.at(-1)?.ms||0))return null;
  const cue={ms,type:'marker',channel:'',a:'',b:'',detail:'Cue '+(this.events.length+1)};
  this.events.push(cue);return cue;
 }
}
function drawMask(ctx,w,h,wave,mode,palette,phase,options={}){
  const motion=options.reduced?0.45:1;phase=options.reduced?0:phase;
  const value=i=>(Number.isFinite(wave[i])?Math.max(-1,Math.min(1,wave[i])):0)*motion;

  ctx.clearRect(0,0,w,h);
  if(!wave.length)return;
  const a=rms(wave)*motion, colors=palettes[palette]||palettes.prisma;
  if(mode==='wave'){
    for(let j=0;j<3;j++){
      ctx.beginPath();ctx.strokeStyle=colors[j];ctx.lineWidth=2+j;ctx.globalAlpha=.85-j*.15;
      for(let i=0;i<wave.length;i++){const x=w*i/Math.max(1,wave.length-1),y=h/2+value(i)*h*(.22+j*.025)+(j-1)*18;i?ctx.lineTo(x,y):ctx.moveTo(x,y)}
      ctx.stroke();
    }
  }else if(mode==='city'){
    // Twelve isometric city blocks. Height responds to bounded samples;
    // no frame history or random state is needed.
    const step=w*.84/12,left=w*.08,base=h*.70,depth=step*.24;
    for(let i=0;i<12;i++){
      const x=left+i*step,idx=Math.floor(i*(wave.length-1)/11);
      const block=h*(.10+a*.25+Math.abs(value(idx))*.30+(i%3)*.035);
      const top=base-block,sw=step*.65,offset=Math.sin(phase+i*.55)*depth*.45*motion;
      ctx.beginPath();ctx.strokeStyle=colors[i%3];ctx.lineWidth=3.4;ctx.globalAlpha=.88;
      ctx.moveTo(x,base);ctx.lineTo(x,top);ctx.lineTo(x+sw,top);ctx.lineTo(x+sw,base);
      ctx.lineTo(x+sw+depth,base-depth);ctx.lineTo(x+sw+depth,top-depth);
      ctx.lineTo(x+depth,top-depth);ctx.lineTo(x,top);
      ctx.moveTo(x+sw,top);ctx.lineTo(x+sw+depth,top-depth);ctx.stroke();
      ctx.beginPath();ctx.strokeStyle=colors[(i+1)%3];ctx.lineWidth=2.2;ctx.globalAlpha=.7;
      for(let j=1;j<=3;j++){
        const y=top+block*j/4;
        ctx.moveTo(x+sw*.2,y);ctx.lineTo(x+sw*.8,y);
      }
      ctx.moveTo(x,base+12+offset);ctx.lineTo(x+sw+depth,base+12+offset);
      ctx.stroke();
    }
  }else if(mode==='trails'){
    // Six geometric echoes are reconstructed each frame, rather than
    // retaining old pixels or accumulating unbounded alpha.
    const radius=Math.min(w,h)*(.29+a*.22),points=108;
    for(let echo=0;echo<6;echo++){
      ctx.beginPath();ctx.strokeStyle=colors[echo%3];ctx.lineWidth=2.0+echo*.35;
      ctx.globalAlpha=.23+echo*.12;
      const scale=.40+echo*.12,orbit=phase*.09+(echo-2.5)*.15;
      for(let i=0;i<=points;i++){
        const t=i/points*Math.PI*2,idx=Math.floor(i/points*(wave.length-1));
        const r=radius*scale*(.78+.18*Math.cos(t*9+orbit*2))+value(idx)*radius*.12;
        const angle=t+orbit;
        const x=w/2+Math.cos(angle)*r,y=h/2+Math.sin(angle)*r;
        i?ctx.lineTo(x,y):ctx.moveTo(x,y);
      }
      ctx.closePath();ctx.stroke();
    }
  }else{
    const turns=3, count=144, radius=Math.min(w,h)*(.18+a*.20);
    for(let j=0;j<3;j++){
      ctx.beginPath();ctx.strokeStyle=colors[j];ctx.lineWidth=2+j;ctx.globalAlpha=.82-j*.12;
      for(let i=0;i<=count;i++){
        const t=i/count*Math.PI*2, index=Math.floor(i/count*(wave.length-1));
        const r=radius*(.72+.22*Math.sin(t*(5+j)+phase*(j+1)))+value(index)*radius*.35;
        const o=t+j*2*Math.PI/turns+phase*.1;
        const x=w/2+r*Math.cos(o),y=h/2+r*Math.sin(o);
        i?ctx.lineTo(x,y):ctx.moveTo(x,y);
      }
      ctx.closePath();ctx.stroke();
    }
  }
  ctx.globalAlpha=1;
}
function synthetic(wave,t){for(let i=0;i<wave.length;i++)wave[i]=.42*Math.sin(i*.034+t*2.5)+.12*Math.sin(i*.089-t);}
if(typeof module!=='undefined'&&module.exports){module.exports={rms,drawMask,synthetic,matteColor,reducedMotion,TakeBudget,TakeMarkers};return;}
const $=id=>document.getElementById(id), canvas=$('mask'),ctx=canvas.getContext('2d',{alpha:true}),wave=new Float32Array(1024);
let context,source,analyser,audioStream,kind='',projection,projectionCtx,recorder,take,timer,recordCanvas,recordCtx,recordStream,frame=0,started=0,inputBusy=false;
const urls=new Set(),status=t=>$('status').textContent=t;
const motionPreference=window.matchMedia?.('(prefers-reduced-motion: reduce)');
let lastPaint=-Infinity,paintKey='';
const selectedMatte=()=>matteColor($('matte').value);
function renderMotion(){return reducedMotion($('motion').value,motionPreference?.matches);}

const signals=new VisualSignals.Signals(),midiWave=new Float32Array(wave.length);
let midiAccess,midiPort,midiBusy=false,fixture,fixtureStart=0,readoutAt=-Infinity;
let vsAccess,vsBusy=false,vsPoll;
const vsStatus=t=>$('vs-status').textContent=t;
const vs=new VisualVS.Observer(()=>performance.now(),message=>{
 vsStatus(message);
 if(!vs.route&&take?.signal==='vs')endTake('VS/1 disconnected');
 state();
});
const vsOwned=()=>vsBusy||vs.busy;
const standardOwned=()=>midiBusy||!!midiPort||!!fixture||!!inputLease.pending||!!inputLease.closing;
const signalActive=()=>!!midiPort||!!fixture||!!vs.route;
function vsControls(){
 const unavailable=!!recorder||standardOwned()||vsOwned();
 $('vs-permission').disabled=unavailable;
 $('vs-in').disabled=!vsAccess||unavailable;
 $('vs-out').disabled=!vsAccess||unavailable;
 $('vs-connect').disabled=!vsAccess||unavailable||!$('vs-in').value||!$('vs-out').value;
 $('vs-disconnect').disabled=!vs.route||!!recorder;
}
function listVS(){
 for(const [id,ports] of [['vs-in',vsAccess?.inputs],['vs-out',vsAccess?.outputs]]){
  const el=$(id),old=el.value;el.replaceChildren(new Option(id==='vs-in'?'Select input':'Select output',''));
  for(const port of ports?.values()||[])if(VisualVS.fm1Port(port))el.append(new Option(port.name,port.id));
  if(Array.from(el.options).some(o=>o.value===old))el.value=old;
 }
 vs.poll();vsControls();
}
async function findVS(){
 if(vsOwned()||standardOwned())return;
 vsBusy=true;state();
 try{
  const result=await VisualVS.requestAccess(navigator);
  if(!result.access){vsStatus(result.error);return;}
  if(vsAccess)vsAccess.onstatechange=null;
  vsAccess=result.access;vsAccess.onstatechange=listVS;listVS();
  vsStatus($('vs-in').options.length>1&&$('vs-out').options.length>1?'Select both explicitly identified FM-1 USB endpoints. Other device clients must be closed.':'No identifiable FM-1 USB input/output pair. Check the USB route, close other MIDI clients, or use standard MIDI.');
 }finally{vsBusy=false;state();}
}
async function startVS(){
 if(!vsAccess||vsOwned()||standardOwned())return;
 const input=vsAccess.inputs.get($('vs-in').value),output=vsAccess.outputs.get($('vs-out').value);
 vsBusy=true;state();
 try{
  const token=VisualVS.nextToken(vs.previousToken,()=>crypto.getRandomValues(new Uint8Array(1))[0]);
  if(await vs.connect(input,output,token))$('signal-mode').value=kind?'hybrid':'midi';
 }catch(e){vsStatus('VS/1 connection failed: '+e.message+'. Use standard MIDI or the silent fixture.');}
 finally{vsBusy=false;state();}
}
async function stopVS(){
 await vs.disconnect();if(kind)$('signal-mode').value='audio';state();
}

const midiStatus=t=>$('midi-status').textContent=t;
function midiState(){
 const recording=!!recorder,busy=recording||standardOwned()||vsOwned();
 $('midi-permission').disabled=busy;
 $('midi-port').disabled=!midiAccess||busy;
 $('midi-connect').disabled=!midiAccess||busy||!$('midi-port').value;
 $('midi-disconnect').disabled=!midiPort||recording;
 $('midi-demo').disabled=busy;
 $('midi-stop').disabled=!fixture||recording;
}
function listMidi(){
 const old=$('midi-port').value;
 $('midi-port').replaceChildren(new Option('Select input',''));
 for(const port of midiAccess?.inputs.values()||[])if(port.state!=='disconnected')$('midi-port').append(new Option(port.name||'Unnamed MIDI input',port.id));
 if(Array.from($('midi-port').options).some(option=>option.value===old))$('midi-port').value=old;
 if(midiPort?.state==='disconnected')disconnectMidi('MIDI input disconnected.');
 midiState();
}
async function findMidi(){
 if(standardOwned()||vsOwned())return;
 midiBusy=true;state();
 try{
  const result=await VisualSignals.midiAccess(navigator);
  if(!result.access){midiStatus(result.error);return;}
  if(midiAccess)midiAccess.onstatechange=null;
  midiAccess=result.access;midiAccess.onstatechange=listMidi;listMidi();
  midiStatus('Choose a MIDI input. No output or SysEx access is requested.');
 }finally{midiBusy=false;state();}
}
const receiveMidi=e=>{signals.accept(e.data,performance.now());};
const inputLease=new VisualSignals.InputLease(receiveMidi);
async function connectMidi(){
 if(!midiAccess||standardOwned()||vsOwned())return;
 const port=midiAccess.inputs.get($('midi-port').value);if(!port||port.state==='disconnected'){midiStatus('Choose an available MIDI input.');return;}
 midiBusy=true;state();
 try{const selected=await inputLease.connect(port);if(!selected)return;signals.reset();midiPort=selected;$('signal-mode').value=kind?'hybrid':'midi';midiStatus('Receiving MIDI only from '+(port.name||'selected input')+'. No clock or events are sent back.');}
 catch(e){midiStatus('MIDI port failed: '+e.message);}
 finally{midiBusy=false;midiState();state();}
}
function disconnectMidi(reason='MIDI input disconnected.'){
 if(take?.signal==='midi')endTake('MIDI input disconnected');
 midiPort=null;inputLease.disconnect().catch(()=>{}).finally(state);
 signals.reset();if(!recorder&&kind)$('signal-mode').value='audio';midiStatus(reason);midiState();state();
}
function startFixture(){
 if(standardOwned()||vsOwned())return;
 fixture=new VisualSignals.Fixture(signals);fixtureStart=performance.now();$('signal-mode').value=kind?'hybrid':'midi';midiStatus('Silent synthetic MIDI fixture: clock, notes, CC and program hints. No instrument or audio.');midiState();state();
}
function stopFixture(){fixture=null;signals.reset();if(kind)$('signal-mode').value='audio';midiStatus('Signal fixture stopped.');midiState();state();}

const saveBlob=(blob,name)=>{const url=URL.createObjectURL(blob);urls.add(url);const a=document.createElement('a');a.href=url;a.download=name;a.textContent='Download '+name;$('files').append(a);$('clear-files').disabled=false;};
function clearFiles(){for(const url of urls)URL.revokeObjectURL(url);urls.clear();$('files').replaceChildren();$('clear-files').disabled=true;if(!recorder)$('cue-status').textContent='';}
function updateProjectionMatte(){if(projection&&!projection.closed){try{projection.document.body.style.background=selectedMatte();const pc=projection.document.querySelector('canvas');if(pc)pc.style.background=selectedMatte();}catch{projection=null;projectionCtx=null;}}}

let previousMode;
function state(){
 const active=!!kind,busy=!!recorder,mode=$('signal-mode').value,visual=(mode!=='midi'&&active)||(mode!=='audio'&&signalActive());
 const changingSource=inputBusy||midiBusy||vsBusy||inputLease.closing||vs.closing;
 for(const id of ['start','demo','refresh','input'])$(id).disabled=active||inputBusy||busy;
 $('stop').disabled=!active||busy;$('record').disabled=!visual||busy||!!changingSource||!window.MediaRecorder||!canvas.captureStream;
 const audioAvailable=kind==='audio'&&mode!=='midi'&&!changingSource&&audioStream?.getAudioTracks().some(t=>t.readyState==='live');
 $('include-audio').disabled=busy||!audioAvailable||$('record').disabled;
 if(!busy&&(!audioAvailable||mode!==previousMode))$('include-audio').checked=false;
 previousMode=mode;
 $('mark').disabled=recorder?.state!=='recording'||take.markers.full;
 $('finish').disabled=!busy;$('signal-mode').disabled=busy;$('matte').disabled=busy;midiState();vsControls();
}
async function refresh(){
 if(!navigator.mediaDevices?.enumerateDevices){status('Audio input selection requires HTTPS or localhost and browser media support.');return;}
 try{
  const old=$('input').value, devices=await navigator.mediaDevices.enumerateDevices();
  $('input').replaceChildren(new Option('Default audio input',''));
  for(const d of devices.filter(d=>d.kind==='audioinput'&&d.deviceId&&d.deviceId!=='default'))$('input').append(new Option(d.label||'Audio input '+($('input').length),d.deviceId));
  if(Array.from($('input').options).some(o=>o.value===old))$('input').value=old;
 }catch(e){status('Could not list input devices: '+e.message);}
}
function stopInput(){
 if(recorder)return;
 if(audioStream)audioStream.getTracks().forEach(t=>t.stop());
 if(context)context.close().catch(()=>{});
 audioStream=context=source=analyser=null;kind='';if(signalActive())$('signal-mode').value='midi';wave.fill(0);ctx.clearRect(0,0,canvas.width,canvas.height);
 if(projectionCtx)projectionCtx.clearRect(0,0,canvas.width,canvas.height);
 status('Input is off.');state();
}
async function startInput(){
 if(kind||inputBusy)return;
 if(!navigator.mediaDevices?.getUserMedia||!window.AudioContext){status('Audio input is unavailable. Use a secure local origin and a compatible browser.');return;}
 inputBusy=true;state();
 try{
  const deviceId=$('input').value, constraints={echoCancellation:false,noiseSuppression:false,autoGainControl:false};
  if(deviceId)constraints.deviceId={exact:deviceId};
  audioStream=await navigator.mediaDevices.getUserMedia({audio:constraints,video:false});
  context=new AudioContext();await context.resume();source=context.createMediaStreamSource(audioStream);analyser=context.createAnalyser();analyser.fftSize=1024;source.connect(analyser); // no destination: no monitoring
  kind='audio';started=performance.now();$('signal-mode').value=signalActive()?'hybrid':'audio';
  audioStream.getAudioTracks().forEach(track=>track.addEventListener('ended',()=>{
   if(take?.waveform)endTake('audio input disconnected');
   else if(!recorder)stopInput();
  }));
  await refresh();status('Audio input active: '+(audioStream.getAudioTracks()[0]?.label||'selected input')+'. Monitoring is off.');
 }catch(e){stopInput();status('Audio input failed: '+e.message);}
 finally{inputBusy=false;state();}
}
function demo(){if(kind||inputBusy)return;kind='demo';started=performance.now();$('signal-mode').value=signalActive()?'hybrid':'audio';status('Silent synthetic demo active. No microphone, device or audio track.');state();}
function animate(now){
 frame=requestAnimationFrame(animate);
 const sourceMode=$('signal-mode').value,useMidi=sourceMode!=='audio',useAudio=sourceMode!=='midi';
 const vsLive=!!vs.route,midiLive=!!midiPort||!!fixture;
 const signalTime=fixture?fixture.advance(now-fixtureStart):now;
 const ss=vsLive?vs.state.geometry(midiWave,now):signals.geometry(midiWave,signalTime);
 const signalLive=vsLive?!!ss.packet&&!ss.stale:midiLive;
 if(kind==='audio'&&analyser)analyser.getFloatTimeDomainData(wave);
 else if(kind==='demo')synthetic(wave,(now-started)/1000);
 const haveAudio=!!kind;
 const reduced=renderMotion(),key=[$('mode').value,$('palette').value,reduced,sourceMode].join(':');
 if((useMidi&&signalLive)||(useAudio&&haveAudio)){
   if(!reduced||now-lastPaint>=66||paintKey!==key){
     const driven=useAudio&&haveAudio?wave:midiWave;
     const phase=useMidi&&vsLive?ss.phase:useMidi&&midiLive?ss.beat*Math.PI*2:(now-started)/1000;
     drawMask(ctx,canvas.width,canvas.height,driven,$('mode').value,$('palette').value,phase,{reduced});
     lastPaint=now;paintKey=key;
   }
 }else ctx.clearRect(0,0,canvas.width,canvas.height);
 if(now-readoutAt>180){
   readoutAt=now;
   if(vsLive){
     const p=ss.packet;
     $('signal-readout').textContent=p?'VS/1 · '+(ss.stale?'stale/offline':p.running?'running':'stopped')+' · City '+(p.city===127?'unknown':p.city+1)+' · Scene '+(p.scene+1)+' · '+(p.bpm?p.bpm+' BPM':'BPM unknown')+' · '+(p.step===null?'step unavailable':'step '+(p.step+1)+' (hint)')+' · '+(p.peak===null?'layer peak unavailable':'layer peak '+Math.round(p.peak/127*100)+'%'):'VS/1 · waiting for snapshot';
   }else{
     const hint=ss.program?' · Program '+(ss.program.value+1)+' (hint)':'';
     $('signal-readout').textContent=midiLive?(ss.running?'Transport running':'Transport stopped')+' · '+(ss.clock?Math.round(ss.tempo)+' BPM':'clock unavailable')+' · '+(ss.stale?'no recent event':'receiving')+' · '+ss.count+' events'+hint:'MIDI idle.';
   }
 }
 if(projection&&!projection.closed&&projectionCtx){projectionCtx.clearRect(0,0,canvas.width,canvas.height);projectionCtx.drawImage(canvas,0,0);}
 else if(projection?.closed){projection=projectionCtx=null;const focused=document.activeElement;if(!focused||focused===document.body||focused===$('project'))$('project').focus?.();}
 if(recordCtx){recordCtx.fillStyle=take?.matte||selectedMatte();recordCtx.fillRect(0,0,canvas.width,canvas.height);recordCtx.drawImage(canvas,0,0);}
}
function project(){
 if(projection&&!projection.closed){projection.focus();return;}
 projection=window.open('','MDMA-Mask-Projection','popup,width=960,height=580');if(!projection){status('Second view blocked. Allow a popup for this local page.');return;}
 const doc=projection.document;doc.title='MDMA Mask Projection';doc.body.replaceChildren();doc.body.style.cssText='margin:0;background:'+selectedMatte()+';color:white;display:grid;place-items:center;min-height:100vh';
 const pc=doc.createElement('canvas');pc.width=canvas.width;pc.height=canvas.height;pc.setAttribute('aria-label','MDMA visual projection');pc.tabIndex=0;pc.style.cssText='display:block;max-width:100vw;max-height:100vh;object-fit:contain;background:'+selectedMatte();
 const button=doc.createElement('button');button.textContent='Full screen (F)';button.style.cssText='position:fixed;top:12px;right:12px;z-index:1;padding:10px';
 const fullscreen=()=>{if(doc.fullscreenElement)doc.exitFullscreen?.().catch(()=>{});else pc.requestFullscreen?.().catch(()=>status('Projection full screen unavailable.'));};
 button.onclick=fullscreen;doc.addEventListener('keydown',e=>{if(e.key.toLowerCase()==='f'&&!e.ctrlKey&&!e.altKey&&!e.metaKey&&!e.repeat){e.preventDefault();fullscreen();}});
 doc.addEventListener('fullscreenchange',()=>{button.hidden=!!doc.fullscreenElement;if(doc.fullscreenElement)pc.focus?.();else button.focus?.();});
 doc.body.append(pc,button);button.focus?.();projectionCtx=pc.getContext('2d',{alpha:true});status('Second view open. Press F for full screen; Escape exits.');
}
function clearRecording(){
 clearInterval(timer);timer=null;
 if(recordStream)recordStream.getVideoTracks().forEach(t=>t.stop());
 recordCanvas=recordCtx=recordStream=null;recorder=take=null;$('include-audio').checked=false;state();
}
function endTake(reason=''){
 if(recorder?.state==='recording'){take.reason=reason;recorder.stop();$('mark').disabled=true;}
}
function markTake(){
 if(recorder?.state!=='recording')return;
 const cue=take.markers.add(performance.now());if(!cue)return;
 $('mark').disabled=take.markers.full;
 $('cue-status').textContent=cue.detail+' at '+cue.ms+' ms.'+(take.markers.full?' Marker limit reached. Recording continues.':'');
}
function saveMarkers(info,name){
 const events=info.markers.events;
 if(!events.length)return;
 const log={version:1,timebase:'ms',clock:'browser elapsed',audio:info.audio,events};
 saveBlob(new Blob([JSON.stringify(log)],{type:'application/json'}),name+'.json');
 $('cue-status').textContent='Download the matching JSON for '+events.length+' manual '+(events.length===1?'cue.':'cues.');
}
function updateTake(){
 if(!take)return;
 const now=performance.now(),seconds=Math.floor((now-take.budget.start)/1000);
 const elapsed=Math.floor(seconds/60)+':'+String(seconds%60).padStart(2,'0');if($('record-time').textContent!==elapsed)$('record-time').textContent=elapsed;
 const reason=take.budget.reason(now);if(reason)endTake(reason);
}
function beginRecording(){
 if($('record').disabled||recorder)return;
 try{
  // Freeze the selected sources for this take. A disconnected MIDI input
  // must not switch a signal-only take to a separately armed waveform.
  const mode=$('signal-mode').value;
  const signal=mode==='audio'?null:vs.route?'vs':midiPort?'midi':null;
  const waveform=mode!=='midi'&&kind==='audio';
  const track=waveform&&audioStream?.getAudioTracks().find(t=>t.readyState==='live');
  if(waveform&&!track)throw Error('Selected audio input disconnected.');
  const hasAudio=waveform&&!$('include-audio').disabled&&$('include-audio').checked;
  const candidates=hasAudio?['video/webm;codecs=vp8,opus','video/webm;codecs=vp9,opus','video/webm']:['video/webm;codecs=vp8','video/webm;codecs=vp9','video/webm'];
  const mimeType=candidates.find(c=>MediaRecorder.isTypeSupported(c));if(!mimeType)throw Error('No supported WebM codec');
  recordCanvas=document.createElement('canvas');recordCanvas.width=canvas.width;recordCanvas.height=canvas.height;recordCtx=recordCanvas.getContext('2d',{alpha:false});
  const matte=selectedMatte();
  recordCtx.fillStyle=matte;recordCtx.fillRect(0,0,canvas.width,canvas.height);recordCtx.drawImage(canvas,0,0);
  recordStream=recordCanvas.captureStream(30);if(hasAudio)recordStream.addTrack(track);
  const current=new MediaRecorder(recordStream,{mimeType,videoBitsPerSecond:4000000});
  const start=performance.now(),name='mdma-mask-'+Date.now();
  const info={budget:new TakeBudget(start),markers:new TakeMarkers(start),audio:hasAudio,waveform,signal,matte,reason:'',chunks:[]};recorder=current;take=info;
  current.ondataavailable=e=>{if(recorder!==current)return;if(e.data.size){info.chunks.push(e.data);info.budget.add(e.data.size);}updateTake();};
  current.onerror=e=>{if(recorder!==current)return;status('Recording error: '+(e.error?.message||'unknown error'));info.chunks=[];saveMarkers(info,name);clearRecording();};
  current.onstop=()=>{
   if(recorder!==current)return;
   const blob=new Blob(info.chunks,{type:mimeType});info.chunks=[];
   if(blob.size)saveBlob(blob,name+'.webm');
   saveMarkers(info,name);clearRecording();
   if(kind==='audio'&&audioStream?.getAudioTracks().every(t=>t.readyState==='ended'))stopInput();
   status(blob.size?'Recording ready'+(info.reason?' ('+info.reason+')':'')+'. Download the prepared WebM.':'No recording data received.');
  };
  current.start(1000);$('record-time').textContent='0:00';$('cue-status').textContent='';timer=setInterval(updateTake,250);
  status('Recording opaque WebM'+(hasAudio?' with selected input audio':' (video only)')+'. Keep this tab visible. Take limit: 3 minutes or about 96 MiB.');state();
 }catch(e){clearRecording();status('Recording unavailable: '+e.message);}
}
$('vs-permission').onclick=findVS;$('vs-in').onchange=vsControls;$('vs-out').onchange=vsControls;$('vs-connect').onclick=startVS;$('vs-disconnect').onclick=stopVS;
$('signal-mode').onchange=state;$('midi-permission').onclick=findMidi;$('midi-port').onchange=midiState;$('midi-connect').onclick=connectMidi;$('midi-disconnect').onclick=()=>disconnectMidi();$('midi-demo').onclick=startFixture;$('midi-stop').onclick=stopFixture;
$('refresh').onclick=refresh;$('start').onclick=startInput;$('demo').onclick=demo;$('stop').onclick=stopInput;
$('project').onclick=project;$('full').onclick=()=>{const result=$('preview').requestFullscreen?.();if(result)result.catch(e=>status('Fullscreen unavailable: '+e.message));};
$('snapshot').onclick=()=>canvas.toBlob(b=>{if(b)saveBlob(b,'mdma-mask-'+Date.now()+'.png');},'image/png');
$('record').onclick=beginRecording;$('finish').onclick=()=>endTake();$('matte').onchange=updateProjectionMatte;$('clear-files').onclick=clearFiles;
$('mark').onclick=markTake;
window.addEventListener('keydown',e=>{
 if(e.defaultPrevented||e.repeat||e.isComposing||!e.shiftKey||e.ctrlKey||e.altKey||e.metaKey||e.key.toLowerCase()!=='m'||$('mark').disabled)return;
 if(e.target?.isContentEditable||e.target?.matches?.('input,textarea,select'))return;
 e.preventDefault();markTake();
});
window.addEventListener('pagehide',()=>{cancelAnimationFrame(frame);clearInterval(timer);clearInterval(vsPoll);if(vs.busy)vs.disconnect();if(vsAccess)vsAccess.onstatechange=null;if(midiPort||inputLease.pending)disconnectMidi();if(midiAccess)midiAccess.onstatechange=null;audioStream?.getTracks().forEach(t=>t.stop());recordStream?.getVideoTracks().forEach(t=>t.stop());context?.close().catch(()=>{});if(projection&&!projection.closed)projection.close();for(const url of urls)URL.revokeObjectURL(url);});
if(window.self!==window.top)$('back-cockpit').hidden=true;
else{
 $('back-cockpit').onclick=e=>{
  if(recorder||inputBusy||kind||standardOwned()||vsOwned()){e.preventDefault();status('Stop recording and all audio/MIDI/VS inputs before returning to the cockpit. Download or clear prepared files first.');}
 };
 window.addEventListener('beforeunload',e=>{if(recorder||inputBusy||midiBusy||vsBusy||urls.size){e.preventDefault();e.returnValue='';}});
}
refresh();midiState();state();vsPoll=setInterval(()=>vs.poll(),250);frame=requestAnimationFrame(animate);
})(typeof globalThis!=='undefined'?globalThis:this);

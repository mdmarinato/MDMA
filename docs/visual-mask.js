/* SPDX-License-Identifier: GPL-3.0-only */
/* MDMA local visual lab. No external requests or audio playback. */
(function(root){
'use strict';
const palettes={prisma:['#f9f06b','#54cde7','#fa61b6'],fractal:['#b48aff','#54f4c7','#fd64ab'],classic:['#f5f5f5','#a8a8a8','#ffffff']};
function rms(wave){let sum=0;for(const x of wave)sum+=x*x;return wave.length?Math.min(1,Math.sqrt(sum/wave.length)):0;}
function drawMask(ctx,w,h,wave,mode,palette,phase){
  ctx.clearRect(0,0,w,h);
  if(!wave.length)return;
  const a=rms(wave), colors=palettes[palette]||palettes.prisma;
  if(mode==='wave'){
    for(let j=0;j<3;j++){
      ctx.beginPath();ctx.strokeStyle=colors[j];ctx.lineWidth=2+j;ctx.globalAlpha=.85-j*.15;
      for(let i=0;i<wave.length;i++){const x=w*i/Math.max(1,wave.length-1),y=h/2+wave[i]*h*(.22+j*.025)+(j-1)*18;i?ctx.lineTo(x,y):ctx.moveTo(x,y)}
      ctx.stroke();
    }
  }else{
    const turns=3, count=144, radius=Math.min(w,h)*(.18+a*.20);
    for(let j=0;j<3;j++){
      ctx.beginPath();ctx.strokeStyle=colors[j];ctx.lineWidth=2+j;ctx.globalAlpha=.82-j*.12;
      for(let i=0;i<=count;i++){
        const t=i/count*Math.PI*2, index=Math.floor(i/count*(wave.length-1));
        const r=radius*(.72+.22*Math.sin(t*(5+j)+phase*(j+1)))+wave[index]*radius*.35;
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
if(typeof module!=='undefined'&&module.exports){module.exports={rms,drawMask,synthetic};return;}
const $=id=>document.getElementById(id), canvas=$('mask'),ctx=canvas.getContext('2d',{alpha:true}),wave=new Float32Array(1024);
let context,source,analyser,audioStream,kind='',projection,projectionCtx,recorder,chunks=[],recordCanvas,recordCtx,recordStream,frame=0,started=0,inputBusy=false;
const urls=new Set(),status=t=>$('status').textContent=t;
const saveBlob=(blob,name)=>{const url=URL.createObjectURL(blob);urls.add(url);const a=document.createElement('a');a.href=url;a.download=name;a.textContent='Download '+name;$('files').append(a);};
function state(){
 const active=!!kind,busy=!!recorder;
 for(const id of ['start','demo','refresh','input'])$(id).disabled=active||inputBusy||busy;
 $('stop').disabled=!active||busy;$('record').disabled=!active||busy||!window.MediaRecorder||!canvas.captureStream;
 $('finish').disabled=!busy;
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
 audioStream=context=source=analyser=null;kind='';wave.fill(0);ctx.clearRect(0,0,canvas.width,canvas.height);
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
  kind='audio';started=performance.now();
  audioStream.getAudioTracks().forEach(track=>track.addEventListener('ended',()=>{if(recorder?.state==='recording')recorder.stop();else stopInput();}));
  await refresh();status('Audio input active: '+(audioStream.getAudioTracks()[0]?.label||'selected input')+'. Monitoring is off.');
 }catch(e){stopInput();status('Audio input failed: '+e.message);}
 finally{inputBusy=false;state();}
}
function demo(){if(kind||inputBusy)return;kind='demo';started=performance.now();status('Silent synthetic demo active. No microphone, device or audio track.');state();}
function animate(now){
 frame=requestAnimationFrame(animate);
 if(kind){
   const t=(now-started)/1000;
   if(kind==='audio'&&analyser)analyser.getFloatTimeDomainData(wave);else synthetic(wave,t);
   drawMask(ctx,canvas.width,canvas.height,wave,$('mode').value,$('palette').value,t);
 }
 if(projection&&!projection.closed&&projectionCtx){projectionCtx.clearRect(0,0,canvas.width,canvas.height);projectionCtx.drawImage(canvas,0,0);}
 if(recordCtx){recordCtx.fillStyle='#000';recordCtx.fillRect(0,0,canvas.width,canvas.height);recordCtx.drawImage(canvas,0,0);}
}
function project(){
 if(projection&&!projection.closed){projection.focus();return;}
 projection=window.open('','MDMA-Mask-Projection','popup,width=960,height=580');if(!projection){status('Second view blocked. Allow a popup for this local page.');return;}
 const doc=projection.document;doc.title='MDMA Mask Projection';doc.body.replaceChildren();doc.body.style.cssText='margin:0;background:#000;color:white;display:grid;place-items:center;min-height:100vh';
 const pc=doc.createElement('canvas');pc.width=canvas.width;pc.height=canvas.height;pc.setAttribute('aria-label','MDMA visual projection');pc.style.cssText='display:block;max-width:100vw;max-height:100vh;object-fit:contain';
 const button=doc.createElement('button');button.textContent='Full screen';button.style.cssText='position:fixed;top:12px;right:12px;z-index:1;padding:10px';button.onclick=()=>pc.requestFullscreen?.().catch(()=>{});
 doc.body.append(pc,button);projectionCtx=pc.getContext('2d',{alpha:true});status('Second view open. Use its Full screen button.');
}
function clearRecording(){
 if(recordStream){recordStream.getVideoTracks().forEach(t=>t.stop());}
 recordCanvas=recordCtx=recordStream=null;recorder=null;state();
}
function beginRecording(){
 if(!kind||recorder)return;
 try{
  const hasAudio=kind==='audio'&&audioStream?.getAudioTracks().some(t=>t.readyState==='live');
  const candidates=hasAudio?['video/webm;codecs=vp8,opus','video/webm;codecs=vp9,opus','video/webm']:['video/webm;codecs=vp8','video/webm;codecs=vp9','video/webm'];
  const mimeType=candidates.find(c=>MediaRecorder.isTypeSupported(c));if(!mimeType)throw Error('No supported WebM codec');
  recordCanvas=document.createElement('canvas');recordCanvas.width=canvas.width;recordCanvas.height=canvas.height;recordCtx=recordCanvas.getContext('2d',{alpha:false});
  recordCtx.fillStyle='#000';recordCtx.fillRect(0,0,canvas.width,canvas.height);recordCtx.drawImage(canvas,0,0);
  recordStream=recordCanvas.captureStream(30);if(hasAudio)audioStream.getAudioTracks().forEach(track=>recordStream.addTrack(track));
  recorder=new MediaRecorder(recordStream,{mimeType,videoBitsPerSecond:4000000});chunks=[];
  recorder.ondataavailable=e=>{if(e.data.size)chunks.push(e.data);};
  recorder.onerror=e=>{status('Recording error: '+(e.error?.message||'unknown error'));clearRecording();};
  recorder.onstop=()=>{const blob=new Blob(chunks,{type:mimeType});chunks=[];if(blob.size)saveBlob(blob,'mdma-mask-'+Date.now()+'.webm');clearRecording();if(kind==='audio'&&audioStream?.getAudioTracks().every(t=>t.readyState==='ended'))stopInput();else status(blob.size?'Recording ready. Download the prepared WebM.':'No recording data received.');};
  recorder.start(1000);status('Recording opaque WebM'+(hasAudio?' with selected input audio':' (video only)')+'. Keep this tab visible; short takes recommended.');state();
 }catch(e){clearRecording();status('Recording unavailable: '+e.message);}
}
$('refresh').onclick=refresh;$('start').onclick=startInput;$('demo').onclick=demo;$('stop').onclick=stopInput;
$('project').onclick=project;$('full').onclick=()=>{const result=$('preview').requestFullscreen?.();if(result)result.catch(e=>status('Fullscreen unavailable: '+e.message));};
$('snapshot').onclick=()=>canvas.toBlob(b=>{if(b)saveBlob(b,'mdma-mask-'+Date.now()+'.png');},'image/png');
$('record').onclick=beginRecording;$('finish').onclick=()=>{if(recorder?.state==='recording')recorder.stop();};
window.addEventListener('pagehide',()=>{cancelAnimationFrame(frame);audioStream?.getTracks().forEach(t=>t.stop());recordStream?.getVideoTracks().forEach(t=>t.stop());context?.close().catch(()=>{});if(projection&&!projection.closed)projection.close();for(const url of urls)URL.revokeObjectURL(url);});
refresh();state();frame=requestAnimationFrame(animate);
})(typeof globalThis!=='undefined'?globalThis:this);

/* SPDX-License-Identifier: GPL-3.0-only */
(function(){
'use strict';
const tools={
 live:{label:'Live Visual',kind:'Device screen + timeline',description:'Mirror the FM-1 LCD over USB MIDI, optionally record selected audio, and download timestamped events.',source:'live.html',guide:'live.md'},
 city:{label:'City Designer',kind:'Cities and backups',description:'Edit cities offline; export backups before changing the instrument. Finish any device transfer before switching tools.',source:'backup.html',guide:'backup.md'},
 mask:{label:'Visual mode',kind:'Browser-side visual lab · experimental',description:'Receive instrument signals or optional audio, render psychedelic masks, project to a separate window and capture the result.',source:'visual-mask.html',guide:'visual-mask.md'}
};
function hubUrl(input){
 let u;try{u=new URL(input);}catch{return null;}
 if(u.protocol!=='http:'||u.username||u.password||u.search||u.hash||u.pathname!=='/')return null;
 const n=u.hostname.split('.').map(Number);
 if(n.length!==4||n.some(x=>!Number.isInteger(x)||x<0||x>255))return null;
 if(!(n[0]===10||(n[0]===172&&n[1]>=16&&n[1]<=31)||(n[0]===192&&n[1]===168)||(n[0]===169&&n[1]===254)))return null;
 return u.href;
}
// Read only public controls of the existing checkout tools. Missing/changed
// controls fail closed; never inspect city contents, recordings or device data.
function switchGuard(kind,doc){
 if(!doc||doc.readyState==='loading')return 'Wait for the active tool to finish loading.';
 const el=id=>doc.getElementById(id);
 if(kind==='live'){
  const record=el('record'),connect=el('connect'),ports=el('ports'),mark=el('mark');
  if(!record||!connect||!ports||!mark)return 'Cannot verify Live Visual state. Stop it safely before leaving this cockpit.';
  if(record.classList.contains('live')||!mark.disabled)return 'Stop the Live Visual recording and download its files first.';
  if(connect.textContent.trim()!=='Connect')return 'Disconnect the Live Visual MIDI connection first.';
  if(ports.disabled)return 'Wait for Live Visual to finish the current operation.';
 }else if(kind==='city'){
  const work=el('work');
  if(!work)return 'Cannot verify City Designer state. Stop it safely before leaving this cockpit.';
  if(work.disabled)return 'Wait for the City Designer device transfer or render to finish.';
 }else if(kind==='mask'){
  const finish=el('finish'),start=el('start'),midi=el('midi-permission');
  if(!finish||!start||!midi)return 'Cannot verify visual mode state. Stop it safely before leaving this cockpit.';
  if(!finish.disabled)return 'Stop the visual recording and download its file first.';
  if(start.disabled)return 'Stop the visual audio input or wait for its permission request.';
  if(midi.disabled)return 'Disconnect MIDI, stop the signal fixture or wait for its permission request.';
 }
 else return 'Unknown tool state. Stop the tool safely before switching.';
 return '';
}
if(typeof module!=='undefined'&&module.exports){module.exports={hubUrl,tools,switchGuard};return;}
const $=id=>document.getElementById(id),buttons=Array.from(document.querySelectorAll('[data-tool]'));
let active='',frame=null,externalLease=false,externalTool='',lastVisual='',projectionWasOpen=false;
const snapshots=new Set();let pendingSnapshots=0;
const captureStatus=t=>$('capture-status').textContent=t;
function activeDocument(){try{return frame?.contentDocument||null;}catch{return null;}}
function currentSource(){return CockpitProjection.sourceFor(active,activeDocument());}
function focusElement(element){
 if(!element||element.hidden||element.disabled)return;
 try{element.focus({preventScroll:true});}catch{element.focus?.();}
}
const toolButton=id=>buttons.find(button=>button.dataset.tool===id);
function workspaceHeading(id){return $(id==='live'||id==='mask'?'capture-source':'tool-title');}
const projection=new CockpitProjection.Projection(window,currentSource,message=>{
 const wasOpen=projectionWasOpen;projectionWasOpen=!!projection.popup;
 captureStatus(message);refreshCapture();
 // Do not pull focus out of an active iframe/tool just because its projection
 // window closed. Restore only the opener/close control or otherwise idle page.
 const focused=document.activeElement;
 if(wasOpen&&!projectionWasOpen&&(!focused||focused===document.body||focused===$('capture-close')||focused===$('capture-project'))){
  focusElement(!$('capture-project').disabled?$('capture-project'):toolButton(lastVisual));
 }
});
function refreshCapture(){
 const visual=active==='live'||active==='mask',source=currentSource();
 // The toolbar remains visible with the existing popup or prepared files,
 // even after a safely closed visual source.
 $('capture-workspace').hidden=!visual&&!projection.popup&&!snapshots.size;
 $('capture-source').textContent=source?source.label:visual?'Waiting for visual source':'No active visual source';
 $('capture-support').textContent=source?source.capture+' Projection copies its existing canvas; it does not request MIDI or audio.':'Choose Live Visual or Psychedelic mask. No extra USB/MIDI/audio client is opened by the shared projection.';
 for(const id of ['capture-project','capture-native'])$(id).disabled=!source;
 $('capture-png').disabled=!source||snapshots.size+pendingSnapshots>=12;
 $('capture-close').disabled=!projection.popup;
 $('capture-clear').hidden=!snapshots.size;
}
function clearSnapshots(){const restore=document.activeElement===$('capture-clear');for(const url of snapshots)URL.revokeObjectURL(url);snapshots.clear();$('capture-files').replaceChildren();refreshCapture();if(restore)focusElement(!$('capture-png').disabled?$('capture-png'):toolButton(active||lastVisual));}
$('capture-project').addEventListener('click',()=>{projection.open();refreshCapture();});
$('capture-close').addEventListener('click',()=>{projection.close();refreshCapture();});
$('capture-png').addEventListener('click',()=>{
 const source=currentSource();
 if(snapshots.size+pendingSnapshots>=12){captureStatus('Download and clear the prepared snapshots before making another.');return;}
 pendingSnapshots++;refreshCapture();
 if(!CockpitProjection.snapshot(source,(blob,name)=>{
  pendingSnapshots--;if(!blob){captureStatus('PNG snapshot was not produced by the browser.');refreshCapture();return;}
  const url=URL.createObjectURL(blob);snapshots.add(url);const a=document.createElement('a');
  a.href=url;a.download=name.replace('.png','-'+Date.now()+'.png');a.textContent='Download '+a.download;
  $('capture-files').append(a);captureStatus((source.alpha?'Transparent source PNG prepared.':'Opaque LCD PNG prepared.')+(snapshots.size>=12?' Download and clear snapshots before preparing another.':''));refreshCapture();
 })){pendingSnapshots--;captureStatus('PNG snapshot unavailable for the current source.');refreshCapture();}
});
$('capture-clear').addEventListener('click',clearSnapshots);
$('capture-native').addEventListener('click',()=>{
 const source=currentSource();if(!source)return;
 source.record.scrollIntoView?.({block:'center'});focusElement(source.recordFocus);
 captureStatus('Use the active tool’s own capture or input controls. No second recorder is started here.');
});
window.addEventListener('pagehide',()=>{projection.close();clearSnapshots();});

function release({restoreFocus=false}={}){
 if(!active)return true;
 const doc=activeDocument();
 const blocked=switchGuard(active,doc);
 if(blocked){$('tool-status').textContent=blocked;return false;}
 if(!window.confirm('Leave '+tools[active].label+'? Save or download anything you want to keep first. Its local view will be reset.'))return false;
 const previous=active;
 $('tool-frame-host').replaceChildren();frame=null;active='';$('tool-panel').hidden=true;refreshCapture();
 buttons.forEach(b=>b.setAttribute('aria-pressed','false'));
 $('tool-status').textContent='Tool closed. Choose another tool.';
 if(restoreFocus)focusElement(toolButton(previous));
 return true;
}
function mount(id){
 const item=tools[id];if(!item)return;
 if(externalLease){$('tool-status').textContent='Close the separate device tool and acknowledge it first.';return;}
 if(active===id){$(id==='live'||id==='mask'?'capture-workspace':'tool-panel').scrollIntoView({block:'start'});focusElement(workspaceHeading(id));return;}
 if(!release())return;
 active=id;if(id==='live'||id==='mask')lastVisual=id;$('tool-kind').textContent=item.kind;$('tool-title').textContent=item.label;$('tool-description').textContent=item.description;
 $('tool-help').href=item.guide;$('tool-external').href=item.source;
 // A single browsing context per cockpit, created only on explicit selection.
 frame=document.createElement('iframe');frame.title='MDMA '+item.label;frame.setAttribute('allow','midi; microphone; fullscreen');frame.allowFullscreen=true;const mounted=frame;frame.addEventListener('load',()=>{if(frame!==mounted)return;const doc=activeDocument();CockpitProjection.hideEmbeddedProjection(active,doc);refreshCapture();
  const focused=document.activeElement;
  if(!focused||focused===document.body||focused===toolButton(id))focusElement(workspaceHeading(id));
 });frame.src=item.source;
 $('tool-frame-host').replaceChildren(frame);$('tool-panel').hidden=false;refreshCapture();
 buttons.forEach(b=>b.setAttribute('aria-pressed',b.dataset.tool===id?'true':'false'));
 $('tool-status').textContent=item.label+' opened. Use only this device-facing tool; finish and close it before switching.';
 $(id==='live'||id==='mask'?'capture-workspace':'tool-panel').scrollIntoView({block:'start'});
}
buttons.forEach((button,index)=>{
 button.addEventListener('click',()=>mount(button.dataset.tool));
 button.addEventListener('keydown',e=>{
  let next;
  if(e.key==='ArrowRight'||e.key==='ArrowDown')next=(index+1)%buttons.length;
  else if(e.key==='ArrowLeft'||e.key==='ArrowUp')next=(index+buttons.length-1)%buttons.length;
  else if(e.key==='Home')next=0;else if(e.key==='End')next=buttons.length-1;else return;
  e.preventDefault();focusElement(buttons[next]);
 });
});
$('tool-close').addEventListener('click',()=>release({restoreFocus:true}));
$('external-closed').addEventListener('click',()=>{
 if(!externalLease)return;
 if(!window.confirm('Confirm the separate tool has stopped recording/transfers and is closed.'))return;
 externalLease=false;$('external-closed').hidden=true;$('tool-status').textContent='Separate tool cleared. Choose a tool.';focusElement(toolButton(externalTool));externalTool='';
});
window.addEventListener('beforeunload',e=>{if(active){e.preventDefault();e.returnValue='';}});

$('tool-external').addEventListener('click',e=>{
 // Never keep an embedded device client running while opening its fallback.
 const id=active,file=id&&tools[id].source;e.preventDefault();if(!file||!release())return;externalTool=id;projection.close();refreshCapture();
 const a=document.createElement('a');a.href=file;a.target='_blank';a.rel='noopener noreferrer';document.body.append(a);a.click();a.remove();
 externalLease=true;$('external-closed').hidden=false;$('tool-status').textContent='Separate-tab navigation requested. Close that tool and acknowledge it before using another device tool here.';focusElement($('external-closed'));
});
$('hub-form').addEventListener('submit',e=>{
 e.preventDefault();const url=hubUrl($('hub-address').value);
 if(!url){$('hub-status').textContent='Use the full temporary private IPv4 HTTP address displayed by the FM-1, with its port if shown. Enter the pairing code in the instrument Hub itself.';return;}
 const a=document.createElement('a');a.href=url;a.target='_blank';a.rel='noopener noreferrer';document.body.append(a);a.click();a.remove();
 $('hub-status').textContent='Hub navigation requested in a new tab. Pair there using the code shown by the FM-1.';
});
})();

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
let active='',frame=null,externalLease=false;
function release(){
 if(!active)return true;
 let doc;try{doc=frame?.contentDocument;}catch{}
 const blocked=switchGuard(active,doc);
 if(blocked){$('tool-status').textContent=blocked;return false;}
 if(!window.confirm('Leave '+tools[active].label+'? Save or download anything you want to keep first. Its local view will be reset.'))return false;
 $('tool-frame-host').replaceChildren();frame=null;active='';$('tool-panel').hidden=true;
 buttons.forEach(b=>b.setAttribute('aria-pressed','false'));
 $('tool-status').textContent='Tool closed. Choose another tool.';
 return true;
}
function mount(id){
 const item=tools[id];if(!item)return;
 if(externalLease){$('tool-status').textContent='Close the separate device tool and acknowledge it first.';return;}
 if(active===id){$('tool-panel').scrollIntoView({block:'start'});return;}
 if(!release())return;
 active=id;$('tool-kind').textContent=item.kind;$('tool-title').textContent=item.label;$('tool-description').textContent=item.description;
 $('tool-help').href=item.guide;$('tool-external').href=item.source;
 // A single browsing context per cockpit, created only on explicit selection.
 frame=document.createElement('iframe');frame.title='MDMA '+item.label;frame.setAttribute('allow','midi; microphone; fullscreen');frame.allowFullscreen=true;frame.src=item.source;
 $('tool-frame-host').replaceChildren(frame);$('tool-panel').hidden=false;
 buttons.forEach(b=>b.setAttribute('aria-pressed',b.dataset.tool===id?'true':'false'));
 $('tool-status').textContent=item.label+' opened. Use only this device-facing tool; finish and close it before switching.';
 $('tool-panel').scrollIntoView({block:'start'});
}
buttons.forEach(button=>button.addEventListener('click',()=>mount(button.dataset.tool)));
$('tool-close').addEventListener('click',release);
$('external-closed').addEventListener('click',()=>{
 if(!externalLease)return;
 if(!window.confirm('Confirm the separate tool has stopped recording/transfers and is closed.'))return;
 externalLease=false;$('external-closed').hidden=true;$('tool-status').textContent='Separate tool cleared. Choose a tool.';
});
window.addEventListener('beforeunload',e=>{if(active){e.preventDefault();e.returnValue='';}});

$('tool-external').addEventListener('click',e=>{
 // Never keep an embedded device client running while opening its fallback.
 const file=active&&tools[active].source;e.preventDefault();if(!file||!release())return;
 const a=document.createElement('a');a.href=file;a.target='_blank';a.rel='noopener noreferrer';document.body.append(a);a.click();a.remove();
 externalLease=true;$('external-closed').hidden=false;$('tool-status').textContent='Separate-tab navigation requested. Close that tool and acknowledge it before using another device tool here.';
});
$('hub-form').addEventListener('submit',e=>{
 e.preventDefault();const url=hubUrl($('hub-address').value);
 if(!url){$('hub-status').textContent='Use the full temporary private IPv4 HTTP address displayed by the FM-1, with its port if shown. Enter the pairing code in the instrument Hub itself.';return;}
 const a=document.createElement('a');a.href=url;a.target='_blank';a.rel='noopener noreferrer';document.body.append(a);a.click();a.remove();
 $('hub-status').textContent='Hub navigation requested in a new tab. Pair there using the code shown by the FM-1.';
});
})();

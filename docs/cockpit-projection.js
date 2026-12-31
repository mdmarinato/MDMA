/* SPDX-License-Identifier: GPL-3.0-only */
/* Shares an already-rendered canvas. It never acquires USB/MIDI/audio. */
(function(root){
'use strict';
const MATTE={black:'#000000',white:'#ffffff',key:'#00ff00'};
function sourceFor(kind,doc){
 if(!doc||doc.readyState==='loading')return null;
 const el=id=>doc.getElementById(id);
 if(kind==='live'){
  const canvas=el('display'),record=el('record');if(!canvas||!record)return null;
  const recordFocus=record.disabled?[el('sources'),el('ports')].find(e=>e&&!e.disabled)||record:record;
  return {kind,canvas,record,recordFocus,matte:MATTE.black,alpha:false,pixelated:true,label:'FM-1 LCD',capture:'Live Visual records the LCD plus MIDI/event files, with optional selected audio. PNG is an opaque black-matte screen frame.'};
 }
 if(kind==='mask'){
  const canvas=el('mask'),record=el('record'),finish=el('finish'),matte=el('matte');
  if(!canvas||!record||!finish||!matte)return null;
  const control=finish.disabled?record:finish,recordFocus=control.disabled?[el('midi-permission'),el('start')].find(e=>e&&!e.disabled)||control:control;
  return {kind,canvas,record:control,recordFocus,matte:MATTE[matte.value]||MATTE.black,alpha:true,pixelated:false,label:'Psychedelic mask',capture:'Visual mode records opaque WebM with its selected matte and optional audio. Manual markers export separately as JSON. PNG keeps the mask canvas alpha.'};
 }
 return null;
}
function hideEmbeddedProjection(kind,doc){
 if(!sourceFor(kind,doc))return false;
 const ids=kind==='live'?['full']:['project','full','snapshot'];
 // Suppress only duplicated projection/snapshot controls. Recording and
 // device permissions remain the native tool's own, unchanged.
 for(const id of ids){const el=doc.getElementById(id);if(el){el.hidden=true;el.style?.setProperty('display','none','important');}}
 if(kind==='mask'){const clear=doc.getElementById('clear-files');if(clear)clear.textContent='Clear prepared WebM and marker files';}
 return true;
}
function paint(target,source){
 if(!target)return false;
 const canvas=source?.canvas;
 const width=canvas?.width||1280,height=canvas?.height||720;
 if(target.width!==width)target.width=width;
 if(target.height!==height)target.height=height;
 const ctx=target.getContext('2d',{alpha:false});
 if(!ctx)return false;
 const matte=source?.matte||MATTE.black;
 ctx.fillStyle=matte;ctx.fillRect(0,0,width,height);
 target.style.background=matte;target.style.imageRendering=source?.pixelated?'pixelated':'auto';
 if(canvas)ctx.drawImage(canvas,0,0);
 return !!canvas;
}
function snapshot(source,done){
 if(!source?.canvas||typeof source.canvas.toBlob!=='function')return false;
 // The mask keeps original alpha. The LCD contract is opaque even before
 // the first hardware frame paints: explicitly fill a fresh black matte and
 // copy the LCD, rather than assuming an unpainted source canvas is opaque.
 let canvas=source.canvas;
 try{
  if(!source.alpha){
   canvas=source.canvas.ownerDocument?.createElement('canvas');
   if(!canvas||!paint(canvas,source))return false;
  }
  canvas.toBlob(blob=>done(blob,'mdma-'+(source.kind==='live'?'lcd':'mask')+'.png'),'image/png');
 }catch{return false;}
 return true;
}
class Projection{
 constructor(host,getSource,status){this.host=host;this.getSource=getSource;this.status=status;this.popup=null;this.doc=null;this.canvas=null;this.frame=null;}
 open(){
  if(this.popup&&!this.popup.closed){try{if(this.popup.document===this.doc){this.popup.focus();return true;}}catch{}this.reset();}
  if(!this.getSource()){this.status('Choose a visual source first.');return false;}
  const popup=this.host.open('','_blank','popup,width=960,height=580');
  if(!popup){this.status('Projection blocked. Allow a popup for this local cockpit.');return false;}
  try{
   const doc=popup.document,canvas=doc.createElement('canvas'),button=doc.createElement('button');
   doc.title='MDMA performance projection';doc.body.replaceChildren();doc.body.style.cssText='margin:0;background:#000;display:grid;place-items:center;min-height:100vh;overflow:hidden';
   canvas.setAttribute('aria-label','Current MDMA visual projection');canvas.tabIndex=0;canvas.style.cssText='display:block;max-width:100vw;max-height:100vh;object-fit:contain';
   button.textContent='Full screen (F)';button.style.cssText='position:fixed;top:12px;right:12px;z-index:1;padding:10px';
   const fullscreen=()=>{if(doc.fullscreenElement)doc.exitFullscreen?.().catch(()=>{});else canvas.requestFullscreen?.().catch(()=>this.status('Projection fullscreen unavailable.'));};
   button.onclick=fullscreen;
   doc.addEventListener('keydown',e=>{if(e.key.toLowerCase()==='f'&&!e.ctrlKey&&!e.altKey&&!e.metaKey&&!e.repeat){e.preventDefault();fullscreen();}});
   doc.addEventListener('fullscreenchange',()=>{button.hidden=!!doc.fullscreenElement;if(doc.fullscreenElement)canvas.focus?.();else button.focus?.();});
   doc.body.append(canvas,button);button.focus?.();
   this.popup=popup;this.doc=doc;this.canvas=canvas;this.tick();
   this.status('Projection opened. Press F for fullscreen; Escape exits. Recording remains in the active tool.');return true;
  }catch(e){try{popup.close();}catch{}this.reset();this.status('Projection unavailable: '+e.message);return false;}
 }
 tick(){
  const popup=this.popup;
  if(!popup||popup.closed){this.reset();this.status('Projection closed.');return;}
  try{
   if(popup.document!==this.doc){this.reset();this.status('Projection window navigated away.');return;}
   const source=this.getSource();
   paint(this.canvas,source);this.doc.body.style.background=source?.matte||MATTE.black;
   this.frame=popup.requestAnimationFrame(()=>this.tick());
  }catch{this.reset();this.status('Projection stopped; reopen it from the cockpit.');}
 }
 reset(){
  if(this.popup&&this.frame!==null){try{this.popup.cancelAnimationFrame(this.frame);}catch{}}
  this.popup=this.doc=this.canvas=this.frame=null;
 }
 close(){
  const p=this.popup,d=this.doc;this.reset();
  if(p&&!p.closed){try{if(p.document===d)p.close();}catch{}}
  this.status('Projection closed.');
 }
}
const api={sourceFor,hideEmbeddedProjection,paint,snapshot,Projection};
if(typeof module!=='undefined'&&module.exports)module.exports=api;else root.CockpitProjection=api;
})(typeof globalThis!=='undefined'?globalThis:this);

/* SPDX-License-Identifier: GPL-3.0-only */
/* Simulated same-origin lifecycle on actual checkout HTML and entry script.
 * This is not a browser, canvas-pixel, USB or MediaRecorder qualification. */
const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict'),path=require('node:path');
const docs=path.resolve(__dirname,'../../docs');
const Projection=require('../../docs/cockpit-projection.js');
const files=Object.fromEntries(['performance-cockpit.html','live.html','backup.html','visual-mask.html'].map(f=>[f,fs.readFileSync(path.join(docs,f),'utf8')]));
const trace=[],confirmations=[],navigation=[],pendingFrames=[],urls=new Set();
let confirm=true,opened=0,closed=0,focused=0,maxMounted=0,nextURL=0;
class Element{
 constructor(tag,attrs='',text=''){
  this.tagName=tag.toUpperCase();this.id=(attrs.match(/\bid="([^"]+)"/)||[])[1]||'';this.dataset={tool:(attrs.match(/\bdata-tool="([^"]+)"/)||[])[1]};
  this.disabled=/(?:^|\s)disabled(?:\s|$)/.test(attrs);this.hidden=/(?:^|\s)hidden(?:\s|$)/.test(attrs);
  this.textContent=text.replace(/<[^>]+>/g,'').trim();this.value=(attrs.match(/\bvalue="([^"]+)"/)||[])[1]||'';
  this.width=Number((attrs.match(/\bwidth="(\d+)"/)||[])[1])||0;this.height=Number((attrs.match(/\bheight="(\d+)"/)||[])[1])||0;
  this.children=[];this.listeners={};this.attributes={};this.style={setProperty:(k,v)=>{this.style[k]=v;}};
  this.classList={contains:c=>((attrs.match(/\bclass="([^"]+)"/)||[])[1]||'').split(/\s+/).includes(c)};
 }
 addEventListener(n,fn){(this.listeners[n]??=[]).push(fn);}
 dispatch(n,event={}){for(const fn of this.listeners[n]||[])fn({preventDefault(){},...event});}
 click(){if(this.disabled)return;this.focus();if(this.tagName==='A'&&this.href)navigation.push(this.href);this.dispatch('click');}
 setAttribute(k,v){this.attributes[k]=v;}
 replaceChildren(...items){
  if(this.id==='tool-frame-host'){
   for(const child of this.children)if(child.tagName==='IFRAME')trace.push(['unmount',child.src]);
   maxMounted=Math.max(maxMounted,items.filter(c=>c.tagName==='IFRAME').length);
  }
  this.children=items;
 }
 append(...items){this.children.push(...items);}
 remove(){}
 scrollIntoView(){}
 focus(){if(this.disabled||this.hidden)return;this.focused=true;focused++;if(this.ownerDocument)this.ownerDocument.activeElement=this;}
 getContext(type,opts){assert.equal(type,'2d');assert.deepEqual(opts,{alpha:false});return {fillStyle:'#000',fillRect:(...a)=>trace.push(['matte',...a]),drawImage:(src)=>trace.push(['draw',src.id])};}
 toBlob(done,mime){assert.equal(mime,'image/png');done({source:this.id});}
}
function parse(file){
 const text=files[file],map=new Map(),buttons=[];
 for(const match of text.matchAll(/<([a-z][\w-]*)\b([^<>]*\bid="[^"]+"[^<>]*)>/gi)){
  const [all,tag,attrs]=match,end=match.index+all.length;
  const raw=tag.toLowerCase()==='button'?text.slice(end,text.indexOf('</button>',end)):'';
  const element=new Element(tag,attrs,raw);
  assert(!map.has(element.id),'duplicate actual HTML ID '+element.id);map.set(element.id,element);
 }
 for(const match of text.matchAll(/<button\b([^<>]*\bdata-tool="[^"]+"[^<>]*)>(.*?)<\/button>/gi))buttons.push(new Element('button',match[1],match[2]));
 const doc={readyState:'complete',body:new Element('body'),getElementById:id=>map.get(id)||null,querySelectorAll:q=>q==='[data-tool]'?buttons:[],createElement:tag=>new Element(tag,tag==='canvas'?'id="lcd-matte-copy"':''),buttons};
 doc.activeElement=doc.body;doc.body.ownerDocument=doc;for(const e of [...map.values(),...buttons])e.ownerDocument=doc;
 if(file==='visual-mask.html')doc.getElementById('matte').value='key';
 return doc;
}
const document=parse('performance-cockpit.html'),el=id=>{const e=document.getElementById(id);assert(e,'actual cockpit ID '+id);return e;};
const choose=id=>{const b=document.buttons.find(x=>x.dataset.tool===id);assert(b);b.click();};
const load=()=>{
 const f=el('tool-frame-host').children[0];assert(f&&f.tagName==='IFRAME');assert(files[f.src]);f.contentDocument=parse(f.src);trace.push(['mount',f.src]);f.dispatch('load');return f.contentDocument;
};
const popupDoc={title:'',body:new Element('body'),createElement:t=>new Element(t),addEventListener(){}};
const popup={document:popupDoc,closed:false,requestAnimationFrame(fn){pendingFrames.push(fn);return pendingFrames.length;},cancelAnimationFrame(){},focus(){},close(){this.closed=true;closed++;}};
const handlers={};
const window={confirm(message){confirmations.push(message);return confirm;},open(){opened++;return popup;},addEventListener(n,fn){handlers[n]=fn;}};
const URL={createObjectURL(blob){const u='blob:'+blob.source+':'+(++nextURL);urls.add(u);return u;},revokeObjectURL(u){urls.delete(u);}};
vm.runInNewContext(fs.readFileSync(path.join(docs,'performance-cockpit.js'),'utf8'),{document,window,URL,CockpitProjection:Projection,console});
assert.equal(el('tool-frame-host').children.length,0);assert(el('capture-workspace').hidden);
const liveButton=document.buttons.find(e=>e.dataset.tool==='live'),maskButton=document.buttons.find(e=>e.dataset.tool==='mask'),cityButton=document.buttons.find(e=>e.dataset.tool==='city');
liveButton.focus();liveButton.dispatch('keydown',{key:'ArrowRight'});assert.equal(document.activeElement,maskButton);assert.equal(el('tool-frame-host').children.length,0);
maskButton.dispatch('keydown',{key:'End'});assert.equal(document.activeElement,cityButton);cityButton.dispatch('keydown',{key:'Home'});assert.equal(document.activeElement,liveButton);

choose('live');assert.equal(el('tool-frame-host').children[0].src,'live.html');assert(el('capture-project').disabled);
const live=load(),ld=id=>live.getElementById(id);
assert.equal(el('capture-source').textContent,'FM-1 LCD');assert.equal(document.activeElement,el('capture-source'));assert(ld('full').hidden);assert(!ld('record').hidden);
el('capture-project').click();assert.equal(opened,1);assert.equal(popupDoc.body.children[0].width,720);assert.deepEqual(trace.at(-1),['draw','display']);
const beforeLCD=trace.length;el('capture-png').click();assert.equal(urls.size,1);assert.match(el('capture-files').children[0].download,/mdma-lcd/);assert(trace.slice(beforeLCD).some(t=>t[0]==='matte'));assert(trace.slice(beforeLCD).some(t=>t[0]==='draw'&&t[1]==='display'));
el('capture-native').click();assert(ld('sources').focused);assert(!ld('record').focused);
ld('connect').textContent='Disconnect';ld('ports').disabled=true;choose('mask');assert.equal(el('tool-frame-host').children[0].src,'live.html');assert.match(el('tool-status').textContent,/Disconnect/);
ld('connect').textContent='Connect';ld('ports').disabled=false;confirm=false;choose('mask');assert.equal(el('tool-frame-host').children[0].src,'live.html');confirm=true;
choose('mask');assert.equal(el('tool-frame-host').children[0].src,'visual-mask.html');const before=trace.length;pendingFrames.shift()();assert(!trace.slice(before).some(t=>t[0]==='draw'));
const mask=load(),md=id=>mask.getElementById(id);
assert.equal(el('capture-source').textContent,'Psychedelic mask');assert.equal(document.activeElement,el('capture-source'));for(const id of ['project','full','snapshot'])assert(md(id).hidden);
assert(!md('record').hidden&&!md('finish').hidden);
pendingFrames.shift()();assert.equal(opened,1);assert.equal(popupDoc.body.children[0].width,1280);assert.equal(popupDoc.body.children[0].style.background,'#00ff00');assert.deepEqual(trace.at(-1),['draw','mask']);
el('capture-png').click();assert.equal(urls.size,2);assert.match(el('capture-files').children[1].download,/mdma-mask/);
md('finish').disabled=false;choose('city');assert.match(el('tool-status').textContent,/recording/);
md('finish').disabled=true;md('midi-permission').disabled=true;choose('city');assert.match(el('tool-status').textContent,/Disconnect MIDI/);
md('midi-permission').disabled=false;md('start').disabled=true;choose('city');assert.match(el('tool-status').textContent,/audio input/);
md('start').disabled=false;choose('city');assert.equal(el('tool-frame-host').children[0].src,'backup.html');const city=load();
assert(el('capture-project').disabled);pendingFrames.shift()();assert.equal(popupDoc.body.children[0].style.background,'#000000');
city.getElementById('work').disabled=true;choose('live');assert.match(el('tool-status').textContent,/transfer/);
city.getElementById('work').disabled=false;el('capture-close').click();assert.equal(document.activeElement,maskButton);el('tool-external').dispatch('click');assert.equal(el('tool-frame-host').children.length,0);assert.equal(closed,1);assert.equal(navigation.at(-1),'backup.html');
choose('live');assert.match(el('tool-status').textContent,/acknowledge/);assert.equal(el('tool-frame-host').children.length,0);
el('external-closed').click();assert.equal(document.activeElement,cityButton);choose('live');load();el('tool-close').click();assert.equal(document.activeElement,liveButton);assert.equal(el('tool-frame-host').children.length,0);
assert(!el('capture-workspace').hidden);el('capture-clear').click();assert.equal(urls.size,0);assert(el('capture-workspace').hidden);assert.equal(document.activeElement,liveButton);
handlers.pagehide();assert.equal(maxMounted,1);assert.equal(opened,1);assert.equal(closed,1);
console.log('Actual cockpit HTML/entry script in simulated same-origin DOM: lazy one-frame lifecycle, keyboard focus navigation/restoration, blocked/confirmed switching, shared one-popup LCD→mask→blank, original PNG links, native record focus, external lease, cleanup PASS');

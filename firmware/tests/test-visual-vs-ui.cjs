/* SPDX-License-Identifier: GPL-3.0-only */
/* Simulated DOM/event entry: no browser or actual USB device claim. */
const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict'),path=require('node:path');
const docs=path.resolve(__dirname,'../../docs');
const html=fs.readFileSync(path.join(docs,'visual-mask.html'),'utf8');
class Element{
 constructor(id){this.id=id;this.disabled=false;this.value='';this.options=[];this.textContent='';this.hidden=false;}
 replaceChildren(...items){this.options=items;this.value=items[0]?.value||'';}
 append(item){this.options.push(item);}
}
class Option{constructor(text,value){this.text=text;this.value=value;}}
(async()=>{
 const elements=new Map([...html.matchAll(/\bid="([^"]+)"/g)].map(m=>[m[1],new Element(m[1])]));
 const el=id=>{assert(elements.has(id),'Missing real HTML ID '+id);return elements.get(id);};
 for(const [id,value] of [['signal-mode','midi'],['motion','auto'],['matte','black'],['mode','prism'],['palette','prisma']])el(id).value=value;
 el('mask').getContext=()=>({});el('mask').width=1280;el('mask').height=720;
 const calls=[],sent=[];
 const port=(type,id)=>({type,id,name:'MDMA FM-1',state:'connected',async open(){calls.push('open:'+id);},async close(){calls.push('close:'+id);},addEventListener(n,fn){assert.equal(n,'midimessage');this.listener=fn;},removeEventListener(n,fn){assert.equal(this.listener,fn);this.listener=null;},send(d){assert.equal(type,'output');sent.push([...d]);}});
 const input=port('input','in'),output=port('output','out');
 const navigator={mediaDevices:{enumerateDevices:async()=>[]},requestMIDIAccess:async opts=>{calls.push('permission:'+opts.sysex);return {sysexEnabled:opts.sysex,inputs:new Map([['in',input]]),outputs:new Map([['out',output]])};}};
 const callbacks={};const window={matchMedia:()=>({matches:false}),addEventListener:(name,fn)=>callbacks[name]=fn};window.self=window.top=window;
 const context={window,document:{getElementById:el},navigator,Option,VisualSignals:require('../../docs/visual-signals.js'),VisualVS:require('../../docs/visual-vs.js'),performance:{now:()=>0},crypto:{getRandomValues:a=>{a[0]=41;return a;}},requestAnimationFrame:()=>1,setInterval:()=>1,clearInterval(){},cancelAnimationFrame(){},URL,console};
 vm.runInNewContext(fs.readFileSync(path.join(docs,'visual-mask.js'),'utf8'),context);
 await new Promise(setImmediate);
 assert.equal(sent.length,0);assert.equal(calls.length,0);assert(!el('vs-permission').disabled&&!el('midi-permission').disabled);
 await el('vs-permission').onclick();assert.equal(calls[0],'permission:true');
 el('vs-in').value='in';el('vs-out').value='out';el('vs-in').onchange();assert(!el('vs-connect').disabled);
 await el('vs-connect').onclick();assert(el('midi-permission').disabled&&el('midi-demo').disabled&&!el('vs-disconnect').disabled);
 assert.deepEqual(sent,[[0xf0,0x7d,0x56,0x53,0,1,42,0xf7]]);let prevented=false;el('back-cockpit').onclick({preventDefault(){prevented=true;}});assert(prevented);
 input.listener({data:[0xf8]});assert.equal(sent.length,1);
 await el('vs-disconnect').onclick();assert.deepEqual(sent.at(-1),[0xf0,0x7d,0x56,0x53,3,1,42,0xf7]);assert(!el('midi-permission').disabled);prevented=false;el('back-cockpit').onclick({preventDefault(){prevented=true;}});assert(!prevented);
 await el('midi-permission').onclick();assert(calls.includes('permission:false'));
 el('midi-port').value='in';el('midi-port').onchange();await el('midi-connect').onclick();
 assert(el('vs-permission').disabled&&!el('midi-disconnect').disabled);assert.equal(sent.length,2);
 el('midi-disconnect').onclick();await new Promise(setImmediate);assert(!el('vs-permission').disabled);
 console.log('Simulated actual visual-mask script entry: explicit SysEx vs standard permission, mutually exclusive controls/leases, selected endpoint HELLO/STOP only, no echo PASS');
})().catch(e=>{console.error(e);process.exitCode=1;});

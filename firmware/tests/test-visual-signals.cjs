/* SPDX-License-Identifier: GPL-3.0-only */
const assert=require('node:assert/strict');
const {Signals,Fixture,midiAccess}=require('../../docs/visual-signals.js');
(async()=>{
 const s=new Signals(),wave=new Float32Array(1024);
 assert.equal(s.snapshot(0).count,0);
 assert(s.accept([0xfa],0));
 for(let i=0;i<24;i++)assert(s.accept([0xf8],i*60000/120/24));
 const one=s.snapshot(479.17);
 assert(one.running&&one.clock);assert(Math.abs(one.tempo-120)<.01);assert(one.beat>=1);
 assert(s.accept([0x90,64,100],480));assert(s.snapshot(480).held);assert(s.snapshot(480).energy>.7);
 s.geometry(wave,480);const first=wave.slice();assert(first.every(Number.isFinite));
 assert(s.accept([0xb0,74,10],481));s.geometry(wave,481);assert.notDeepEqual(first,wave);
 assert(s.accept([0xc0,6],482));assert.deepEqual(s.snapshot(482).program,{channel:1,value:6});const before=wave.slice();s.geometry(wave,482);assert.notDeepEqual(before,wave);
 assert(s.accept([0x90,64,0],483));assert(!s.snapshot(483).held);
 assert(s.accept([0x91,67,100],484));assert(s.accept([0xb1,123,0],485));assert(!s.snapshot(485).held);
 assert(s.accept([0xfc],486));assert(!s.snapshot(486).running);assert.equal(s.snapshot(486).energy,0);
 assert.equal(s.snapshot(1200).clock,false);assert.equal(s.snapshot(1200).stale,true);
 assert(s.accept([0xfb],1201));assert(s.snapshot(1201).running);
 const count=s.snapshot(1201).count;
 for(const d of [[0xf0,125,0,247],[0x90,128,100],[0x90,60],[0xf8,1],[0xc0,0,0],[0x80,-1,0],[0x70,60,100],[0xf1]])assert(!s.accept(d,1202));
 assert(!s.accept([0xf8],100));assert.equal(s.snapshot(1203).count,count);
 for(let i=0;i<100000;i++)s.accept([0xf8],1203+i*21);
 assert.equal(s.notes.length,2048);assert(s.ticks<24*64*4);assert(!('events' in s));
 const a=new Signals(),b=new Signals(),fa=new Fixture(a),fb=new Fixture(b);
 for(const t of [0,123,499,501,1000,2400,7990,8005,8100,20000,100000]){
  const ta=fa.advance(t),tb=fb.advance(t);assert.equal(ta,tb);assert.deepEqual(a.snapshot(ta),b.snapshot(tb));
  const x=new Float32Array(128),y=new Float32Array(128);a.geometry(x,ta);b.geometry(y,tb);assert.deepEqual(x,y);
 }
 assert.match((await midiAccess({})).error,/unavailable/);
 assert.match((await midiAccess({requestMIDIAccess:async options=>{assert.deepEqual(options,{sysex:false});throw Error('Permission denied');}})).error,/Permission denied/);
 const access={inputs:new Map(),outputs:new Map()};assert.deepEqual(await midiAccess({requestMIDIAccess:async options=>{assert.deepEqual(options,{sysex:false});return access;}}),{access,error:null});
 console.log('Bounded receive-only MIDI visual adapter: transport/tempo/expiry, note/CC/program geometry, malformed messages, 100k clocks, deterministic fixture and denied/unavailable MIDI access PASS');
})().catch(e=>{console.error(e);process.exitCode=1;});

// SPDX-License-Identifier: GPL-3.0-only
// Run the actual embedded City Designer module without a browser or audio device.
import assert from 'node:assert/strict';
import vm from 'node:vm';
import {gunzipSync} from 'node:zlib';
import {readFileSync,writeFileSync,mkdirSync} from 'node:fs';
import {join} from 'node:path';

const source=readFileSync(new URL('../../docs/backup.html',import.meta.url),'utf8').split('<script>')[1];
const module=new WebAssembly.Module(gunzipSync(Buffer.from(source.match(/const embeddedCore='([^']+)'/)[1],'base64')));
const shared=source.split('// Browser controls')[0];
const audio=source.slice(source.indexOf('function makeWav'),source.indexOf('// Browser export controls'));
const {fresh,addCity,row,step,upgrade,bounce,makeWav,makeMidi}=vm.runInNewContext(shared+audio+
  '\n({fresh,addCity,row,step,upgrade,bounce,makeWav,makeMidi})',{atob,btoa,Uint8Array,WebAssembly,setTimeout});
// Optional published reference. Compare the actual embedded engines
// using identical MGR6 input, including note-on and note-off timing.
if(process.env.MDMA_REFERENCE_EDITOR){
  const previous=readFileSync(process.env.MDMA_REFERENCE_EDITOR,'utf8');
  const data=previous.match(/const embeddedCore='([^']+)'/)[1];
  const reference=new WebAssembly.Module(gunzipSync(Buffer.from(data,'base64')));
  for(let bank=0;bank<19;bank++){
    const input=fresh();
    if(bank<3)input[4]=bank;
    else addCity(input,bank);
    const a=await bounce(reference,input,63,1);
    const b=await bounce(module,input,63,1);
    for(const key of ['pcm','events','ends'])
      assert.deepEqual(b[key],a[key],'MGR6 bank '+bank+' changed '+key);
  }
  console.log('All 19 MGR6 mixes and event streams match the reference.');
}
// Print matched pairs independently of the full measurement sweep.
if(process.env.MDMA_LISTEN){
  const dest=process.env.MDMA_LISTEN;
  mkdirSync(dest,{recursive:true});
  for(const [bank,city] of [[5,'Babilonia'],[18,'Sao-Paulo']]){
    for(const [label,banks] of [['Bass',[0,0,0,0,4,72,82,0]],['Lead',[4,0,86,85,0,0,0,88]],['Both',[4,0,86,85,4,72,82,88]]]){
      const pair=[];
      for(const [scene,name] of [[1,'Groove'],[2,'Tension']]){
        const input=upgrade(fresh());addCity(input,bank);
        row(input)[0]=132;row(input)[1]=scene;
        input.set(banks,4556);
        const take=await bounce(module,input,63,4);
        assert.equal(take.clipped,0);
        assert.ok(take.rms>0);
        pair.push({take,name});
      }
      const target=Math.min(...pair.map(p=>p.take.rms));
      for(const {take,name} of pair){
        const scaled=take.pcm.map(v=>Math.round(v*target/take.rms));
        writeFileSync(join(dest,city+'-'+label+'-'+name+'.wav'),Buffer.from(makeWav(scaled)));
      }
      console.log(city,label,target);
    }
  }
}
const b=upgrade(fresh());
const dir=process.argv[2];
if(dir)mkdirSync(dir,{recursive:true});
const report=[];
async function print(bytes,mask,bars,label,stride=1){
  const t=await bounce(module,bytes,mask,bars,stride);
  assert.equal(t.frames,Math.floor(661500/row(bytes)[0])*16*bars);
  assert.equal(t.clipped,0);
  assert.ok(t.peak>0 && t.rms>0 && Math.abs(t.phase)<=1.000001,label+' silent or invalid');
  const wav=Buffer.from(makeWav(t.pcm));
  assert.equal(wav.readUInt32LE(40),t.frames*4);
  assert.equal(wav.readUInt32LE(24),44100);
  report.push({label,frames:t.frames,peak:t.peak,rms:t.rms,phase:t.phase,clipped:t.clipped});
  if(dir)writeFileSync(join(dir,label+'.wav'),wav);
  return t;
}
// Parse the actual SMF rather than checking the header alone.
function readMidi(data,bars){
  const bytes=Buffer.from(data);
  assert.equal(bytes.readUInt16BE(12),480);
  assert.equal(bytes.readUInt32BE(18),bytes.length-22);
  const held=new Map(),notes=[];
  let i=22,tick=0;
  while(i<bytes.length){
    let delta=0;
    do{delta=(delta<<7)+(bytes[i]&127)}while(bytes[i++]&128);
    tick+=delta;
    const cmd=bytes[i++],key=bytes[i++],v=bytes[i++];
    if(cmd===255){
      if(key===47){assert.equal(i,bytes.length);break}
      assert.equal(key,81);i+=v;continue;
    }
    const id=(cmd&15)*128+key;
    if((cmd&240)===144){
      assert.ok(v>0 && v<=127 && !held.has(id),'overlapping note');
      held.set(id,tick);
    }else{
      assert.equal(cmd&240,128);
      assert.ok(held.get(id)<tick,'empty or orphaned note');
      notes.push([cmd&15,key,held.get(id),tick]);
      held.delete(id);
    }
  }
  assert.equal(held.size,0);
  assert.equal(tick,1920*bars);
  return notes;
}
const mix=await print(b,63,1,'Mix');
const midi=Buffer.from(makeMidi(mix.events,row(b)[0],mix.frames,mix.ends));
assert.equal(midi.toString('ascii',0,4),'MThd');
assert.equal(midi.readUInt32BE(18),midi.length-22);
assert.ok(midi.length>50);
readMidi(midi,1);
const phrase=b.slice();
phrase.set([1,0,86,85],4556);
const phrased=await print(phrase,63,4,'Phrase');
const renderMidi=(t,b)=>makeMidi(t.events,row(b)[0],t.frames,t.ends);
const performance=renderMidi(phrased,phrase);
if(dir)writeFileSync(join(dir,'Phrase.mid'),performance);
const lead=readMidi(performance,4).filter(([channel])=>channel===2);
assert.ok(lead.length>8 && lead.length<64);
assert.ok(lead.some(([,,start,end])=>end-start>180),'no sustained Lead');
assert.ok(lead.some(([,,,end],i)=>i+1<lead.length && end<lead[i+1][2]),'no Lead rests');
const manual=phrase.slice();
row(manual)[0]=137;row(manual)[113]=0;
for(let i=0;i<16;i++)step(manual,3,i,[60,-2,-1,64,-1][i]??-1);
const take=await bounce(module,manual,63,1);
assert.deepEqual(readMidi(renderMidi(take,manual),1).filter(([c])=>c===2),
  [[2,60,0,240],[2,64,360,480]]);
const bass=phrase.slice();
bass.set([1,72,82,88],4560);
const full=await print(bass,63,4,'Bass-Synth');
const bassMidi=readMidi(renderMidi(full,bass),4).filter(([channel])=>channel===0);
assert.ok(bassMidi.length>8 && bassMidi.length<64);
assert.ok(bassMidi.some(([,,start,end])=>end-start>180),'no Bass ties');
assert.ok(bassMidi.some(([,,,end],i)=>i+1<bassMidi.length && end<bassMidi[i+1][2]),'no Bass gaps');
if(dir)writeFileSync(join(dir,'Bass-Synth.mid'),renderMidi(full,bass));
const hand=bass.slice();
row(hand)[113]=0;
for(let i=0;i<16;i++)step(hand,1,i,[45,-2,-1,52,-1][i]??-1);
const played=await bounce(module,hand,63,1);
assert.deepEqual(readMidi(renderMidi(played,hand),1).filter(([c])=>c===0),
  [[0,45,0,240],[0,52,360,480]]);
// Keep notes, swing, FX and random sequences fixed for the tone comparison.
for(const [mask,index,name] of [[2,4562,'Bass'],[8,4563,'Lead']]){
  const dry=bass.slice();dry[index]=0;
  const a=await print(dry,mask,dir?4:1,name+'-line');
  const b=await print(bass,mask,dir?4:1,name+'-blend');
  assert.deepEqual(a.events,b.events);
  assert.deepEqual(a.ends,b.ends);
  assert.notDeepEqual(a.pcm,b.pcm);
}
const arranged=hand.slice();
arranged[4556]=arranged[4560]=5;
const cityTake=await bounce(module,arranged,63,1);
assert.deepEqual(readMidi(renderMidi(cityTake,arranged),1).filter(([c])=>c===0),
  [[0,45,0,240],[0,52,360,480]]);
if(dir)for(const mode of [4,5,6]){
  const v=bass.slice(),bars=4<<(mode-4);
  v[4556]=v[4560]=mode;
  const t=await print(v,63,bars,'City-'+bars);
  readMidi(renderMidi(t,v),bars);
  writeFileSync(join(dir,'City-'+bars+'.mid'),renderMidi(t,v));
}
const alien=bass.slice();row(alien)[32]=1;alien.fill(0,4562);
const bypass=alien.slice();bypass.fill(0,4560);
assert.deepEqual((await bounce(module,alien,2,1)).pcm,(await bounce(module,bypass,2,1)).pcm);
// Multiple rolls can land on the same tick or retrigger a key before note-off.
const rolls=new Uint32Array([400,0,1,100,0,0,1,80,1,0,1,110,79999,0,1,100]);
assert.deepEqual(readMidi(makeMidi(rolls,132,Math.floor(661500/132)*16,[]),1),
  [[9,36,0,10],[9,36,10,58],[9,36,1916,1920]]);
if(dir)writeFileSync(join(dir,'Mix.mid'),midi);
assert.deepEqual(mix.pcm,(await bounce(module,fresh(),63,1)).pcm);
for(const [i,name] of ['Drums','Bass','Pluck','Lead','Amb','Sparks'].entries()){
  const t=await print(b,1<<i,1,name);
  assert.deepEqual(t.events,mix.events);
}
for(const stride of [2,4])await print(b,1,1,'Drums-stride-'+stride,stride);
for(const bars of [2,4,8,16]){
  if(!dir && bars>2)break;
  const t=await bounce(module,b,63,bars);
  assert.equal(t.frames,mix.frames*bars);
  assert.deepEqual(t.pcm.slice(0,mix.pcm.length),mix.pcm);
}
for(const [i,name] of [[0,'Duck'],[8,'Energy'],[16,'Map']]){
  const v=b.slice();v[4508+i]=i===16?5:105;
  const t=await print(v,63,1,name);
  assert.notDeepEqual(t.pcm,mix.pcm);
}
console.log('Offline renderer passed synchronized WAV, MIDI, fixed drum rates and independent controls.');
if(dir){
  const colour=b.slice();
  // Exercise Bass filter, stereo space, colour and the output path.
  colour.set([80,60,88,54,96,76,0,1,0,0,1,1],4508+36);
  colour.set([16,80,48,12],4508+20);
  colour[4508+7]=80;
  colour[4508+34]=2;
  colour[4508+35]=1;
  const processed=await print(colour,63,4,'Master');
  assert.notDeepEqual(processed.pcm.slice(0,mix.pcm.length),mix.pcm);
  for(const [i,name] of ['Drums','Bass','Pluck','Lead','Amb','Sparks'].entries()){
    const v=b.slice();v[4508+36+i]=96;
    const wet=await print(v,1<<i,1,name+'-colour');
    const original=await bounce(module,b,1<<i,1);
    assert.deepEqual(wet.events,original.events);
    assert.notDeepEqual(wet.pcm,original.pcm,name+' colour is inaudible');
  }
  writeFileSync(join(dir,'measurements.json'),JSON.stringify(report,null,2));
  const recipes=[],cities=[];
  for(let bank=3;bank<19;bank++){
    const city=upgrade(fresh());addCity(city,bank);
    const r=row(city);r[0]=132;r[111]=0;r[113]=0;
    for(let scene=0;scene<4;scene++){
      r[1]=scene;
      const arranged=city.slice();
      arranged.set([4,0,86,85,4,72,82,88],4556);
      const take=await bounce(module,arranged,63,4);
      assert.equal(take.clipped,0);
      const notes=readMidi(renderMidi(take,arranged),4);
      const onsets=channel=>notes.filter(([c])=>c===channel).map(n=>n[2]);
      cities.push({bank,scene,bass:onsets(0),lead:onsets(2)});
      // Apply both optional banks to the same project and variations.
      for(const legacy of [true,false]){
        const copy=city.slice();
        if(!legacy)copy.set([1,0,86,85,1,72,82,88],4556);
        const t=await bounce(module,copy,63,4);
        assert.equal(t.clipped,0);
        readMidi(renderMidi(t,copy),4);
        const signatures={};
        for(const layer of [1,2,3]){
          const seq=[];
          for(let i=0;i<t.events.length;i+=4)if(t.events[i+1]===layer && t.events[i]<t.frames){
            seq.push([Math.round(t.events[i]*64/t.frames),Math.round(12*Math.log2(t.events[i+2])),t.events[i+3]]);
          }
          signatures[layer]={onsets:seq.map(n=>n[0]),intervals:seq.slice(1).map((n,j)=>n[1]-seq[j][1]),accents:seq.map(n=>n[2])};
        }
        if(!legacy)assert.notDeepEqual(signatures[1],recipes.at(-1).signatures[1]);
        recipes.push({bank,scene,legacy,signatures});
      }
    }
  }
  writeFileSync(join(dir,'arrangements.json'),JSON.stringify(cities,null,2));
  for(const part of ['bass','lead'])
    assert.equal(new Set(cities.map(r=>JSON.stringify(r[part]))).size,64,part);
  const groove=recipes.filter(r=>!r.legacy && r.scene===1);
  for(const layer of [1,3])
    assert.equal(new Set(groove.map(r=>JSON.stringify(r.signatures[layer].onsets))).size,16);
  writeFileSync(join(dir,'phrases.json'),JSON.stringify(recipes,null,2));
}

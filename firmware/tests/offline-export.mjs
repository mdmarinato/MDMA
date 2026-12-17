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
const {fresh,addCity,row,upgrade,bounce,makeWav,makeMidi}=vm.runInNewContext(shared+audio+
  '\n({fresh,addCity,row,upgrade,bounce,makeWav,makeMidi})',{atob,btoa,Uint8Array,WebAssembly,setTimeout});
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
const mix=await print(b,63,1,'Mix');
const midi=Buffer.from(makeMidi(mix.events,row(b)[0],mix.frames,mix.ends));
assert.equal(midi.toString('ascii',0,4),'MThd');
assert.equal(midi.readUInt32BE(18),midi.length-22);
assert.ok(midi.length>50);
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
  writeFileSync(join(dir,'measurements.json'),JSON.stringify(report,null,2));
  const recipes=[];
  for(let bank=3;bank<19;bank++){
    const city=fresh();addCity(city,bank);
    const r=row(city);r[0]=132;r[111]=0;r[113]=0;
    for(let scene=0;scene<4;scene++){
      r[1]=scene;
      for(const legacy of [true,false]){
        const copy=city.slice();
        if(legacy){row(copy).fill(0,99,105);row(copy)[2]=0}
        const t=await bounce(module,copy,63,1);
        const signatures={};
        for(const layer of [1,2,3]){
          const seq=[];
          for(let i=0;i<t.events.length;i+=4)if(t.events[i+1]===layer && t.events[i]<t.frames){
            seq.push([Math.round(t.events[i]*16/t.frames),Math.round(12*Math.log2(t.events[i+2])),t.events[i+3]]);
          }
          signatures[layer]={onsets:seq.map(n=>n[0]),intervals:seq.slice(1).map((n,j)=>n[1]-seq[j][1]),accents:seq.map(n=>n[2])};
        }
        recipes.push({bank,scene,legacy,signatures});
      }
    }
  }
  writeFileSync(join(dir,'phrases.json'),JSON.stringify(recipes,null,2));
}

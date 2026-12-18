// SPDX-License-Identifier: GPL-3.0-only
import {execFileSync} from 'node:child_process';
import {readFileSync,writeFileSync} from 'node:fs';
import {strict as assert} from 'node:assert';
import vm from 'node:vm';

const executable=process.argv[2];
const input=execFileSync(executable);
const target=new URL('../../docs/backup.html',import.meta.url);
const source=readFileSync(target,'utf8');
const data=[];
let pos=0;
while(pos<input.length){
  const end=input.indexOf(10,pos);
  assert(end>pos);
  const name=input.toString('ascii',pos,end).replace('@','Ú').replace('~','Á').replace('^','Ô').replace('\x60','Ã');
  pos=end+1;
  data.push([name,input.toString('base64',pos,pos+496+384)]);
  pos+=496+384;
}
assert.equal(data.length,19);
const file=source.replace(/^const factory=.*;$/m,'const factory='+JSON.stringify(data)+';');
if(process.argv.includes('--update'))writeFileSync(target,file);
else assert(source===file,'Regenerate the city table with --update');
const api=vm.runInNewContext(file.split('<script>')[1].split('// Browser controls')[0]+'\n({upgrade,packProject,wireBytes,expandProject,fresh,addCity,hit,toggle,decode,encode,step,variation,origin,tone,mode,mixer,eq,row,vary,stepCount,readPattern,stagePattern})',{atob,btoa,Uint8Array});
const bytes=api.fresh();
const verify=()=>assert.deepEqual(execFileSync(executable,['--verify'],{input:bytes}),Buffer.from(bytes));
verify();
assert.equal(api.hit(bytes,0,0),true);
api.toggle(bytes,0,0);
assert.equal(api.hit(bytes,0,0),false);
for(let bank=3;bank<8;bank++){api.addCity(bytes,bank);verify()}
assert.throws(()=>api.addCity(bytes,8));
assert.deepEqual(api.decode(api.encode(bytes)),bytes);
assert.throws(()=>api.decode({...api.encode(bytes),crc32:0}));
// Changing sound, EQ or a variation must preserve unrelated packed fields.
const original=bytes.slice(),r=api.row(bytes);
// Copy resolved hits across unrelated sounds, variations, cities and scenes.
// Dynamics, lane rules and bus locks belong to the destination.
const sourceDrums=api.readPattern(original,0);
for(const target of [original.slice(),api.upgrade(original)]){
  const capacity=target.length===4072?16:64;
  target[4]=1;
  api.row(target)[1]=3;
  api.origin(target,0,2);
  api.variation(target,0,6);
  target.set([33,22,5,3,2,1, 193,142,156,3,3,246, 49,145,10,246,0,0],3976);
  const saved=target.slice();
  const {next,changes}=api.stagePattern(target,0,sourceDrums);
  assert.ok(changes>0);
  assert.deepEqual(api.readPattern(next,0),sourceDrums);
  assert.deepEqual(next.slice(3976),target.slice(3976));
  assert.deepEqual(target,saved);
  const wire=api.wireBytes(next);
  assert.deepEqual(execFileSync(executable,['--verify'],{input:wire}),Buffer.from(wire));
  assert.throws(()=>api.stagePattern(target,1,sourceDrums),/Drums/);
  assert.throws(()=>api.readPattern(target,4),/no steps/);

  // With every record occupied, replace the last group with the first.
  // A transfer requiring two groups must fail without changing any bytes.
  api.variation(target,5,7);
  api.step(target,5,15,45);
  for(let i=4;i<capacity;i++)target.set([i,0,5,0,0,0],3976+6*i);
  assert.equal(api.stepCount(target),capacity);
  const fullTarget=target.slice(),notes=original.slice();
  for(const [i,n] of [24,-1,-2,96].entries())api.step(notes,2,i,n);
  const pattern=api.readPattern(notes,2);
  const moved=api.stagePattern(target,5,pattern);
  assert.equal(moved.slots,0);
  assert.equal(moved.changes,5);
  assert.deepEqual(api.readPattern(moved.next,5),pattern);
  assert.deepEqual(api.decode(api.encode(moved.next)),moved.next);
  const packed=api.wireBytes(moved.next);
  assert.deepEqual(execFileSync(executable,['--verify'],{input:packed}),Buffer.from(packed));
  api.step(notes,2,4,65);
  assert.throws(()=>api.stagePattern(target,5,api.readPattern(notes,2)),/memory full/);
  assert.deepEqual(target,fullTarget);
}
// A 16-record project can run out of compressed bytes well before 64.
// Reject a paste that fits the record pool but would make a save impossible.
const dense=api.upgrade(original);
for(let i=0;i<8;i++){
  const r=api.row(dense,i);
  r.fill(77,35,99);r.fill(77,115,459);r.fill(4,99,111);r[2]=4;
}
for(let i=0;i<16;i++)dense.set([i+1,0,1,2,3,4],3976+6*i);
assert.deepEqual(api.decode(api.encode(dense)),dense);
const beforePaste=dense.slice(),melody=api.fresh();
for(let i=0;i<16;i++)api.step(melody,3,i,64);
assert.throws(()=>api.stagePattern(dense,1,api.readPattern(melody,3)),/flash capacity/);
assert.deepEqual(dense,beforePaste);
console.log('Atomic drum and melody transfers passed across cities at both record limits.');
for(let l=0;l<6;l++){
  api.origin(bytes,l,1);
  api.variation(bytes,l,7);
  for(let k=0;k<4;k++){
    api.eq(r,l,k,k%2?6:-9);
    api.tone(bytes,l,k,k%2?20:-20);
    api.mode(bytes,l,k,1);
    api.mixer(r,l,k,11+k);
    api.mixer(r,l,k+4,127-k);
    assert.equal(api.eq(r,l,k),k%2?6:-9);
    assert.equal(api.tone(bytes,l,k),k%2?20:-20);
  }
  verify();
}
api.vary(bytes);
verify();
for(const l of [1,2,3,5])for(let i=0;i<16;i++){
  const note=[-1,-2,24,96][i%4];
  api.step(bytes,l,i,note);
  assert.equal(api.step(bytes,l,i),note);
}
assert.equal(api.stepCount(bytes),16);
assert.deepEqual(api.decode(api.encode(bytes)),bytes);
verify();
const full=bytes.slice();
bytes[4]=0;
assert.throws(()=>api.step(bytes,1,0,48),/full/);
bytes[4]=7;
assert.deepEqual(bytes,full);
for(let i=0;i<4;i++)api.step(bytes,5,i,0);
assert.equal(api.stepCount(bytes),15);
for(let l=0;l<6;l++)for(let k=0;k<4;k++)api.eq(r,l,k,0);
assert.equal(r[34],0);
verify();
bytes.set(original);
// Check both decoders with a valid CRC, including the last slot.
const start=8+8*496;
bytes.set([1,128,24,96,254,255,129,128,156,3,3,246,129,131,10,246,0,0],start);
bytes.set([0,96,10,246,0,0],bytes.length-6);
verify();
assert.deepEqual(api.decode(api.encode(bytes)),bytes);
for(const bad of [
  [1,128,23], [129,128,155], [129,128,0,4], [129,131,11],
  [129,133], [0,128], [1,96], [1,128,60,0,0,0,1,128]
]){
  const broken=bytes.slice();
  broken.set(bad,start);
  assert.throws(()=>api.decode(api.encode(broken)),/step record/);
  execFileSync(executable,['--reject'],{input:broken});
}
console.log('City Designer data, pattern edits, JSON, capacity and firmware round trips passed.');
// Recompute CRC for each invalid native field. Both ends must refuse the set.
for(const [offset,value] of [[2,8],[3,101],[6,33],[7,128],[31,2],[32,2],[33,2],[34,128],
    [99,8],[105,16],[114,2],[435,128],[459,21],[466,16],[474,1],[476,22],[495,128]]){
  const bad=original.slice();api.row(bad)[offset]=value;
  assert.throws(()=>api.decode(api.encode(bad)),/city settings/);
  execFileSync(executable,['--reject'],{input:bad});
}
const project=api.upgrade(original);
for(let i=0;i<64;i++)project.set([i+1,0,1,0,0,0],3976+6*i);
project.set([5,8,201,3],4360);
project[4492]=219;
project[4508]=90;
assert.equal(api.stepCount(project),64);
const wire=api.wireBytes(project);
assert.deepEqual(api.decode(api.encode(project)),project);
assert.deepEqual(execFileSync(executable,['--verify'],{input:wire}),Buffer.from(wire));
project.set([1,100,127,85],4556);
const phrased=api.wireBytes(project);
assert.deepEqual(api.decode(api.encode(project)),project);
assert.deepEqual(execFileSync(executable,['--verify'],{input:phrased}),Buffer.from(phrased));
const tag=Buffer.from(phrased).lastIndexOf('PHR1');
assert.ok(tag>4);
for(const [offset,replacement] of [[0,[1]],[4,[0,0,0,0]],[8,phrased.slice(tag,tag+8)]]){
  const bad=phrased.slice();bad.set(replacement,tag+offset);
  assert.throws(()=>api.expandProject(bad));
  execFileSync(executable,['--reject'],{input:bad});
}
project.set([1,72,82,88],4560);
const bass=api.wireBytes(project);
assert.equal(Buffer.from(bass).lastIndexOf('PHR2'),tag);
assert.deepEqual(api.decode(api.encode(project)),project);
assert.deepEqual(execFileSync(executable,['--verify'],{input:bass}),Buffer.from(bass));
for(const offset of [3,8,9,10,11]){
  const bad=bass.slice();bad[tag+offset]=128;
  assert.throws(()=>api.expandProject(bad));
  execFileSync(executable,['--reject'],{input:bad});
}
for(const mode of [4,5,6])for(const [l,b] of [[mode,0],[0,mode],[mode,mode]]){
  const city=project.slice();city.fill(0,4556);city[4556]=l;city[4560]=b;
  const packed=api.wireBytes(city);
  assert.equal(Buffer.from(packed).lastIndexOf('PHR3'),tag);
  assert.deepEqual(api.decode(api.encode(city)),city);
  assert.deepEqual(execFileSync(executable,['--verify'],{input:packed}),Buffer.from(packed));
  packed[tag+3]=50;
  assert.throws(()=>api.expandProject(packed));
  execFileSync(executable,['--reject'],{input:packed});
}
project.fill(0,4560);
assert.deepEqual(api.wireBytes(project),phrased);
project.fill(0,4556);
assert.deepEqual(api.wireBytes(project),wire);
for(const [index,value] of [[4556,7],[4560,7],[4557,101],[4558,128],[4559,128],[4360,6],[4362,128],[4492,70],[4504,1],[4555,2]]){
  const bad=project.slice();bad[index]=value;
  assert.throws(()=>api.decode(api.encode(bad)));
  execFileSync(executable,['--reject'],{input:api.wireBytes(bad)});
}
const boundary=new Uint8Array(project.length);
boundary.fill(1,0,4023);boundary[4556]=1;
assert.equal(api.packProject(boundary),4072);
assert.equal(Buffer.from(api.wireBytes(boundary)).lastIndexOf('PHR1'),4064);
boundary[4023]=1;
assert.equal(api.packProject(boundary),4073);
assert.throws(()=>api.wireBytes(boundary),/sector/);
boundary[4556]=0;
const truncated=api.wireBytes(boundary);
truncated.set([80,72,82,49],4065);
assert.throws(()=>api.expandProject(truncated),/phrase data/);
boundary.fill(0,4019);boundary[4560]=1;
assert.equal(api.packProject(boundary),4072);
assert.equal(Buffer.from(api.wireBytes(boundary)).lastIndexOf('PHR2'),4060);
boundary[4019]=1;
assert.equal(api.packProject(boundary),4073);
assert.throws(()=>api.wireBytes(boundary),/sector/);
boundary[4560]=0;
const shortBass=api.wireBytes(boundary);
shortBass.set([80,72,82,50],4061);
assert.throws(()=>api.expandProject(shortBass),/phrase data/);
assert.throws(()=>api.wireBytes(project.fill(42)),/sector/);
console.log('MGR7 City Designer and C agree on a full edit pool, settings and invalid cases.');

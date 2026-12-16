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
const api=vm.runInNewContext(file.split('<script>')[1].split('// Browser controls')[0]+'\n({fresh,addCity,hit,toggle,decode,encode})',{atob,btoa,Uint8Array});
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
console.log('City Designer data, pattern edits, JSON, capacity and firmware round trips passed.');

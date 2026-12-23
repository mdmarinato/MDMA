// SPDX-License-Identifier: GPL-3.0-only
import assert from 'node:assert/strict';
import test from 'node:test';
import {createHash} from 'node:crypto';
import {mkdtempSync,mkdirSync,writeFileSync,rmSync} from 'node:fs';
import {join} from 'node:path';
import {tmpdir} from 'node:os';
import {linkedElf} from './linked-elf.mjs';
const digest=data=>createHash('sha256').update(data).digest('hex');
test('hash-bound record, legacy, ambiguity and corrupted ELF',()=>{
  const root=mkdtempSync(join(tmpdir(),'mdma-elf-'));
  try {
    const sha=digest('image'), fw=join(root,'mdma.fwsc'), symbols=join(root,'symbols',sha);
    mkdirSync(symbols,{recursive:true});
    const legacy=join(symbols,'dinghy.elf');
    writeFileSync(legacy,'bad');
    assert.throws(()=>linkedElf(fw,sha),/Invalid legacy ELF header/);
    writeFileSync(legacy,Buffer.from([0x7f,0x45,0x4c,0x46]));
    assert.equal(linkedElf(fw,sha),legacy);
    function record(elf,meta){
      const payload=JSON.stringify({format:1,firmware_sha256:sha,meta,
        files:{'dinghy.elf':{bytes:Buffer.byteLength(elf),sha256:digest(elf)}}});
      const dir=join(symbols,digest(payload));
      mkdirSync(dir);
      writeFileSync(join(dir,'evidence.json'),payload);
      writeFileSync(join(dir,'dinghy.elf'),elf);
      return dir;
    }
    const first=record('ELF1','a');
    assert.equal(linkedElf(fw,sha),join(first,'dinghy.elf'));
    const same=record('ELF1','b');
    assert([first,same].some(dir=>linkedElf(fw,sha)===join(dir,'dinghy.elf')));
    const other=record('ELF2','c');
    assert.throws(()=>linkedElf(fw,sha),/Multiple/);
    assert.equal(linkedElf(join(other,'mdma.fwsc'),sha),join(other,'dinghy.elf'));
    writeFileSync(join(other,'dinghy.elf'),'tamper');
    assert.throws(()=>linkedElf(join(other,'mdma.fwsc'),sha),/ELF evidence mismatch/);
  } finally {rmSync(root,{recursive:true,force:true});}
});

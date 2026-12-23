// SPDX-License-Identifier: GPL-3.0-only
// Resolve a hash-bound ELF, retaining the original flat symbol layout.
import {createHash} from 'node:crypto';
import {existsSync, readFileSync, readdirSync, statSync} from 'node:fs';
import {basename,dirname,join,resolve} from 'node:path';

const hex=/^[0-9a-f]{64}$/;
const digest=data=>createHash('sha256').update(data).digest('hex');
function checkedRecord(record, firmwareSha) {
  const bytes=readFileSync(join(record,'evidence.json'));
  if(digest(bytes)!==basename(record))throw Error('Invalid evidence manifest digest');
  const manifest=JSON.parse(bytes);
  if(manifest.format!==1 || manifest.firmware_sha256!==firmwareSha)
    throw Error('Evidence firmware digest mismatch');
  const path=join(record,'dinghy.elf');
  const elf=readFileSync(path), entry=manifest.files?.['dinghy.elf'];
  if(!entry || entry.bytes!==elf.length || entry.sha256!==digest(elf))
    throw Error('Linked ELF evidence mismatch');
  return {path,sha:entry.sha256};
}

export function linkedElf(firmware, firmwareSha) {
  if(!hex.test(firmwareSha))throw Error('Invalid firmware SHA');
  const parent=dirname(resolve(firmware));
  // An archived FWSC sits alongside its manifest: prefer that exact run.
  if(existsSync(join(parent,'evidence.json')))return checkedRecord(parent,firmwareSha).path;
  const root=join(parent,'symbols',firmwareSha);
  const records=existsSync(root)?readdirSync(root).filter(name=>hex.test(name) &&
    statSync(join(root,name)).isDirectory()).sort():[];
  if(records.length){
    const found=records.map(name=>checkedRecord(join(root,name),firmwareSha));
    if(new Set(found.map(record=>record.sha)).size!==1)
      throw Error('Multiple linked ELF records; pass the firmware from its exact evidence directory');
    return found[0].path;
  }
  // Historical flat archives did not carry manifests; preserve their route.
  const legacy=join(root,'dinghy.elf');
  if(existsSync(legacy)){
    if(!readFileSync(legacy).subarray(0,4).equals(Buffer.from([0x7f,0x45,0x4c,0x46])))
      throw Error('Invalid legacy ELF header');
    console.warn('Legacy ELF layout: no independent evidence manifest; verify against the historical image.');
    return legacy;
  }
  throw Error('No linked ELF for firmware SHA '+firmwareSha);
}

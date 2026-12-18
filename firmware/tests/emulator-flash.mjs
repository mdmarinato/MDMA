// SPDX-License-Identifier: GPL-3.0-only
import assert from 'node:assert/strict';
import { crc32 } from 'node:zlib';

// Keep independent snapshots. The emulator reuses its memory on reboot.
const sector = 4096;
export function flashPair(x, kind = 0) {
  const base = kind ? 0xf4000 + (kind - 1) * 2 * sector : 0xb1000;
  const snapshot = Buffer.alloc(2 * (sector + 4));
  for (let i = 0; i < 2; i++) {
    const offset = i * (sector + 4);
    const address = base + i * sector;
    snapshot.writeUInt32LE(address, offset);
    snapshot.set(new Uint8Array(x.memory.buffer, x.fm1_flash() + address, sector), offset + 4);
  }
  return snapshot;
}

// Read the signature at the start of the newest committed payload. A stale
// slot and the compressed body of MGR7 may both contain the string MGR6.
export function latestSave(snapshot, format, kind = 0) {
  const records = [];
  for (let offset = 4; offset < snapshot.length; offset += sector + 4) {
    const slot = snapshot.subarray(offset, offset + sector);
    if (slot.every(value => value === 255)) continue;
    assert.equal(slot.toString('latin1', 0, 4), 'MDMS');
    assert.equal(slot.readUInt32LE(4), (kind << 16) | 1);
    const sequence = slot.readUInt32LE(8);
    assert(sequence && !records.some(record => record.sequence === sequence));
    assert.equal(slot.readUInt32LE(12), 4072);
    assert.equal(slot.readUInt32LE(sector - 4), 0xc0ffee01, 'Incomplete flash commit');
    const payload = slot.subarray(20, sector - 4);
    assert.equal(crc32(payload), slot.readUInt32LE(16), 'Invalid payload CRC');
    records.push({offset, sequence, slot, payload});
  }
  assert(records.length, 'Expected a committed save');
  const latest = records.sort((a, b) => b.sequence - a.sequence)[0];
  assert.equal(latest.payload.toString('latin1', 0, 4), format);
  return latest;
}

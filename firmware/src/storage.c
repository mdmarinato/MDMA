#include "storage.h"
#include <stddef.h>
#if !defined(MDMA_STORAGE_UNITY)
#include <string.h>
#endif

#define MAGIC 0x534D444Du  /* "MDMS" */
#define COMMIT_WORD 0xC0FFEE01u

static uint32_t crc_update(uint32_t crc, const void *data, uint32_t len) {
  /* Two four-bit lookups per byte, 64 bytes of read-only tables. */
  static const uint32_t nibble[16] = {
    0x00000000u, 0x1DB71064u, 0x3B6E20C8u, 0x26D930ACu,
    0x76DC4190u, 0x6B6B51F4u, 0x4DB26158u, 0x5005713Cu,
    0xEDB88320u, 0xF00F9344u, 0xD6D6A3E8u, 0xCB61B38Cu,
    0x9B64C2B0u, 0x86D3D2D4u, 0xA00AE278u, 0xBDBDF21Cu
  };
  const uint8_t *bytes = data;
  for (uint32_t i = 0; i < len; i++) {
    crc ^= bytes[i];
    crc = nibble[crc & 15] ^ (crc >> 4);
    crc = nibble[crc & 15] ^ (crc >> 4);
  }
  return crc;
}

uint32_t mdma_crc32(const void *data, uint32_t len) {
  return ~crc_update(0xFFFFFFFFu, data, len);
}

static uint32_t slot_addr(const MdmaStore *s, uint8_t kind, uint8_t copy) {
  return s->flash.base + (kind * MDMA_STORE_COPIES + copy) * s->flash.slot_bytes;
}
static void put32(uint8_t *p, uint32_t v) { for (int i = 0; i < 4; i++) p[i] = (uint8_t)(v >> (8 * i)); }
static uint32_t get32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }

uint32_t mdma_store_capacity(const MdmaStore *s) {
  return s->flash.slot_bytes - MDMA_STORE_HEADER - MDMA_STORE_COMMIT;
}

/* A failed read is never evidence that a slot may be erased. */
static bool read_checked(MdmaStore *s, uint32_t addr, void *dst, uint32_t n) {
  if (s->flash.read(s->flash.ctx, addr, dst, n)) return true;
  s->read_failed = true;
  return false;
}

/* Returns the slot's sequence number, or 0 when the slot is not a valid copy. */
static uint32_t check_slot(MdmaStore *s, uint8_t kind, uint8_t copy, uint32_t *len_out) {
  uint8_t head[MDMA_STORE_HEADER], tail[4], payload[MDMA_STORE_PAGE];
  const uint32_t addr = slot_addr(s, kind, copy);
  if (!read_checked(s, addr, head, sizeof head)) return 0;
  if (get32(head) != MAGIC || (get32(head + 4) & 0xFFFFu) != MDMA_STORE_FORMAT ||
      (get32(head + 4) >> 16) != kind) return 0;
  const uint32_t seq = get32(head + 8), len = get32(head + 12), crc = get32(head + 16);
  if (!seq || len > mdma_store_capacity(s)) return 0;
  if (!read_checked(s, addr + s->flash.slot_bytes - MDMA_STORE_COMMIT, tail, 4) ||
      get32(tail) != COMMIT_WORD) return 0;
  uint32_t computed = 0xFFFFFFFFu;
  for (uint32_t offset = 0; offset < len;) {
    const uint32_t left = len - offset;
    const uint32_t chunk = left < sizeof payload ? left : sizeof payload;
    if (!read_checked(s, addr + MDMA_STORE_HEADER + offset, payload, chunk)) return 0;
    computed = crc_update(computed, payload, chunk);
    offset += chunk;
  }
  if (~computed != crc) return 0;
  if (len_out) *len_out = len;
  return seq;
}

bool mdma_store_init(MdmaStore *s, const MdmaFlash *flash) {
  if (!flash || !flash->read || !flash->write || !flash->erase ||
      flash->slot_bytes <= MDMA_STORE_HEADER + MDMA_STORE_COMMIT ||
      flash->slot_bytes > MDMA_STORE_MAX_SLOT) return false;
  memset(s, 0, sizeof *s);
  s->flash = *flash;
  /* Sequence numbers only order the two copies of one kind. The caller
   * probes ownership at boot. Re-read both copies at the point of use. */
  return true;
}

bool mdma_store_request(MdmaStore *s, uint8_t kind, const void *data, uint32_t len) {
  if (kind >= MDMA_STORE_KINDS || len > mdma_store_capacity(s) || (len && !data)) return false;
  if (s->phase != S_IDLE && s->phase != S_ERASE) return false;  /* program in flight */
  if (s->phase == S_ERASE && s->kind != kind) return false;
  if (len) memcpy(s->stage, data, len);
  s->stage_len = len;
  s->kind = kind;
  s->phase = S_ERASE;
  return true;
}

bool mdma_store_pending(const MdmaStore *s) { return s->phase != S_IDLE; }

MdmaStoreStep mdma_store_service(MdmaStore *s, bool quiet) {
  if (s->phase == S_IDLE) return MDMA_STORE_IDLE;
  if (!quiet) return MDMA_STORE_WAITING;
  if (s->phase == S_ERASE) {
    s->read_failed = false;
    const uint32_t a = check_slot(s, s->kind, 0, NULL), b = check_slot(s, s->kind, 1, NULL);
    if (s->read_failed || a == UINT32_MAX || b == UINT32_MAX || (a && a == b)) {
      s->phase = S_IDLE;
      return MDMA_STORE_FAILED;
    }
    /* Overwrite an invalid copy first, otherwise the older one; never the newest. */
    s->copy = !a ? 0 : !b ? 1 : a < b ? 0 : 1;
    s->seq = (a > b ? a : b) + 1;
    s->target_seq = s->copy ? b : a;
    if (!s->flash.erase(s->flash.ctx, slot_addr(s, s->kind, s->copy))) {s->phase = S_IDLE; return MDMA_STORE_FAILED;}
    s->offset = 0;
    s->phase = S_PROGRAM;
    return MDMA_STORE_BUSY;
  }
  const uint32_t addr = slot_addr(s, s->kind, s->copy);
  if (s->phase == S_PROGRAM) {
    /* The header goes with the first page; the payload follows page by page. */
    uint8_t chunk[MDMA_STORE_PAGE];
    uint32_t total = MDMA_STORE_HEADER + s->stage_len, n = total - s->offset;
    if (n > MDMA_STORE_PAGE) n = MDMA_STORE_PAGE;
    if (!s->offset) {
      put32(chunk, MAGIC);
      put32(chunk + 4, MDMA_STORE_FORMAT | (uint32_t)s->kind << 16);
      put32(chunk + 8, s->seq);
      put32(chunk + 12, s->stage_len);
      put32(chunk + 16, mdma_crc32(s->stage, s->stage_len));
      memcpy(chunk + MDMA_STORE_HEADER, s->stage, n - MDMA_STORE_HEADER);
    } else memcpy(chunk, s->stage + s->offset - MDMA_STORE_HEADER, n);
    if (!s->flash.write(s->flash.ctx, addr + s->offset, chunk, n)) {s->phase = S_IDLE; return MDMA_STORE_FAILED;}
    s->offset += n;
    if (s->offset >= total) s->phase = S_COMMIT;
    return MDMA_STORE_BUSY;
  }
  uint8_t word[4];
  put32(word, COMMIT_WORD);
  s->phase = S_IDLE;  /* commit is last; nothing runs after it */
  if (!s->flash.write(s->flash.ctx, addr + s->flash.slot_bytes - MDMA_STORE_COMMIT, word, 4)) return MDMA_STORE_FAILED;
  return MDMA_STORE_DONE;
}

static bool load_record(MdmaStore *s, uint8_t kind, void *out, uint32_t cap,
                        uint32_t *len, bool verify_commit) {
  if (kind >= MDMA_STORE_KINDS) return false;
  s->read_failed = false;
  uint32_t la = 0, lb = 0;
  const uint32_t a = check_slot(s, kind, 0, &la), b = check_slot(s, kind, 1, &lb);
  if (s->read_failed || (!a && !b)) return false;
  const uint8_t copy = a > b ? 0 : 1;
  /* Identical backups may occupy both sectors. A readable older copy
   * cannot confirm that the last commit word reached the flash. */
  if (verify_commit && (copy != s->copy || (copy ? b : a) != s->seq)) return false;
  const uint32_t n = copy ? lb : la;
  if (n > cap) return false;
  if (!read_checked(s, slot_addr(s, kind, copy) + MDMA_STORE_HEADER, out, n)) return false;
  if (len) *len = n;
  return true;
}

bool mdma_store_load(MdmaStore *s, uint8_t kind, void *out, uint32_t cap, uint32_t *len) {
  return load_record(s, kind, out, cap, len, false);
}

bool mdma_store_valid(MdmaStore *s, uint8_t kind) {
  return kind < MDMA_STORE_KINDS &&
    (check_slot(s, kind, 0, NULL) || check_slot(s, kind, 1, NULL));
}

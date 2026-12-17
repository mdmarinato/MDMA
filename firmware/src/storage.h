/*
 * MDMA storage: autosave and SAVE return points on FM-1 flash.
 *
 * Each kind (0 = autosave, 1..4 = SAVE points) owns two physical slots (A/B).
 * A write goes to the older slot: erase, header + payload, commit word last.
 * A slot is valid only if magic, commit word and payload CRC32 all match, so a
 * power cut at any point leaves the previous copy intact.
 *
 * Writing never happens inside the audio path. mdma_store_request() only
 * stages the payload; mdma_store_service() advances one bounded step (erase,
 * one program page, or commit) and only when the caller reports quiet audio.
 */
#ifndef MDMA_STORAGE_H
#define MDMA_STORAGE_H
#include <stdbool.h>
#include <stdint.h>

#define MDMA_STORE_KINDS 5u         /* autosave + 4 return points */
#define MDMA_STORE_COPIES 2u
#define MDMA_STORE_PAGE 256u        /* program granularity per service call */
#define MDMA_STORE_HEADER 20u
#define MDMA_STORE_COMMIT 4u
#define MDMA_STORE_MAX_SLOT 8192u   /* staging buffer size bound */
#define MDMA_STORE_FORMAT 1u

typedef struct {
  bool (*read)(void *ctx, uint32_t addr, void *data, uint32_t len);
  bool (*write)(void *ctx, uint32_t addr, const void *data, uint32_t len);
  bool (*erase)(void *ctx, uint32_t addr);  /* erases one slot_bytes region */
  void *ctx;
  uint32_t base;        /* first byte of the storage region */
  uint32_t slot_bytes;  /* multiple of the erase sector, <= MDMA_STORE_MAX_SLOT */
} MdmaFlash;

typedef enum {
  MDMA_STORE_IDLE = 0,
  MDMA_STORE_WAITING,   /* a request is pending and audio is not quiet */
  MDMA_STORE_BUSY,      /* one step done, more to go */
  MDMA_STORE_DONE,      /* committed on this call */
  MDMA_STORE_FAILED
} MdmaStoreStep;

typedef struct {
  MdmaFlash flash;
  uint32_t target_seq;
  bool read_failed;
  uint8_t stage[MDMA_STORE_MAX_SLOT];
  uint32_t stage_len;
  uint8_t kind;
  uint8_t copy;
  uint32_t seq;
  uint32_t offset;
  enum {S_IDLE, S_ERASE, S_PROGRAM, S_COMMIT} phase;
} MdmaStore;

uint32_t mdma_crc32(const void *data, uint32_t len);
bool mdma_store_init(MdmaStore *store, const MdmaFlash *flash);
/* Stage a payload for kind. Replaces a request that has not started erasing. */
bool mdma_store_request(MdmaStore *store, uint8_t kind, const void *data, uint32_t len);
bool mdma_store_pending(const MdmaStore *store);
MdmaStoreStep mdma_store_service(MdmaStore *store, bool quiet);
/* Copy the newest valid payload of kind into out. Returns false if none. */
bool mdma_store_load(MdmaStore *store, uint8_t kind, void *out, uint32_t cap, uint32_t *len);
bool mdma_store_valid(MdmaStore *store, uint8_t kind);
uint32_t mdma_store_capacity(const MdmaStore *store);

#endif

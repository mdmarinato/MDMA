# Optional bounded ciphertext receive-chain experiment

**Status: host synthetic diagnostic + exact target link only. Not a default,
firmware release, physical timing result, public station test, or flash approval.**

The default TLS TCP callback retains one received pbuf (which may already
contain multiple segments). The explicitly native-only
`MDMA_NATIVE_CHAIN_RX_LAB=1` candidate appends additional callback-owned pbufs
using lwIP's `pbuf_cat` until the retained length would exceed 4 × 480-byte MSS
(1920 bytes); no new payload allocation or copy. A first coalesced callback
larger than the append bound must still be accepted, otherwise lwIP may retry
it forever; no further append is permitted to it. Rejected pbuf ownership
remains with lwIP. The existing ciphertext offset, ordered reads, credit only
on consumption, EOF handling and abort/retune release are unchanged. Direct
host checks cover exact cap, rejected ownership, already-consumed offset,
cross-pbuf read and first coalesced allowance. A full advertised-window
candidate was rejected earlier because the in-memory peer and client share the
24 KiB lwIP heap and the fake wire allocation asserted; no such setting is
offered.

## Reproduce (pinned existing local inputs)

```sh
export MDMA_NATIVE_ONLY_LAB=1 MDMA_NATIVE_ISOLATED_BENCH=1
export MDMA_NATIVE_FULL_RECORD_LAB=1 MDMA_TLS_FIXTURE=rsa
export MDMA_TLS_AUDIO_FIXTURE=stereo320 MDMA_TLS_ICY_FIXTURE=1
export MDMA_TEST_PACED_FIXTURE=1
# Baseline: intentionally exits nonzero if paced transport remains incomplete.
MDMA_NATIVE_CHAIN_RX_LAB=0 labs/native-radio/test_tls_tcp.sh \
    /tmp/mdma-native-lwip /tmp/mdma-bearssl /tmp/mdma-router-source
MDMA_NATIVE_CHAIN_RX_LAB=1 labs/native-radio/test_tls_tcp.sh \
    /tmp/mdma-native-lwip /tmp/mdma-bearssl /tmp/mdma-router-source
```

The fixture requests a finite synthetic stereo320 MP3/ICY response over actual
pinned lwIP, BearSSL RSA, station ARP/DNS and production Wi-Fi encapsulation,
decoding, resampling and mixer. The response contains 179,399 independently
referenced stereo PCM frames. After the authenticated HTTP request, release a
450ms source-byte lead then in 100ms application batches (not one flush per
1ms). Simulated 1ms network polls; 256-frame mixer quanta use integer tenths of
a frame (441 units/tick, 2560/quantum). The peer pauses application delivery at
1200ms for 0, 200 or 1000ms and catches up immediately on release; this is NOT an
RF loss or a real-time guarantee. Dispatch defers beyond six station ingress
packets per poll; test wrapper counts actual Hub rejections and unrelated
route-renewal drops. Every emitted source frame and all zero padding are
checked, as are completed ownership, EOF, accepted-versus-played counts,
absence of discarded samples, and cleanup. Incomplete scenarios stop by
29.9s simulated (whole-loop cap includes handshake), preserve exact played
prefix evidence, retire the session, run the following scenario and exit
nonzero.

Early 10ms poll attempts did not support a sustained stream even with chain
retention; changing to 1ms without batching produces ~40-byte application
flushes and misleading high TLS overhead. At 1ms/20ms batching, the chain
completed but still generated ~1 million midstream zero frames; this model
was not adopted. The 100ms release model is a distinct fixture, not a claim
that the driver itself improved by changing the host poll.

## Measured examples

Standard native-only buffers: 4096-byte compressed FIFO, 12288-frame PCM
ring, unchanged 4096-frame initial prime.

| RX mode / pause | Exact played | Startup silence | Midstream silence | Final silence | Primes / underruns | Result |
|---|---:|---:|---:|---:|---:|---|
| Default / 0ms | 41216 | 263168 | 1014784 | 0 | 3 / 3 | incomplete |
| Default / 200ms | 41216 | 263168 | 1014784 | 0 | 3 / 3 | incomplete |
| Default / 1000ms | 41216 | 263168 | 1014784 | 0 | 3 / 3 | incomplete |
| Chain / 0ms | 179399 | 256 | 0 | 57 | 1 / 0 | complete |
| Chain / 200ms | 179399 | 256 | 0 | 57 | 1 / 0 | complete |
| Chain / 1000ms | 179399 | 256 | 567552 | 57 | 7 / 6 | complete, poor recovery |

Counts are frames, not bytes. Default scenarios had no handoff rejection,
one route-renewal drop each. Example chain run had no handoff rejection,
one dispatch deferral in the 1000ms scenario. The long stall result is
not acceptable uninterrupted playback: model catch-up creates prolonged
underflow despite exact eventual output. Generated TLS fixture keys and
connection timing can alter the long-stall counts. Another 100ms batch
chain run without dispatch guard completed the 1000ms pause with 633600
midstream silent frames/7 underruns. A wider 8192+16384 ring example
completed all frames, with 0/200ms gap-free and 1000ms 589568 midstream silent
frames/7 underruns. No demonstrated long-stall benefit from widening;
keep both changes opt-in.

Full existing encrypted TCP, shared Hub, station lifecycle, retry, timeout,
capture/retune and exact CHOP/BAR reference tests pass independently of
paced results for these profiles. The optional paced chain regression
requires no midstream gap and one prime in the no-pause/200ms inputs and
all samples eventually played for the 1000ms input; it does not promise
a bounded acceptable real-world recovery.

## Exact target link and stock identity

Pinned display-only packed baseline + isolated native UI + full TLS records
+ native-only chain flag, standard rings: radio application 522712 B (margin
58852), narrow 564940 B (16624), broad 580336 B (1228), broad data+BSS
96520/98304 (1784 free), broad pool 315436/344064 (28628 free). All three
local links completed, no installable artifact retained by the link fixture.
Compared to the prior broad standard profile (580304 B), +32 B application;
unchanged pool. Independent stock build remains SHA-256
`fe5bd26058ab56d20993802d49152d4d7a090124a910f16f6cda59e982649b0d`.
Stock quick host suite 28/28. Link manifest records optional `chain_rx`
and refuses it outside native-only mode.

```sh
MDMA_NATIVE_ONLY_LAB=1 MDMA_NATIVE_ISOLATED_BENCH=1 \
MDMA_NATIVE_UI_LAB=1 MDMA_NATIVE_FULL_RECORD_LAB=1 \
MDMA_NATIVE_CHAIN_RX_LAB=1 labs/native-radio/test_link_budget.sh \
    /tmp/mdma-display-only-lab/toolchain /tmp/mdma-display-only-lab/dinghy \
    /tmp/mdma-bearssl
```

Next work: compare actual app-delivery burst policy and queue/backpressure
under the synthetic model, then qualify physical mixer/poll deadlines,
network behavior and heap watermark separately on explicitly authorized
hardware. Keep public origins and default firmware unchanged until qualification.

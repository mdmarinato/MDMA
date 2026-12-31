# Native-only bounded early next-hop refresh

**Opt-in lab only.** No hardware, public origin, firmware release, measured
target timing or RF/MIC/replay qualification. Default code path unchanged.

The existing route cache expires strictly at 30s. During ordinary foreground
renewal its state ceases to be READY, so packets on the active exact TCP flow
cannot be sent or admitted until an ARP response is validated. This can
compound ordinary delivery variance even when the origin never pauses.

`MDMA_NATIVE_EARLY_ARP_LAB=1` retains the same still-valid route while
issuing a bounded early ARP query at age 27s. Reuse existing send timestamp
and probe counter, at most three queries spaced >=1s and at most one frame
per foreground poll. Only an otherwise-valid reply from the **same cached
peer MAC** may refresh before hard expiry, and only while a query is
pending and within its existing 1s reply interval. A different peer, stale
epoch/association, malformed or late response cannot extend the cached
identity. Without a successful early reply the original 30s hard expiry,
cache invalidation and ordinary strict discovery path still apply. A new
valid MAC may be learned only through that original fallback. No additional
buffers, queues, ISR changes, lease extension or generic ARP cache use.
ARP itself is not authenticated; the pre-existing driver integrity
qualification remains required.

Local pinned Wi-Fi route unit covers timer wrap, early same-peer success,
unsolicited/late/stale/wrong peer rejection, bounded retries with no
extension, hard expiry and changed-peer fallback. Existing default unit
also passes.

## Reproduction

```sh
MDMA_NATIVE_EARLY_ARP_LAB=1 labs/native-radio/test_link.sh /tmp/mdma-router-source
export MDMA_NATIVE_ONLY_LAB=1 MDMA_NATIVE_ISOLATED_BENCH=1
export MDMA_NATIVE_FULL_RECORD_LAB=1 MDMA_TLS_FIXTURE=rsa
export MDMA_TLS_AUDIO_FIXTURE=stereo320 MDMA_TLS_ICY_FIXTURE=1
export MDMA_NATIVE_CHAIN_RX_LAB=1 MDMA_TEST_PACED_FIXTURE=1
export MDMA_TEST_RENEW_FIXTURE=1
MDMA_NATIVE_EARLY_ARP_LAB=0 labs/native-radio/test_tls_tcp.sh \
    /tmp/mdma-native-lwip /tmp/mdma-bearssl /tmp/mdma-router-source
MDMA_NATIVE_EARLY_ARP_LAB=1 labs/native-radio/test_tls_tcp.sh \
    /tmp/mdma-native-lwip /tmp/mdma-bearssl /tmp/mdma-router-source
```

Additional independent synthetic renewal scenarios keep actual pinned
TCP/TLS/MP3/mixer path and no application-delivery pause. Only the learned
neighbor timestamp is aged to 27s after the authenticated request (not
TCP/TLS clocks). Reply from the same fake AP next hop is held 100, 300,
or 500ms. No fake Hub overflow injected. Existing 1ms packet service, 100ms
response release and rational 44.1k mixer remain unchanged. Comparison is
with the four-MSS chain enabled in both modes, standard 4096-byte
compressed FIFO/12288 PCM ring and initial 4096-frame prime.

| ARP reply delay | Hard-expiry route drops | Hard-expiry midstream silent / underruns | Early refresh route drops | Early refresh midstream silent / underruns |
|---|---:|---:|---:|---:|
| 100ms | 12 | 263680 / 4 | 0 | 0 / 0 |
| 300ms | 19 | 230400 / 3 | 0 | 0 / 0 |
| 500ms | 19 | 241408 / 3 | 0 | 0 / 0 |

All cases eventually produce exactly 179399 source frames and no discarded
PCM. Startup 256, final 57 zero frames on early refresh, one prime and no
midstream silence. Baseline had no rejected Hub callbacks (two cases one
dispatch deferral each); the measured drops were route admission failures,
not Hub overflow. Candidate witness requires one emitted renewal probe,
validated reply before the prior hard TTL, no route-renewal drops and
gap-free output. Existing encrypted raw/Hub/station, capture/retune,
timeouts and all preceding 0/200/1000ms application-pause cases still
pass. Long application interruption/catch-up remains unsatisfactory; early
ARP solves a separate, specifically modeled route expiry condition.

## Exact target link

Pinned display-only packed baseline + native-only isolated UI + full TLS
records + four-MSS chain + early ARP. Radio/narrow/broad app
522712/565068/580464 bytes; broad margin 1100 bytes (128 additional bytes
vs four-MSS chain alone). Broad data+BSS 96520/98304 and pool
315436/344064 unchanged. Manifest optional `early_arp` flag is rejected
outside native-only builds. No installable image retained by link.

## No-response, changed-peer and bounded retry stress (actual encrypted host path)

Additional host-only `MDMA_TEST_RENEW_FAILURE_FIXTURE=1` requires the chain,
early ARP, paced and renewal fixtures. It keeps the preceding exact
encrypted finite stream/capture checks. Two new scenarios:

1. At age 27s, suppress the first and third early replies; send a
   well-formed solicited response with a different sender MAC on the
   second. It must not refresh the existing valid peer. A valid original
   peer response arrives 300ms after the first hard-fallback probe.
   Witness: 3 early attempts + 1 hard, changed-peer reply rejected,
   learned age 30301ms, exactly 179399 PCM frames eventually played,
   230400 midstream silent frames/3 underruns, 19 route drops. The
   original hard TTL is not silently extended and ordinary discovery
   still works. This is expected failure of seamless playback without
   a valid early reply, not an improvement claim.
2. Authenticate a real partial finite stream, cap the peer application
   release to one-third of the response so clean EOF cannot mask the
   condition, age only the cached-neighbor timestamp to 27s, then lose
   every active-stream ARP reply. Through the original TTL, the same
   cached peer remains valid. At TTL its MAC is cleared and route moves
   to hard renewal; after exactly 3 early + 3 hard probes the real station
   reports `ARP TIMEOUT` at 6000ms elapsed (synthetic scheduler only).
   34816 exact played prefix, 229632 zero frames, 0 discarded in this
   example, accepted equals played plus discarded. Real TLS pbuf/PCB,
   Hub, PCM and capture ownership are retired; no fake successful EOF.
   Retry disabled gate refuses the failure, then explicit retry is
   enabled. No new session before 1000ms delay, fresh entropy and distinct
   PCM/session epochs after due start; stale old-epoch and association
   frames rejected and old stop inert. The first 256 output frames of
   the fresh authenticated stream match independently generated reference.

Both scenarios passed with standard rings and the independently opt-in
8192-byte compressed/16384-frame PCM ring configuration. The wider
configuration had the same measured fallback, all-loss and retry results;
extra capacity does not solve missing ARP replies.

```sh
MDMA_NATIVE_ONLY_LAB=1 MDMA_NATIVE_ISOLATED_BENCH=1 \
MDMA_NATIVE_FULL_RECORD_LAB=1 MDMA_TLS_FIXTURE=rsa \
MDMA_TLS_AUDIO_FIXTURE=stereo320 MDMA_TLS_ICY_FIXTURE=1 \
MDMA_NATIVE_CHAIN_RX_LAB=1 MDMA_NATIVE_EARLY_ARP_LAB=1 \
MDMA_TEST_PACED_FIXTURE=1 MDMA_TEST_RENEW_FIXTURE=1 \
MDMA_TEST_RENEW_FAILURE_FIXTURE=1 labs/native-radio/test_tls_tcp.sh \
    /tmp/mdma-native-lwip /tmp/mdma-bearssl /tmp/mdma-router-source
```

No target source changes in this follow-up. All qualification limits
above still apply; do not interpret model timing as physical uptime.

## Objective hard margin comparison

Exact pinned local target links with identical native isolated UI,
full-record, bounded-chain and early-ARP flags. Both narrow and broad
synthetic trust-root variants linked; no real public CA bundle, trust
checks or commercial music involved.

| Prepared baseline / rings | Narrow application B (free) | Broad application B (free) | Data+BSS B (free) | Pool B (free) |
|---|---:|---:|---:|---:|
| Display-only / 4096 + 12288 | 565068 (16496) | 580464 (1100) | 96520 (1784) | 315436 (28628) |
| Six-pack / 4096 + 12288 | 533596 (47968) | 548992 (32572) | 96520 (1784) | 315436 (28628) |
| Display-only / 8192 + 16384 | 565132 (16432) | 580528 (1036) | 96520 (1784) | 335916 (8148) |

Six-pack prepared local baseline `/tmp/mdma-lead-link-lab/dinghy`
recovers **31472 B application** vs display-only at the same ring and
TLS profile, preserving broad CA algorithm coverage of the synthetic
diagnostic and pool headroom. Its packed lead/mix/pattern implementation
has prior exact host equivalence tests but adds reconstruction work;
physical ISR deadline qualification remains mandatory. Narrow P-256-only
variant saves 15396 B vs broad, but **do not select it by flash size alone**
or weaken trust or origin compatibility; it may be used only for the
appropriate synthetic root/algorithm path. Wider rings spend 20480 B
additional pool and 64 B additional application without demonstrated
failure recovery benefit. Standard rings remain preferred. The two new
diagnostic manifests were generated locally with dirty host-test changes,
no image retained: six-pack SHA-256
`f9352d5dd45c530613cf52a92da70135269717dba2068d57479a8932838fec70`;
wide display-only
`769f849b5ddbfa28cbf4392b74d301aa4f0629359900c77f074c4e8526d575fc`.

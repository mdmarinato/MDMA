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

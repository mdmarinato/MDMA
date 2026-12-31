# Native radio consolidation readiness audit

**Source integration only; NOT hardware-qualified, NOT release-ready.**
Compared local integrated source `622725c2240de4536ab269ccfd01850af4a8d477`
against unchanged release/main `2bf7e5dbd4d6bbafd92de7b1f7ff0fc20561b4a3`
(ancestor). 210 changed paths overall; 129 paths in the native-radio lab,
Hub and native source subset. No changed downloads, firmware release/hash
history, tracked media (.mp3/.wav/.flac/.ogg/.mid/.midi), device packages,
certificate/private-key or binary-extension files; no binary diff detected in that comparison.
Existing packaged releases are not part of these local changes.

| Gate | Independently observed | Remaining scope |
|---|---|---|
| Stock | Fresh target build exact SHA `fe5bd26058ab56d20993802d49152d4d7a090124a910f16f6cda59e982649b0d`; quick host **28/28**, local `make check` passed | Does not authorize device install or create a release. |
| Native transport, auth and capture | Full pinned RSA/full-record/stereo320 ICY fixture EXIT 0; exact 179399 PCM frames and ownership, wrong-host reject, finite EOF, timeout/reset/fresh retry, CHOP 4096, BAR 240/97 exact | Real RF/network/audio deadlines unmeasured; BearSSL host library itself not sanitizer-instrumented. |
| Delivery and route reliability | **18** paced finite scenarios completed exactly, no discarded source frames. No-pause/100–300ms both delivery modes gap-free; 500ms instant catch-up 572160 silent frames/7 underruns. 1000ms instant still poor; shifted source trades latency. 100/300/500ms early-ARP replies no gaps; all-loss 3+3 probes, hard TTL preserved, actual ARP timeout teardown and fresh exact retry | Models synthetic cadence only; no real uptime/QoS/physical timing claim. See [paced results](PACED_RX_LAB.md) and [route qualification](EARLY_ARP_LAB.md). |
| Trust boundary | UTC wrap/rollover/expiry/reboot, qualified entropy fail latch, route stale/late/changed MAC, bounded expiry and pinned local trust tests passed. RSA and P256 loopback harness verified exact synthetic body and wrong host/path rejection. Evidence validators: 23 link refusal cases; pending/synthetic hardware templates remain NOT QUALIFIED | Real UTC authority and boot identity, raw hardware entropy provenance/health, CCMP/MIC/replay behavior and independent approved public CA chain absent. TLS verification never replaced by DNS, HTTP or unqualified time. |
| Target memory | Pinned six-pack standard rings, isolated catalog, full TLS, four-MSS chain and early ARP: exact diagnostic profile links; broad 548992 B (32572 free), optional USB VS broad 549856 B (31708 free), both RAM code/loop23856, data+BSS96520, pool315436. See [profile matrix](PROFILE_MATRIX.md) | XIP/RAM/pool limits are static only; not runtime allocation, stack watermark, interrupt or CPU proof. No larger ring/failed replay/re-prime default. |
| Profile separation | BLE/VS independently compiled; gated BLE ownership fix retested and changes combined diagnostic checksum (see matrix). Current LittleSeed codec **3f3e1d8** ↔ actual MDMA host note/clock/filter/CC123/overload paths passed and independent USB VS with/without 25 snapshots kept 79 BLE events and identical PCM. Native + USB VS is only static link, enhanced BLE interop explicitly excluded | No simultaneous Wi-Fi/BLE RF qualification; no native-radio waveform semantics or combined live USB deadline proof. |
| Build/test automation | Local exact target and host logs; branch CI definitions cover ordinary host, browser radio, offline cockpit/storage and metadata | Native opt-in encrypted/target labs not hosted CI jobs; no remote CI result claimed, no release workflow run. |

## Dependency and media audit

See [native-radio laboratory notices](../../firmware/notices/README.md#native-radio-laboratory-additions-not-release-components)
for exact pinned dependency/source attribution: minimp3 CC0 header
(original matches RTD pinned header), BearSSL 0.6 MIT notice, pinned lwIP
BSD and Audio Router/MPL platform, and host-only optional libmad/tlslite
tests. The newly included BearSSL MIT notice preserves its copyright and
permission text. **Distribution remains blocked** by exact vendor
`libcompiler-rt.a` corresponding source/revision/license/notice review
and completion of the full target distribution source/notice recipe.
Archive name alone is not license evidence. This is source-level
inventory, not legal clearance for a device image.

Local fixture audio is synthesized mathematical tones; independent
reference PCM, ephemeral certificates and fixture private keys remain
temporary. Existing station catalog/provider URLs do not prove content
rights or availability. No public station recording or protected music
fetched for these tests. Isolated catalog and DNS/peer gates are used for
target measurements; no automatic trust of environment TLS intermediary
or production origin. Codec support and code licensing do not confer
rights in station media.

## Before any real bench or release

1. Explicit device-install authorization, data-capable USB enumeration,
   exact image identity, safe restore/stock recovery and user recording/
   project preservation.
2. Independently qualified time, entropy and protected-frame hardware
   integrity/replay tests, approved isolated AP/CA provenance. Remain
   fail-closed until all secure provisioning gates are demonstrated.
3. Measure actual stack watermark, heap/pool and interrupt/mixer timing,
   worst-case decode/crypto/network/UI/USB load, packed-table cost,
   underruns and recovery over sustained physical operation. Keep BLE
   and Wi-Fi sequential initially. No public origin before isolated
   acceptance.
4. Resolve dependency source/notice blocker above and record actual
   target/source checks, hosted CI status and signed release approval
   separately. No automatically inferred release from passing diagnostics.

Use [BENCH.md](BENCH.md) for exact physical acceptance protocol and
[PROFILE_MATRIX.md](PROFILE_MATRIX.md) for separate build selection. No
flash, deploy or release performed by this audit.

## Offline integration preflight

After preparing the pinned local checkouts, run
`tools/consolidation-preflight.sh PREPARED_DINGHY PINNED_ROUTER LITTLESEED LITTLESEED_COMMIT PREPARED_LWIP PINNED_BEARSSL`.
It refuses stale firmware overlays and mismatched dependency revisions,
then runs metadata, seven visual host suites, link evidence, BLE/ATT,
combined BLE+VS, actual reciprocal sequencer traces and the encrypted
native radio chain/renewal failure fixture. The separate canonical
`make verify`, real Chrome/CI, physical resource/security checks and
distribution review remain independent gates. No device, public audio
or deployment is accessed by this runner.

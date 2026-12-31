# Native radio / USB visual / BLE-MIDI diagnostic profile matrix

**Local target links and independent host fixtures only. No physical RF
coexistence, USB timing, audio deadline, public origin, release or hardware
qualification.** Source baseline f1542a059ff23ed77c738bd2ae11a3bf4e5caa3c
at checkpoint 92, fresh pinned six-pack prepared tree with standard rings.
All other profiles are independent from shipping stock.

## Choose the profile for the task

| Profile | Application B (free) | RAM code/loop B (free) | Data+BSS B (free) | Pool B (free) |
|---|---:|---:|---:|---:|
| Stock MDMA | 515776 (65788) | 23856 (720) | 96584 (1720) | 298436 (45628) |
| Independent BLE MIDI I/O + USB VS/1, standard synth tables, no native radio extension | 520116 (61448) | 23856 (720) | 96984 (1320) | 298436 (45628) |
| Packed baseline (six-pack, no new native roots) | 458096 (123468) | 23856 (720) | 96584 (1720) | 298436 (45628) |
| Native-only radio, narrow TLS | 533596 (47968) | 23856 (720) | 96520 (1784) | 315436 (28628) |
| Native-only radio, broad TLS | 548992 (32572) | 23856 (720) | 96520 (1784) | 315436 (28628) |
| Native-only radio + USB VS/1 link, narrow TLS | 534460 (47104) | 23856 (720) | 96520 (1784) | 315436 (28628) |
| Native-only radio + USB VS/1 link, broad TLS | 549856 (31708) | 23856 (720) | 96520 (1784) | 315436 (28628) |

Limits: application 581564, RAM code + loop 24576, data+BSS 98304,
pool 344064. Native links enable isolated fixture catalog, native UI,
ordinary full TLS records, four-MSS bounded chain receive and early same-peer
ARP refresh. FIFO 4096 compressed bytes, PCM ring 12288 stereo frames,
initial and re-prime 4096 frames. No larger ring or failed experimental
re-prime/replay/cap expansion. RAM code/loop budget is a static section span,
not an IRQ/stack watermark. Narrow P-256-only vs broad mixed-algorithm
fixture roots are independent trust choices, not a flash-saving switch
for unknown origins. No real public CA bundle, trustworthy time/entropy or
physical CCMP/MIC/replay evidence is implied. Keep isolated fixture trust.

The six-pack packed tables have earlier exact host coefficient/pattern
equivalence, but target reconstruction CPU/ISR timing remains unqualified.
Native USB VS link adds 864 B application, leaves the other linked
section totals unchanged (the retained 12-byte `visual_signal` BSS object
fits existing layout). Display-only native broad has only 1100 bytes free
without VS; a display-only + VS combination is **not measured here** and
not a safe extrapolation. Prefer six-pack standard-ring broad lab as the
candidate for the separate native-radio bench, not a release.

### Explicit separation

- **LittleSeed MIDI + site visual:** independent standard MDMA BLE/VS
  lab. Existing actual prepared USB endpoint/lease and pinned BLE ATT
  fixture passed: 79 BLE tick events with VS off/on, 0 vs 25 snapshots,
  identical renderer PCM, congestion/source-isolation paths and stack
  tests. Package SHA below is diagnostic, not install advice.
- **Standalone native radio:** native-only mode omits local HTTP browser
  listener/page/client objects, not the stock BLE input firmware or the
  USB MIDI path. It does not imply simultaneous Wi-Fi and BLE RF; the
  enhanced bidirectional BLE-MIDI/clock flag is deliberately not applied
  in this radio link. Existing docs require Bluetooth off for radio and
  Wi-Fi off for the initial BLE MIDI bench. Radio + enhanced BLE interop
  is not a qualified combined profile. Do not pretend the two successful
  independent profiles are a simultaneous RF test.
- **Optional USB VS with native radio:** the only extra flag in this
  link matrix is the existing VS/1 compile feature, applied to the actual
  native UI unity translation unit. No BLE interop symbol is retained,
  and the native-only link still proves browser Hub objects absent.
  VS/1 sends small USB transport/meter snapshots, not PCM, waveform,
  music or a clock master. It suppresses private Radio/Wi-Fi settings
  screens; radio-only playback need not produce running sequencer/peak
  semantics. Any waveform/audio-reactive rendering must be supplied by
  its own authorized browser-side input. Native-only does not serve the
  Hub site; a separate host-side site/cockpit is independent.
  This is a **static combined link** only, not a host integration or
  simultaneous hardware test. Start the actual bench with radio alone;
  USB VS can be a separate later stress pass with explicit physical
  approval and deadline/queue measurements.

## Reproduce the checked matrix

Using newly prepared six-pack baseline from this committed source (local
pinned dependency setup, no installed firmware retained by the link probe):

```sh
XDG_CACHE_HOME=/tmp/mdma-build-cache python3 labs/native-radio/prepare_native_baseline.py \
    /tmp/mdma-matrix-six-current --pack-mix --pack-font --pack-lead

export MDMA_NATIVE_ONLY_LAB=1 MDMA_NATIVE_ISOLATED_BENCH=1
export MDMA_NATIVE_UI_LAB=1 MDMA_NATIVE_FULL_RECORD_LAB=1
export MDMA_NATIVE_CHAIN_RX_LAB=1 MDMA_NATIVE_EARLY_ARP_LAB=1
MDMA_NATIVE_VISUAL_MIDI_LAB=0 labs/native-radio/test_link_budget.sh \
    /tmp/mdma-matrix-six-current/toolchain /tmp/mdma-matrix-six-current/dinghy /tmp/mdma-bearssl
MDMA_NATIVE_VISUAL_MIDI_LAB=1 labs/native-radio/test_link_budget.sh \
    /tmp/mdma-matrix-six-current/toolchain /tmp/mdma-matrix-six-current/dinghy /tmp/mdma-bearssl
```

`MDMA_NATIVE_VISUAL_MIDI_LAB` is a **link-probe selector**, not a general
firmware build flag. It requires native-only + UI; only internally compiles
`MDMA_VISUAL_MIDI_LAB=1` into the UI object. Direct
`MDMA_BLE_INTEROP_LAB=1` / `MDMA_VISUAL_MIDI_LAB=1` environment flags,
those flags embedded in inherited `DINGHY_DEFS`, and BLE/VS-enabled prepared
baseline symbols are rejected. This avoids silently measuring mixed objects
or claiming a flag that did not reach the compiled target. Five negative
guard cases exercised (four invalid flag combinations plus actual enhanced
BLE+VS ELF substituted into a disposable pinned baseline). Manifest records
`native_visual`, hashes the copied VS header, requires native-only UI, and
validates 23 malformed/overclaim cases.

The separately existing standard BLE/VS profile builds with its own
`DINGHY_DEFS='-DMDMA_BLE_INTEROP_LAB=1 -DMDMA_VISUAL_MIDI_LAB=1'` through
`firmware/build.py build`, not the native-radio linker, and host checks via
`firmware/tests/ble-vs-coexist.sh` with prepared Dinghy/pinned Router.
Fresh local standard combined SHA:
`97b3118b7b5985aecb512abec9ae8141ff520e0ce60ef4ed8c1381922298fb6b`.
Fresh default stock SHA remains
`fe5bd26058ab56d20993802d49152d4d7a090124a910f16f6cda59e982649b0d`.

No stock or target logic changed by this matrix tooling. Link-only manifests
are local diagnostic hashes of exact objects with ephemeral synthetic roots,
not claims of identical trust-root image bytes. Retain no device-update
package from the native link probe.

Final local link manifest SHA-256 (source baseline plus dirty diagnostic
tooling only): standard native
`fc776bc4331e297f9f526d4d24d6152cc9f6405db02b7910554863c17bc73c6b`,
native + USB VS
`91005bf2746e2f1a1d1e7e54169872ded9d67b0fdf64dce42e8316c5a9da2f72`.
Both passed manifest validation. Fresh independent full-record RSA/stereo320
ICY native host suite (chain, paced, early ARP, renewal loss, fresh retry,
CHOP/BAR capture) passed from the same source, including 0/200ms gap-free
and all source-reference assertions. Longer application catch-up gaps
remain as documented in the paced lab. This is not a native+VS host test.

## Final integrated source recheck

At local checkpoint `622725c2240de4536ab269ccfd01850af4a8d477`, a gated BLE
note-release ownership fix had landed after the prior `f1542a0` matrix
source. A fresh pinned standard BLE+VS target build now measures **520144
B application (61420 free)**, +28 B over the prior row; RAM code/loop
23856, data+BSS 96984 and pool 298436 unchanged. New diagnostic package SHA:
`87860314a2b82b596602f2f9dc69934ba8530379e7cc396cf50988f4ac51cde8`.
The earlier SHA is historical, not the final integrated image. Fresh
stock remains the exact release SHA listed above. This does not certify
BLE/Wi-Fi coexistence or authorize flashing. Final evidence and open
distribution gates: [consolidation audit](CONSOLIDATION.md).

Fresh clean six-pack prepared baseline from final integrated source tree
`b35aa816590640030fa88276023535618d256425` again linked application
458096 B. Independent native broad/narrow and native+USB VS broad/narrow
re-links exactly match the table: **548992/533596** and **549856/534460**
application bytes, respectively, RAM code/loop 23856, data+BSS 96520 and
pool 315436. Final local structurally validated link-only manifest hashes
(source plus dirty audit documentation, no target code changed):
`3c07bc282c550d2c35bb32e481303205ff6177caf8dfc475f480baaab5089082`
(radio) and
`10ce4d048b3e72b2f7c3520cf9f944863bd2cea4d0be48aeebcfa485b9c101ad`
(radio + USB VS). No native installable artifact retained by the probe.

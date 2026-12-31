# Native radio: physical qualification plan (not permission to flash)

The full-record, broad TLS native panel is compiled and linked. The experiments are **not a shipping firmware or a proven working physical radio**. The board's UTC, raw entropy and protected Wi-Fi receive integrity are not qualified. Do not set the arm's qualification flags just to make the screen play. A local synthetic test peer is provided to avoid public content and certificate uncertainty.

Before selecting a build profile, use the [native radio / USB visual / BLE-MIDI profile matrix](PROFILE_MATRIX.md). It separates the exact link-only USB VS variant from the independent BLE-MIDI bench; neither qualifies simultaneous Wi-Fi/BLE RF operation.

## 1. Recovery and controlled input

- Obtain explicit permission for installation later. Verify device model, USB **data** enumeration, known-good stock image hash and recovery method first. Preserve City/project export, SAMPLE/VOCAL recordings and backups separately; do not assume one settings JSON contains audio. Existing stock 1.2.9 hash is recorded in CHECKPOINT.md. If USB/rescue is uncertain, stop before flashing.
- Exact linker diagnostic uses six opt-in lossless pack options, native UI, full-record, stack paint; narrow/broad CA fixture variant and optional separate RNG/RX probes. Generated diagnostic ELFs are temporary, not flashable release packages. A reviewed bench package, exact hash, recovery image and authenticated provisioning interface still need to be prepared after permission.
- Use an isolated WPA2 test AP and a PC on the same private IPv4 subnet. Provide local DNS A record for `radio.fixture.test` to the PC; no public DNS fallback or browser. Ensure local firewall permits intended private test port only. Do not expose this peer to WAN.
- Generate ephemeral lab CA and synthetic signal (two unrelated test tones, not music) on that PC using Python 3, OpenSSL and FFmpeg:

```sh
python3 labs/native-radio/bench_peer.py prepare ./radio-bench --profile rsa --audio stereo320 --seconds 30
python3 labs/native-radio/bench_peer.py serve ./radio-bench --bind 192.168.50.2
```

Use the actual **private LAN address**, not example IP. Port 443 is required for the FM-1. The server accepts only `https://radio.fixture.test/fixture.mp3` and known Host, TLS 1.2 with appropriate authenticated ECDHE AES-GCM, no proxy/redirect/other files. Stop with Ctrl+C. Never install the generated fixture CA in system-wide trust; use this isolated test CA only. Review the local DER fingerprint from `trust.json`; `gen_trust_bundle.py --profile broad` accepts the RSA fixture root, or narrow for P256. Fixture private key stays local; root signing key discarded.

Host-only verification (never opens LAN port): `python3 labs/native-radio/test_bench_peer.py /path/to/pinned/BearSSL/build/brssl`. Serves on loopback ephemeral port and checks exact synthetic body, peer cert name and path. Real bench playback not established by this test.

### Recreate the exact link input

On a Linux x86-64 build machine with the repo's prerequisites (Git, Node,
Python/Pillow and pinned SDK/toolchain cache), use a new directory:

```sh
python3 labs/native-radio/prepare_native_baseline.py /tmp/mdma-native-input --pack-mix --pack-font --pack-lead
MDMA_NATIVE_ISOLATED_BENCH=1 MDMA_NATIVE_UI_LAB=1 MDMA_NATIVE_FULL_RECORD_LAB=1 \
  labs/native-radio/test_link_budget.sh /tmp/mdma-native-input/toolchain \
  /tmp/mdma-native-input/dinghy /path/to/pinned/BearSSL
```

The first command verifies managed dependency hashes, builds all six
lossless pack options, verifies symbols, records source/toolchain/map
provenance and deletes the generated upgrade package. It refuses an
existing output or dirty source by default; explicitly marked
`--allow-dirty` is only for local experimental work. When using
`JIELI_TOOLCHAIN` supplied independently, use its path in the second
command. The second command verifies the packed font symbols when selected and creates temporary, rooted link-only ELF
variants; it does not package or install the native radio. The explicit
`MDMA_NATIVE_ISOLATED_BENCH=1` profile replaces the eight native preset
choices with the one reserved fixture `https://radio.fixture.test/fixture.mp3`,
rejects edited/other URLs in the direct native lab entrypoint, and requires
both DNS and resolved server to be RFC1918 hosts on the exact leased
subnet. It does not alter the separate browser path or qualify DNS, CA,
UTC, entropy, or Wi-Fi RX. Keep the bench AP isolated from the WAN,
even with this guard. Run the identical synthetic pinned host fixture
with the same flag; it checks external DNS and public/off-subnet DNS
answers are refused before native TCP or audio.

For the genuinely browser-free candidate, add
`MDMA_NATIVE_ONLY_LAB=1` alongside the isolated and UI/full-record flags.
This removes the browser listener, page, HTTP client buffers, photo
buffers and browser PIN/search path from the native link; the radio
panel begins in native mode and cannot toggle to browser. Stale
browser commands are inert even while native PCM is active. The
ordinary stock build and default dual-mode native candidate remain
unchanged. Only the isolated/native-only combination is intended for
the first private test peer; no user content or public radio is needed.

A lower-DSP-risk baseline is also available:
```sh
python3 labs/native-radio/prepare_native_baseline.py /tmp/mdma-display-input --display-only --pack-font
MDMA_NATIVE_ONLY_LAB=1 MDMA_NATIVE_ISOLATED_BENCH=1 MDMA_NATIVE_UI_LAB=1 MDMA_NATIVE_FULL_RECORD_LAB=1 \
  labs/native-radio/test_link_budget.sh /tmp/mdma-display-input/toolchain /tmp/mdma-display-input/dinghy /path/to/pinned/BearSSL
```
Only splash and UI font are packed. Original groove/melody patterns,
lead and mix tables remain linked; no packed audio tables. It cannot
be used with the dual-mode native link or DSP-pack options. Current
link evidence: isolated native-only narrow has 16,656 bytes flash
margin; broad has only 1,260 bytes. Prefer the narrow single-fixture
profile initially if its qualified local CA is appropriate. Real
root/firmware packaging and measured target CPU/stack still required;
six-pack native-only remains an alternative with greater flash margin.

Native-only full-record links also support the explicit
`MDMA_NATIVE_INGEST_CAP=8192` or `16384` experiment (default 4096).
These spend 4 or 12 KiB of newly available pool on compressed input,
not on the PCM prebuffer or TLS record size; stock/dual-mode and the
default native path are unchanged. It is a buffer/backpressure option,
not a demonstrated reduction in physical CPU time or underruns.
Compare the exact same test peer and observed foreground/ISR timing
before picking a capacity.

Two additional native-only full-record options have been linked and
host-tested: `MDMA_NATIVE_PCM_FRAMES=16384 MDMA_NATIVE_INGEST_CAP=8192`
(approximately 372 ms maximum stereo PCM queue), or
`MDMA_NATIVE_PCM_FRAMES=14336 MDMA_NATIVE_INGEST_CAP=16384`
(approximately 325 ms maximum queue). Both retain the 4096-frame
initial prime (approximately 93 ms), occupy the same pool and leave
8,148 bytes in the current display-only target link. The default
12288-frame ring remains (approximately 279 ms max). The two largest
rings together are rejected by the current budget. An expanded queue
can absorb more time at the cost of greater potential source latency;
real Wi-Fi jitter and capture/ISR timing still need qualification.




The three optional
switches add exact compressor, small-font and lead-filter packs to the original three.
The font pack checks the exact pinned renderer/font hashes before editing
only the fresh prepared input; Terminus remains under SIL OFL 1.1 with
the pinned source license. Host renderer verification:
`ASAN_OPTIONS=detect_leaks=0 python3 labs/native-radio/test_native_font.py /path/to/unpacked/prepared/dinghy`.
No visual differences were observed in exhaustive host glyph tests;
hardware rendering time and recovery screens remain to be tested.
The lead filter pack reconstructs the exact Q28 lowpass numerator from
the two denominator coefficients plus one correction bit per bin. Test
all exact values and rendered lead trajectories using
`labs/native-radio/test_packed_lead.sh`; physical audio ISR time
remains a separate mandatory check.

For a reproducible **link-only evidence manifest**, set
`MDMA_NATIVE_LINK_REPORT=/tmp/mdma-link-evidence.json` on the second
command. It refuses an existing destination, records actual profile
flags, pinned source/toolchain, prepared baseline hashes, actual copied
overlay digests, synthetic fixture anchor object hashes, ELF/map hashes
and link budgets. The temporary candidate ELF is not retained or
packaged. If source was dirty the report explicitly says so; synthetic
root generation may vary, so compare the recorded input hashes rather
than assume every future ELF will be byte-identical. Validate the
structure with `python3 labs/native-radio/link_evidence.py /tmp/mdma-link-evidence.json`.
This is not hardware qualification, real-origin verification, CI or
permission to flash; the physical evidence template stays separate.

The optional `MDMA_NATIVE_AA_LAB=1` link uses the experimental 31-tap
48 kHz downsampling prefilter only. It does not change other source
rates. Compare this variant independently against the default linear
resampler; 48 kHz candidate has 15 input-frame causal delay, retains
the finite output length, and intentionally trades some 20 kHz energy
for lower above-Nyquist output energy. Measure actual foreground service
time, ISR/stack/watermarks and capture alignment before qualification.
Candidate host test: `labs/native-radio/test_antialias.sh /path/to/toolchain`.
Full encrypted synthetic 48 kHz stereo fixture:
`MDMA_NATIVE_AA_LAB=1 MDMA_NATIVE_FULL_RECORD_LAB=1 MDMA_TLS_FIXTURE=rsa MDMA_TLS_AUDIO_FIXTURE=stereo48 MDMA_TLS_ICY_FIXTURE=1 labs/native-radio/test_tls_tcp.sh /path/to/lwip-input /path/to/BearSSL /path/to/pinned/router`.


## 2. Mandatory trust gates

- UTC: qualify platform counter and boot/association identity; independently review actual UTC before using explicit calendar entry. Check leap/date rejection, expiry after 24h, clock rollback and reassociation re-anchor. No clock derived from HTTP/network/build date.
- Entropy: isolated screen uses 64–4096 samples of the existing mixed hardware word output, reports only coarse aggregates and **cannot qualify** the source. Establish the underlying noise source, conditioned/raw boundary, startup and continuous health controls independently. For SP 800-90B-style assessment use proper raw sequential/restart datasets, not only aggregate counts or deterministic software output. Review [NIST assessment tool](https://github.com/usnistgov/SP800-90B_EntropyAssessment) and [validation protocol](https://github.com/usnistgov/ESV-Server/blob/main/Entropy%20Source%20Validation%20Protocol.md). Never share secret seeds or use screening samples for later TLS.
- RX: isolated probe counts only descriptor boundaries and unknown trailer aggregates, not proof of CCMP or replay protection. Review precise chipset documentation and independent controlled positive/negative integrity and replay evidence on the authorized AP before granting RX qualification. Protected bit/WCID and generic CRC/PHY filtering are insufficient. If integrity cannot be established, stop; secure TLS alone is not a substitute for this project gate.
- Public preset provenance (documentation only, reviewed 2026-12-31):
  [Radio France's Open API example](https://developers.radiofrance.fr/doc/en/tutorial-by-example/list-locals-and-webradios)
  documents FIP, FIP Jazz, FIP Groove and FIP Electro host/path matching
  the existing catalog, but with an API query suffix; this is not an
  end-to-end compatibility check of our URLs. Its
  [FAQ](https://developers.radiofrance.fr/doc/faq) restricts storing
  Open API media/data and use of that API for live aggregation. This
  project has not requested or used that API; confirm applicable
  provider permissions independently before any public distribution or
  external content use. Playback availability is not sampling clearance.
  [Nightride's official page](https://nightride.fm/) confirms the
  three brand names, not our precise direct mounts; the
  [RMF official listening page](https://www.rmf.fm/radio/?posluchaj=1Aplikacja)
  confirms online listening, not the catalog's precise direct mount.
  No station audio, live API response, public playlist or media downloaded.
  The existing catalog is unchanged, public origin TLS/media compatibility
  and rights gates remain unresolved.
- CA: synthetic local fixture root is explicit for this peer. Real preset origins have not been verified; previously environment intermediary terminated TLS. Never use that intermediary's presented certs as origin trust. Independently approve real root fingerprints and certificate profile; do not downgrade or disable name/time/CA verification.

## 3. Measured device acceptance, when authorized

Start with mono 64 kbps then 320 kbps stereo/32 kHz (maximum 1440-byte frames), short and sustained. Use the controlled local signal. Record exact candidate SHA/profile, test duration, association/epoch, observed PCM, native poll timer ticks, compressed/PCM high water, transport/TLS error, actual stock ISR block and overrun deltas, global boot maximum, both stack paint spans. Stack paint is a lower-bound touched span, not exact stack peak. Do not call diagnostic scan during the realtime path. Inspect audio at actual listening/capture boundary; host bit-exact tests do not prove device CPU performance.

Any reset, unexpected sound, overrun, unstable stack guard, stuck/repeating entropy, unverified origin, capture ownership failure or incorrect old-epoch teardown is a stop condition. Evaluate USB/BT/clock/audio coexistence and screensaver performance separately. Exercise valid selection, same choice inert, explicit retune, stop, link loss, TLS error and clock expiry. Browser/native must remain mutually exclusive; verify no implicit browser fallback. No public stream or personal recordings required. Keep physical results separate from host fixtures; never release or integrate without the mandatory gates.

## 4. Evidence capture, not automatic qualification

Use `python3 labs/native-radio/bench_evidence.py init /path/to/bench/report.json`
to create a blank local report in a dedicated evidence folder. Enter only
actual measurements, exact candidate SHA and source commit, reviewed gate
statuses and relative evidence paths with SHA-256. Keep evidence local
and free of credentials, raw entropy, private keys, device identifiers,
personal recordings, or unrelated network data.

Run `python3 labs/native-radio/bench_evidence.py check /path/to/bench/report.json`.
The tool refuses pending/synthetic data and diagnoses missing/changed evidence,
short/incomplete measurement, audio overruns/underruns, lost finite PCM and
invalid stack/timing counters. Even a complete report is only **for human
review**, never trust, a release endorsement or an instruction to arm/install.
Review the measured steady-state and setup separately; raw poll highs include
crypto work and IRQ time, and paint is only a touched-span indicator.

# MDMA native radio lab — checkpoint 1
Local-only clone MDMA 2bf7e5d; reference radio-to-drone 0ca2e29. No firmware or release changed.

## Findings
* MDMA's browser decodes stations and POSTs 44.1 kHz PCM16 stereo; UDP 49152 also accepts external PCM. Existing network mixer already routes radio to sample capture and USB.
* Radio To Drone directly fetches compressed HTTP/HTTPS using SDK lwIP sockets, buffers compressed bytes, decodes MP3 with minimp3, buffers PCM and resamples in its render. It has separate source-selection and reconnect logic. Despite the header's AAC description, the actual app/radio.c rejects AAC; don't promise AAC, HLS, MP4, or Ogg.
* RTD uses BearSSL TLS 1.2 but explicitly DOES NOT validate server certificates and documents weak entropy. Do not import that design into MDMA: a secure HTTPS mode needs trusted root/pinning and proper entropy, or fail closed; development can start with test-only HTTP on loopback.
* MDMA's own lightweight station + lwIP raw API is NOT the SDK sockets interface: firmware/hub/lwipopts.h disables sockets, netconn, DNS, UDP, timers; driver accepts only local-subnet TCP destined to port 80; hub output only ARPs the destination, not the default gateway. Native radio needs outbound routing and inbound connection demux before transport can work. Preserve current HTTP Hub auth and existing private network controls.
* Rather than transplant RTD's shared heap, reuse MDMA's existing 49,152 B PCM ring (12288 stereo frames) and creative/mixer route. Introduce a distinct NATIVE source and reset/epoch semantics, bounded input queue, frame-aware backpressure, resample outside ISR, stop cancels stale data. Don't allow three owners simultaneously.
* Qualification reports ~45,628 B pool free and ~1,720 B ordinary BSS free. The probe's static storage is 17,420 B on x86_64 (decoder 6,668 B, input 6,144 B, PCM 4,608 B); this excludes stack/frame workspace, compressed ring, TLS, and actual target sizes. Must measure target stack; avoid allocating regular BSS or a duplicate PCM ring. A 16 KiB compressed queue gives ~1.0s at 128 kbit/s and leaves ~11.8 KiB of that reported pool after the probe, insufficient for RTD's ~16.7 KiB TLS record alone. Budget alternatives: mutually exclusive memory arenas, smaller bounded ring or negotiated TLS record size after profiling. Do not claim safe runtime headroom from linker.

## Verified
- Existing regression: ASAN_OPTIONS=detect_leaks=0 make quick TESTS='radio-player network-native creative' => 3/3 passed. LSAN failed under executor tracing; leak checks are not covered.
- Local decoder probe: labs/native-radio/test.sh -> MP3 synthetic sine 44.1 kHz stereo, 48 kHz mono, 32 kHz stereo, rejects junk; no station/audio downloaded. Third-party minimp3 header retains CC0 attribution. Host only, not physical FM-1.
- Both remote repositories untouched; no push.

## Next checkpoint
1. Design and host-test a bounded outgoing TCP routing/demultiplex seam, preserve local port 80 path; route off-subnet via gateway, ARP handling, no unrestricted ingress.
2. Implement HTTP framing parser for test fixtures (status, chunked transfer, bounded redirect and rejection of unsupported codecs/headers); host tests for split TCP fragments, overflow, cancellation.
3. Decoder backpressure and fixed-point resampling tested against MDMA PCM ring (mono/stereo 32/44.1/48k), one source at a time; independent capture and transport regression.
4. Measure target linker, stack watermark and decoder timing before feature flag; trusted TLS, reconnect, favorites/source catalog. Then controlled physical bench; never flash remotely. Keep browser Hub as fallback.

## Checkpoint 2 — outbound routing policy prototype
Added route.h + test_route.c, host-only independent seam. Tests verify on-subnet destination goes direct, off-subnet uses gateway, invalid subnet/gateway/multicast/address/fragment/truncation fails closed, local port 80 stays LAN-only, and only an explicitly active exact peer/local-port tuple is accepted for an outbound flow. UBSan test passed. This does not transmit real TCP or verify checksums; integrate using actual driver ARP, gateway and netif addresses, verify exact BSSID/receiver/source MAC, leave TCP sequence/state/checksum to lwIP. Need inspect pinned Wi-Fi source and test in-memory routed link before enabling production. No Internet stations fetched, no real FM-1 tested.

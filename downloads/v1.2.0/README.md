# MDMA 1.2.0 — staged control correction

This numbered build is prepared for qualification. It has not replaced the published Latest.

- [Firmware image](mdma-1.2.0.fwsc) · [SHA-256](SHA256SUMS)
- [Installation and recovery](../../docs/install.md) · [Qualification checkpoint](../../docs/rc/1.2.0-layer-unification.md)
- [Previous public 1.0.0](../v1.0.0/README.md)

Back up your cities and begin at low output volume.

**Current revision.** ARP plays pitched words and both short and bar takes. Select a strip with SELECT in ARP, OCT−/OCT+ in full ENV, or hold SEQ and turn SELECT in the sequencer. [Global](../../docs/controls.md) has 18 settings. Factory Reset is last in [Advanced](../../docs/advanced.md) under Maintenance. The [previous firmware](https://github.com/mdmarinato/MDMA/tree/11bed18084125438631c02a1a50360ecebcdd4f3/downloads/v1.2.0) remains available.

The current staged build aligns ON/OFF and VU across all eight rows, gives VOCAL and SAMPLE PUNCH/LOOP/BEAT controls, and provides four independent session LFO slots A–D with DEPTH/RATE on K3/K4. It retains the one-tap EDIT, empty-take protection and earlier navigation corrections. Core synth timbres and capture encodings are unchanged. An earlier build’s emulator comparison identified one adaptive audio-guard timing difference at 100 MHz under six-layer playback; see the current qualification evidence. Reader announces the selected LFO slot for Sample and Vocal. The previous package is preserved at [6b2d5ff](https://github.com/mdmarinato/MDMA/tree/6b2d5ff8b54020e0204d7343b569d9d31f976c0e/downloads/v1.2.0). An earlier package is retained in [commit befcb2c](https://github.com/mdmarinato/MDMA/tree/befcb2c72f39ca8be9181061377a92011c6b914a/downloads/v1.2.0). The first staged package is retained in [commit c2a19e4](https://github.com/mdmarinato/MDMA/tree/c2a19e49f97797f79fda441db5f9534c175772ae/downloads/v1.2.0); use the current checksum when selecting the revised build.

Use the qualification checklist to test these controls on the FM-1. Physical qualification and promotion to Latest are separate from the software results. Preserve the verified previous image for rollback.

# Historical unified instrument review

For 1.3.0 see the [current verification](qualification.md), [hardware checklist](hardware.md) and [installation guide](install.md).

**0.9.9 preview** · [Preview changes](../CHANGELOG.md) · [Local City Designer](backup.html) · [Verification](qualification.md)

**MDMA 0.9.9** still needs a full physical pass on the numbered package. Use the [section guide](advanced.md) and [device checklist](hardware.md) with a backed-up test project. Record the build digest for each run. The RC1 tests below describe a different architecture.

## Earlier 0.9.6 priorities

Retest the RC5 and RC7 Radio crashes on a spare project. Check wireless startup, panel lighting, the double-tap GLO shortcut, MIDI Learn, wireless entry and both [USB accessibility clients](accessibility.md). Review all rows in the [device checklist](hardware.md). Keep the physical tests and the release decision separate from the [software results](qualification.md).

## Checks before another release

1. Verify ENV with empty, full and active route slots. Opening a bank must leave sound and routing intact. Confirm tap, hold and release gestures on every stage view.
2. Test all three skins. Rotate SELECT, enter with OCT+, back out with OCT- and return to LIST with HOME. Verify SEL cannot accidentally launch a section. Check help, titles, row alignment, value extremes and long names.
3. Navigate during playback with a spare edit and external clock. Monitor audio, USB enumeration and late blocks. Check the selected city, layer, scene, skin and RECORD MONITOR on return. A restart, lost edits or an unexpected output jump blocks release.
4. For each available service, verify its controls, actual signal paths and recovery from unplugging or a failed connection. Mark unavailable functions explicitly. Start with MASTER low and host monitoring disabled. Never share credentials or flash dumps.
5. Record a silent take, keep it using OCT+, undo it, then record with monitoring enabled. Check both cancellation controls, OCT- and REC. Save all cities and verify backup, cold boot, restore and recovery on a spare project. Retest all three skins and every supported device revision.
6. Repeat host, emulator, display, audio deadline and memory checks on the exact source. Compare independent builds. Review removed RC1 capabilities with the owner before updating manifests, downloads or tags.

## RC1 archive

The rest of this review applies only to **MDMA 0.8.6-rc1**.

<details>
<summary>Show RC1 instructions and checks</summary>

[Candidate and matching editor](../downloads/v0.8.6-rc1/README.md) · [Measurements](qualification.md) · [Controls](https://github.com/mdmarinato/MDMA/blob/f4600c1ff6d4d15b9d20ac9c9f1c2f13e5738cf8/docs/controls.md) · [Additional modes](advanced.md#rc1-archive) · [Recovery](install.md#recovery)

**Decision — ready for a controlled FM-1 test.** Keep 0.8.5 as the stable download. The emulator can check navigation, timing and flash snapshots. It cannot establish RF performance, analog audio quality or whether a USB host works with the physical device. The candidate is for the M-VAVE FM-1.

## Interface review

| Area | Checked in software | Confirm on the FM-1 |
| --- | --- | --- |
| LIST, MAP, MIXER | Pending city feedback, skin changes, live/static map, six layers, stage banks, mixer tools, A/B and encoder page | Check button timing, LEDs, knob acceleration, dim text and contrast in daylight. Listen for clicks at scene changes. |
| EDIT, SOUND, FX, EQ | Six layer pages, parameter values, quick banks, route and envelope shortcuts and hold/release gestures | Verify EDIT alone, EDIT + FX, FX hold + knob, LFO and ENV tap versus hold. Compare the restored mix by ear. |
| SEQ, ARP, SCALE | Drum and melodic steps, held-step banks, draft audition and cancellation, direct play, copy, paste, undo, redo and fills | Check held chords, fast key release, step selection and tempo sweep. Repeat with USB and TRS clock. |
| Performance tools | Routes, Envelope, Tuning, Mutes, Scope, Studio, Levels and System. Layer labels and OCT- / OCT+ follow the selected layer. | Confirm a layer change preserves the tuning pitch, mute group and trace. Tuning applies across pitched layers. Scope shows the complete mix. |
| GLO, SAVE, MIDI LEARN | Fourteen rows, inline headings, six visible settings, rail and footer, review dialogs, factory protections, record monitor, assignment and cancellation | Check long names, slow and fast SELECT, first and last rows, generated cities and a copy of a project. Reopen help during a confirmation. |
| Advanced | Eight destination prompts and help panels, blocked launches, one-shot requests, return gesture and flash snapshots | Verify the selected row, USB reconnect, audible transition and two-key return. The router has its own status bar and controls. It does not inherit Prisma and Classic. |
| City Designer | Project checks, simulated USB messages, desktop and mobile layouts, MIDI and stem export | Export and restore a disposable set over a real USB cable. Confirm all cities, active city, steps and separate on-device backup. |

## Required before an official build

Use a copy of a project. Record the package hash, device and flash model, power source, USB host and any repeatable failure. Never attach credentials or raw flash. Stop on unexpected reset, lost edits, a failed save or sudden loud output.

1. **Recovery and isolation.** Verify the download, main backup and available recovery procedure first. On cold boot check System and the saved song. Try a blocked switch during playback, during a take and with unsaved edits. Cancel once. Save ALL CITIES, wait for verification, enter each destination and return. Hold HOME + GLO for one second and release both. Cold boot again. Check a known saved set and backup. Test read-only HOME boot and OCT- recovery separately. Do not interrupt a flash write on a working unit.
2. **Recording and controls.** Keep a short take with RECORD MONITOR off. Only the local audition should disappear. Listen to the take and undo it. Repeat with monitoring on, change skin and check contextual help. Run the [instrument checklist](https://github.com/mdmarinato/MDMA/blob/f4600c1ff6d4d15b9d20ac9c9f1c2f13e5738cf8/docs/hardware.md) in full.
3. **USB and mixer.** Start with MASTER low, USB OUT off and host monitoring disabled. Check both stereo channels and all six source routes, raw and post-FX. Verify mute, solo, input trims, master mute, cable reconnect and no unintended feedback. Confirm that leaving MIDI sends note-offs, restores transposition and leaves MASTER on audio.
4. **Bluetooth and FX.** Confirm pairing, cancellation, reconnect, one source at a time across two phones and recovery from signal loss. Log the actual codec negotiated. Try SBC and AAC first. Exercise the remaining codecs only with compatible senders. Toggle the chain, each bypass, all EQ bands, the two dynamics algorithms and settings. Save and recall at least one preset per bank after a cold start. Compare all visualizers and codec-dependent fallback.
5. **Wi-Fi.** Use a private 2.4 GHz WPA2 test network. Test a wrong password, joining, DHCP address, local stereo playback, silence after stopping, packet loss, sender change, reconnection and removal after restart. Look for SAVE FAILED and PORT UNAVAILABLE. Verify no password or network name reaches speech over USB. UDP playback needs an external sender and a trusted network.
6. **Endurance and recovery.** Run the instrument and each audio receiver separately for at least 30 minutes. Log peak load, late blocks, resets, channel balance, drift, noise, dropouts and USB stability. Repeat the boot and storage checks on each supported flash revision available. Mark unavailable hardware and codecs as unverified.

## Test record

Record each run against its digest. Keep this table free of private information.

| Item | Record |
| --- | --- |
| Device | FM-1 revision, flash ID, power source and volume at start |
| Connection | USB host and software, phone model and actual codec, network band |
| Result | Pass, fail or untested, elapsed time and exact gesture or routing |
| Recovery | Last visible message, reboot behavior, project and backup verification |
| Timing | Maximum block time, late blocks, audible artifacts and selected visualizer |

## Remaining engineering and publication work

- The two runtimes have exclusive use of SRAM. Parallel synth plus Bluetooth effects, Wi-Fi internet radio, automatic station catalogs and incoming wireless recording into the sequencer are separate projects. Do not advertise them for this build.
- An unknown sector or a damaged ownership stamp blocks an Advanced write. A private sector with a valid stamp can be reused after an interrupted payload. Preserve the old data. Test the refusal path and verify settings after restart. Check whether a non-destructive repair tool is needed before supporting devices with conflicting sector layouts. The normal city backup excludes these sectors.
- The Wi-Fi keyboard offers a subset of punctuation. A failed forget can leave an older credential in flash. Before broader rollout review character coverage, network list truncation, protected settings and an explicit visual cue during the router exit hold.
- Inspect the upstream AAC and platform compiler warnings before changing pinned dependencies. Recheck codec notices, distribution terms and any certification required for the intended product. Keep the [source and notices](../firmware/notices/README.md) with the firmware.
- Resolve any device regressions in a new candidate. Keep this test link immutable. After owner approval, rebuild the numbered image twice, rerun host, browser, timing, update and recovery checks and recheck the final binary on device. Refresh the editor, screenshots, package digests, emulator pin, Firmware Hub, release notes and download links together. Merge and tag only the approved commit. Verify the public assets and rollback path.

</details>

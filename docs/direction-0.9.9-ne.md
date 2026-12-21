# MDMA after 0.9.9-ne · decisions and release direction

**Decision: freeze feature scope, validate one hash, then promote that exact source.** A new visual or audio feature is less valuable now than proving that Radio, Sample, Vocal and flash stay independent under stress.

## Done: what to keep

- **A musical instrument, not a settings browser.** LIST shows the six main instruments immediately. Vocal and Sample are one SELECT page away. MIX → FX → EQ works the same way for every strip. A mode is not an on/off indicator. Keep the existing skins, dynamic color and compact English copy.
- **Three scopes, visibly distinct.** Global device preferences go in GLO/Advanced. Per-city sound and patterns belong in TOOLS/the layer. Session-only clips, free-form phrases, drafts and uploaded images are never quietly promoted to permanent project data. SAVE, Reset Cities and Factory Reset mean different things.
- **Capture once, play independently.** CHOP is a short instrument/one-shot; LOOP covers a full 4/4 bar. Radio is the source of a recording, not the owner of its transport. USER exposes step edits, while FREE and DERIVE describe the automatic gate without fake controls.
- **Two clocks for video, never silently combined.** MAP telemetry uses the device audio counter and records browser receipt separately. Start with an audible cue after silence; add one toward the end to measure drift. The first transient suggestion helps an editor find the cut; it doesn't guarantee or automatically apply alignment.
- **Preserve the five projects.** Earlier read-only sync checks recorded the adjacent repository checkpoints: `circuit2dsp` `26efa7d`, `littleseed` `7e1dd67`, `adv-emu` `7786c54`, `freeforge` `f494366`. Those were baseline checks, not fresh release sign-offs. The panel and firmware changes in this review are MDMA-only. Keep circuit2dsp's WDF/Vult/VPS work separate, and keep littleseed's public focus on firmware rather than Studio.

## Deliberately not done

| Item | Why not now |
|---|---|
| A clip per city, retained across boot | One shared recording keeps RAM bounded and avoids a new flash format, write endurance risks and long save times. Per-city control and pattern memories are already separate. Eight simultaneous clips are not a feature of this build. |
| Exact battery percentage or guaranteed wall-charger detection | Raw ADC gives an estimate and the charger flags may not be available on every cable/unit. USB data detection cannot certify charger state. Report uncertainty rather than showing a false CHARGING label. |
| Automatic video generation or sample-accurate A/V sync | The export supplies events and a reference clock. Browser buffering, video capture and USB/audio latency still require measurement. Do not change the musical engine to solve an export timing task. |
| Remote DSP / VST host / new repository | The email and diagram were planning inputs, not approval to integrate or publish. Keep Remote DSP distinct from Live Visual. If pursued, validate dry stereo 44.1 kHz USB on Windows first, measure round-trip latency, jitter and underruns, then decide whether Wi-Fi and an opt-in MDMA bridge are worth supporting. Do not run desktop plugins on the FM-1. |
| Public release, tags, updated binary links or new PR integration | Source and release artifact must match the accepted hardware hash. PR #36 remains a draft and its release-branch head is not the candidate-branch head. Stable 0.8.5 stays available and the numbered public test archive is not replaced by this review. |

## Next physical pass: one session in this order

| Order | What to test | Pass / failure signal |
|---|---|---|
| 1. Scope and controls | From LIST, go past SPARKS, inspect the empty Sample route, and cycle MIX/FX/EQ on both session layers in each skin. Switch Bass/Lead to ALIEN in one city's Sound, visit another, then return. | No text collisions or wrong city changes. Other city stays untouched. Short/double/hold FX remain distinct. |
| 2. Independence | Play Radio with all layers on. Capture CHOP, then LOOP. With Sample and Vocal audible, pause/resume Radio using PLAY+HOME from LIST and another screen. Try K1–K4 in USER and all LOOP controls. | No change of page, tempo or synth transport. The same Radio source resumes; stored clip and Vocal still sound while Radio is paused. FREE/DERIVE show no grid; USER hit/slice/pitch/level affect only the selected step. |
| 3. Write windows | SAVE with Radio streaming and with Radio paused. Repeat with an OFF Sample clip retained and Vocal OFF; try SAVE while Vocal is looping. Reset Current City, then Reset All Cities on a backup project. | Active radio requests pause; paused/idle radio is not mistaken for playback. SAVE stops local sources without discarding the completed clip; City Reset clears the clip and stops Vocal without shutting down Radio. Other cities and global preferences keep their defined scope. |
| 4. Power and timing | Plug a data USB cable into an active computer and unplug on Advanced → Battery; repeat separately with a wall adapter. Record Live Visual with an early and late hit. | USB POWER tracks a confirmed host without claiming charge. Verify actual charge if the board reports it. MAP export has its snapshot and event times; note the offset and drift instead of assuming alignment. |
| 5. Destructive test, last | Export a backup, use a disposable project and keep power connected. While audio is active, confirm GLO → Factory Reset. Try connected USB or wireless only on this nonessential setup. | Firmware stops sources, waits for safe shutdown, then resets and reboots. MDMA user data returns to defaults; firmware and calibration survive. A blocked preflight must not erase anything. |

## Promotion gate

Record **device model, package SHA, cable/source, exact gesture, expected/actual result and reboot result** for any failure. After passing: integrate the candidate branch into the release branch; rerun CI on that exact head; update the correct release notes, screenshots, checksums and download references; review and merge the draft only under the release authorization for the chosen version. Verify public download bytes after publishing and keep 0.8.5 available for rollback. If something fails, patch only that defect, build a new hash and state explicitly what must be retested.

# MDMA 0.9.9-ne · compiled candidate review

**Verdict: ready for a focused FM-1 retest, not for public release.** The public focus remains the firmware. Stable 0.8.5 and the existing public test downloads were not changed.

## What exactly was built

| Item | Result |
|---|---|
| Review label | `0.9.9-ne`, a private checkpoint, not a Git tag |
| On-device version / package identity | `0.9.9` / `FM-1_63770001` |
| Local package name / size | `mdma-0.9.9-ne.fwsc` / 612,252 bytes |
| Firmware SHA-256 | `62fcd18b8bec5792a9514e0dc98b7a1c4d3fbe65266870e26a633c9e750ecfa2` |
| Matching Live Visual | Existing `docs/live.html`, unchanged; SHA-256 `a20e61f7ccf22628ca5c96a055d5361905fff126fdfd4d6c76a405a283363d5f` |
| App / data+BSS / pool | 494,672 / 581,564 B; 95,704 / 98,304 B; 338,372 / 344,064 B used |
| RAM code + loop buffer | 23,856 / 24,576 B used. Budget remaining: 720 B |
| Release state | [PR #36](https://github.com/mdmarinato/MDMA/pull/36) remains draft on `release/0.9.5`; this checkpoint is on `fix/0.9.6-radio-display` |

Build from this commit with `python3 firmware/build.py build --stage-release 0.9.9`, then compare the hash of `build/mdma-0.9.9.fwsc`. Two independent compilations produced byte-for-byte identical packages. The `-ne` filename identifies the review build without changing the device/updater identity. No firmware binary is being delivered or published with this review.

## What changed from the 0.9.6 handoff

| Area | Final behavior in this candidate |
|---|---|
| GLO and Advanced | Double-tap GLO from Home **or** GLO for Advanced; one tap returns to GLO. Global pages strike the displayed city name as a scope cue; PRESETS still changes the city and its accent. Generate, Delete, Reset Cities and Factory Reset stay in GLO. Shared device settings have no city copies. Workflow and Performance no longer duplicate each other. |
| City tools | Double FX opens TOOLS, ordered Tempo, Sound, Mixer, EQ, FX, Sampler, Meters. Sound owns per-city Bass and Lead HOLD / ALIEN using the existing project fields. Tempo keeps city BPM separate from shared BPM Release and Swing; neither is duplicated in GLO. Older global Bass/Lead bytes are retained for downgrade, not copied over city records. |
| LIST and controls | The first page has six instrument rows, DRUMS through SPARKS. SELECT past SPARKS pages down to VOCAL and SAMPLE. Both use the same footer geometry and skin styles, start in MIX, and cycle MIX → FX → EQ with short FX. ALGORITHM sets the focused playback mode; PRESETS changes city. It no longer behaves like PRESETS in Meters. Empty Sample has a clear Radio shortcut, not pretend gains or a playing state. |
| Vocal | The row shows ON/OFF; playback mode is separate. ALGORITHM cycles PUNCH (one phrase), LOOP (repeat) and BEAT (clocked words). SEL toggles the player or arms/disarms BEAT. EDIT/REC opens text entry; phrase audition, copy/paste and per-city drafts remain. SEQ opens the per-city 16-step word pattern; only BEAT edits the grid. MIX cards show Pitch, Speed, Clarity and Level. |
| Sample and Radio | With SAMPLE EMPTY, SEL/REC opens Radio; Radio REC opens CAPTURE, where SELECT chooses CHOP (original 4,096 PCM samples, about 0.37 s) or LOOP (one 4/4 bar at capture tempo). Capture taps raw audio before the Radio level. A completed clip is a separate layer: muting, pausing or disconnecting Radio does not stop or fade it. Sample and Vocal can play together. Sample is always in LIST, and only joins MAP after capture. |
| Sample editing | CHOP retains waveform, trim, TONE response, MIDI one-shots and original PCM. NORMAL/GRAIN/LORENZ live in SOUND, not the capture picker. LOOP has Level, Tone, Low EQ and High EQ, using the existing sample insert; zero EQ changes nothing. FREE shows **NO STEP GATE** and DERIVE **DRUM PATTERN GATE**, with no step grid. USER has the grid and K1 Hit, K2 Slice, K3 Pitch and K4 Level. |
| FX gestures | Hold FX for LIVE MASTER FX across all eight layers, including Vocal and Sample; release restores the saved controls. Short FX cycles banks and double FX opens TOOLS. EDIT hold does not launch the old Live Mix action. REC hold no longer changes skin. |
| Radio and Hub | Hold GLO and tap HOME/FX/SEL for Radio/Wi-Fi/Bluetooth detail. Wi-Fi → Open Radio goes to that same Radio page with the URL and pairing code. Radio has independent volume (0–100%), meter and native keyboard search. Search shows result count / visible results in English and can finish while audio streams. Hold PLAY and tap HOME to pause/resume the paired browser source without leaving the page or toggling the groove. A local file resumes in place; live streams may rejoin their live point. Hub keeps the approved visual style and city-color behavior. Wallpaper, Screensaver and City Backup use separate containers and image slots. |
| Display and Battery | Prisma is refracted waves without a triangle, within the Fractal bounds. Session-layer colors follow the selected skin's layer accents, not the city heading. Wallpaper and Saver Style remain independent; Start Saver sits immediately below Saver Style. Silent Startup is only a checkbox. Battery displays estimated percent; a live USB host counts as external-power evidence, never proof of charging. |
| SAVE and resets | SAVE stops local playback without erasing a completed clip or phrase; active Radio must be paused, and an in-progress capture must finish or be canceled. An idle listener or stopped retained clip is not treated as active streaming. Reset Current City restores that city; Reset All Cities restores the three factory cities. Both stop session playback, clear the shared clip and leave Radio and global preferences alone. Factory Reset is different: explicit SEL confirmation stops audio and shuts down wireless, then validates, erases and verifies owned user sectors before restart. Neither the firmware nor calibration is erased. |
| Live Visual | MAP includes the eight strips with visibility flags. USB MIDI MAP/1 carries a full initial state plus changes, timed in 44.1 kHz firmware audio frames. Live Visual keeps the separate browser time, optional USB audio and recording; the first-second transient is an alignment suggestion, not an applied time shift or sample-accurate guarantee. Sensitive network pages suspend MAP output. |

## What reviewers should inspect first

1. **One control, one scope.** PRESETS cannot be shadowed by ALGORITHM. GLO and Advanced change shared settings; TOOLS changes the city unless marked GLOBAL. Watch focus across GLO, TOOLS, LIST and Radio back paths.
2. **One recording, separate states.** Radio playing, Sample stored, Sample playing, Vocal armed and transport running are independent. A city change can recall controls and phrases, not eight independent recordings. The device holds eight cities total, three factory plus five generated.
3. **Flash only after a deliberate transition.** Normal SAVE keeps the clip in RAM and waits for a quiet write window. Factory Reset stops playback and networking first, then rechecks storage ownership. A radio that cannot shut down or an unrecognized protected region must stop the erase. No default DSP, source PCM or storage format was rewritten for the UI changes.
4. **Render only useful data.** Idle LIST uses partial meter updates. The six-row first page stays stable. The second page and four cards do not overflow on Classic, Prisma or Fractal. Do not treat linked memory figures as measured real-time CPU or stack headroom.

## Evidence

- **Host:** 20/20 quick suites, package/reference checks, and 9,785 panel/help frames without detected text collisions; targeted tests cover city scope and reset, session banks, empty Sample back paths, step lockout and standalone Sample EQ.
- **Native FM-1 emulator:** the exact build opened the empty Sample → Radio → Capture route, cycled Vocal banks, retained the city-specific Sound mode, restored display settings over reboot and completed Factory Reset while the groove was playing. A separate explicit SAVE stopped Vocal LOOP and verified the stored project record. All 16 section routes returned without writing the five save pairs. An injected unowned main sector blocked Factory Reset without an erase.
- **Browser and HTTP:** pinned network-stack tests verify pause drops PCM without losing the source title, resume accepts PCM again, and pairing/search/limits still work. Offline Chromium verifies pause and resume of the same local file, pairing, responsive Hub controls and stereo PCM; it does not simulate RF or charger hardware.
- **Owner's earlier hardware feedback:** Radio with all layers worked on an earlier build and a LOOP played with Radio off. The previous battery indicator did not change on plug/unplug. None of those observations are physical sign-off on this SHA.
- **Not established here:** actual USB charger status on the owner's device, RF endurance, Bluetooth/USB shutdown during Factory Reset, audio/video cross-device drift, or measured on-device CPU usage. Follow the [hardware checklist](hardware.md) and [direction memo](direction-0.9.9-ne.md).

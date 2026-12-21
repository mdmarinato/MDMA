# Checkpoint de auditoria · 0.9.9

[PR de acompanhamento #38](https://github.com/mdmarinato/MDMA/pull/38).

Base auditada `4fd3079`, branch de trabalho `correcao-0.9.9`. O [manifesto da prévia](firmware/preview.sha256) identifica a imagem local. A [auditoria de uso](docs/ux/Protocolo-UX.md) define o ciclo de reteste.

- Implementadas as correções de recaptura, FX seguido de knob, SCENES, retorno por Wi-Fi, Help de MIDI, monitor persistente e modo ativo de SAMPLE.
- Rodada independente encontrou MIDI Learn desarmando durante Help e ajuda de Wi-Fi fora de contexto no formulário de nome. Correções em andamento. Capturas e roteiro local em `/workspace/scratch/usuario/`. Recompilar, atualizar o manifesto e pedir ao agente usuário para repetir ambos na nova imagem.
- Retomar com `make quick`, `make verify`, `make panel` e `make bench`; os dois últimos precisam de `EMU_DIR`. Revisar `build/bench/results.json` junto dos logs e dos achados da rodada independente. Validação física pendente.

# MDMA 0.9.9 · FM-1 hardware preview

Branch `release/0.9.9` includes the [reviewed source](docs/review-0.9.9-ne.md) at `0b8d7b4`. Stable remains 0.8.5. The [0.9.6 archive](downloads/v0.9.6/README.md) and draft PR #36 predate this build.

1. Run `make verify` and compare `build/mdma-0.9.9.fwsc` with the [preview checksum](firmware/preview.sha256). Use [City Designer](docs/backup.html) and [Live Visual](docs/live.html) locally until GitHub hosts the release assets.
2. Back up all cities. Check the updater identity `FM-1_63770001`. Follow the [five device tests](docs/direction-0.9.9-ne.md) and [hardware checklist](docs/hardware.md). Record the digest, device, power source and results. Run the erase test last on expendable data.
3. After physical approval, stage the verified image, notes, checksum and memory report under `downloads/v0.9.9/`. Promote the preview digest to the release manifest, retire the preview and public test manifests, refresh pinned links and rerun CI. Review the release diff before tagging. Keep 0.8.5 available for rollback.

For a repeatable UI review, run `make panel EMU_DIR=/path/to/web/dist`. Open the [screen index](docs/screens.md) and compare each section with its Help. The 0.9.9 changes also separate the Tools and Advanced help titles, protect hidden Sample modes and update the Hub companion URLs.

## Historical handoff · 0.9.6



- Classic transport, step strip and BPM alignment, shorter headings, Prisma and Fractal skins. Sample and Vocal use the same meters as the six instrument layers. Partial meter refreshes reduce LCD work. No hardware CPU percentage has been measured.
- [Sample and Vocal](docs/creative-tools.md) include per-city controls, session mixing, EQ and automated scene FX. One short mono capture is shared. Vocal supports phrase playback, copy and paste. BEAT advances a word at a time. Session data is volatile.
- Global settings persist across cities. Display precedes Performance and Advanced is last. Start Saver runs from Display with OCT+. Black pixels still have an LCD backlight. The highest white key toggles transport in GLO. Other pages keep dedicated key mappings where needed.
- [Hub and Radio](docs/advanced.md) have a clean title and keyboard playback. Browser autoplay rules may require one Play gesture. [City Designer](docs/backup.md) imports WAV and renders six stems plus optional backing. [Live Visual](docs/live.md) captures USB display, optional audio, MIDI, Reader and markers. It cannot reconstruct every internal parameter.
- [FM Reader](docs/accessibility.md), startup speech, Silent Startup and the radio credits are documented. Keep public materials focused on firmware.

## Verification and remaining work

Two independent builds matched. All 20 quick suites passed. The panel test covered 9,603 frames with zero detected text collisions or overflow. Timed LCD checks and 13 Advanced sections passed. Five save pairs stayed unchanged. Browser tests used simulated inputs. Check actual audio, timing, long sessions and radio on hardware separately. The pool has 1,100 bytes free.

Direct release is authorized. Before tagging, review CI on #36, finalize release notes and stable links, promote the candidate manifest to firmware/release.sha256 and run make check. Merge the reviewed head, tag v0.9.6 on main, publish the firmware, SHA256SUMS and both HTML tools, then verify public downloads. Keep 0.8.5 available for rollback. Branch new work from the updated main.

## Review checkpoint · 2026-12-21

- Source and firmware candidate are pinned to `62b3aec1608df891f9dd2e9c142e5fec4f1f2284`. For physical validation, use the exact 612,252-byte package and SHA-256 `ecaa6ef13ac8a30b6bee732f5a35057b11112d40c9c9f7741a9b049195121531`. An earlier 0.9.6 binary linked from the PR was replaced with the correct candidate link.
- `d7ff112d5f9493cee1ff316f5f62e4925649993e` changes only the host regression fixture: set global swing to the legacy city swing before each city in the tour. The original PCM fingerprints match in both modes. No firmware source or packaged bytes changed.
- `make check`, all 20 `make quick` suites and all four [GitHub CI jobs for the corrected checkpoint](https://github.com/mdmarinato/MDMA/actions/runs/50775465928) passed. The two HTML tools and staged firmware were checked against their pinned source files. No new physical result is recorded.
- Hardware validation of this exact candidate is pending. Keep #36 unmerged and 0.8.5 stable until the hardware checklist is confirmed. Check CI again on the final reviewed head before merging. Run `make check` after promoting the candidate manifest and updating stable links; tag the resulting main commit and publish the four verified assets using the release workflow. Verify the public files from the release URL and preserve 0.8.5 for rollback.

## Panel feedback test · 2026-12-21

Source: `fix/0.9.6-panel-feedback` at `99d5ca0900683cc241f173f26f5809beee9ac876` before this documentation update. This branch is not merged into [PR #36](https://github.com/mdmarinato/MDMA/pull/36). Keep 0.8.5 stable and keep the previous numbered candidate available until the new exact binary is tested.

- Double-tap GLO from Home or Global to enter Advanced. One tap from Advanced still returns to Global; hold still opens Help.
- Vocal uses a fixed accent in the layer list and meters on all skins. Prisma uses three refracted waves in the same 15 × 16 pixel bounds as Fractal.
- `mdma-0.9.6-ui-test.fwsc` was distributed separately for the physical retest. Firmware SHA-256: `9d326b65eff5df8ead83401378a3ee687dcd1943b5d077d64090b6cda9b31c08` (612,252 bytes, `FM-1_63770001`). The checked-in downloads and candidate manifest on this branch still describe the previous binary. Rebuild the UI candidate with `python3 firmware/build.py build --stage-release 0.9.6` and compare the exact digest above.
- 20 quick suites passed. Host checks covered 9,603 frames and matched PCM through skin changes. In the emulator, double-tapping from Global reopened Advanced, all 13 sections opened and returned, and five save pairs stayed unchanged. Physical UI and Radio with a playing groove are pending for this exact candidate.
- After validation, integrate this branch into the release branch, stage the updated firmware and memory report, refresh the download references and hashes, and follow the release gate above. Do not publish the earlier candidate by mistake.

## Native Hub and Display test · 2026-12-21

This test supersedes `9d326b65…`, on which the owner confirmed Radio with all layers running on a physical FM-1. The new package still needs physical validation. It is separate from the legacy download links in [draft PR #36](https://github.com/mdmarinato/MDMA/pull/36). Stable remains **0.8.5**.

- Source checkpoint before this note: `da216c987083269c3718668bc041f0daacd0fa71` on `fix/0.9.6-radio-display`. Named test package: `mdma-0.9.6-native-hub-test.fwsc`, 612,252 bytes for `FM-1_63770001`. SHA-256: `ba8636ee385958e382688822816e03e7ae50cd1ec61bd93afe54e6c74ab40d75`. Rebuild with `python3 firmware/build.py build --stage-release 0.9.6`. The old checkout package and candidate manifest are intentionally not promoted yet.
- Hold GLO and tap HOME, FX or SEL for the Advanced Radio, Wi-Fi or Bluetooth detail. The shortcut does not start the service. Radio KNOB1 covers 0–100% independently of MASTER and does not alter raw Sample capture, Bluetooth or UDP input. Unity is the previous mix gain.
- Search from the native Radio keyboard. The paired Hub built into the firmware requests the directory and decodes audio; the FM-1 receives the count and up to six names. Browse with SELECT, play with OCT+, and back out with OCT−. Search does not stop the current audio. The screen keeps English status text; there are no blocking pop-ups.
- GLO Display offers Wallpaper DARK / LIGHT / CUSTOM and Saver Style TYPE / LOGO / CUSTOM. The single Hub photo is RAM-only; the preferences persist separately. Older saves are read unchanged. Earlier firmware may reset global preferences after a downgrade from a non-default extended display preference, but the underlying Wi-Fi and city payloads are not changed. The Mixer menu heading is MIX.MENU.
- Host suite passed with unchanged PCM fingerprints, 9,681 panel/help frames and zero detected collisions. Native emulator exercised the three chords, thirteen Advanced sections, reboot, the saved Logo style and Light wallpaper. The paired browser test passed with a mocked station directory and stereo PCM. Independent of those checks, actual FM-1 playback, controls, display and Wi-Fi remain the release gate. See [hardware checklist](docs/hardware.md).
- After physical validation, integrate this exact source, package and memory report into the numbered candidate, update the manifests and pinned download links, rerun release checks, and only then merge/tag/publish. Keep 0.8.5 for rollback.

## Current hardware candidate · Session layer controls

**Use this build instead of all earlier 0.9.6 test files.** `mdma-0.9.6-layer-controls-test.fwsc`, SHA-256 `90ad790dc88bd380574b4b1840575497405b60ebc7536ce3af6f71664a2f473f`, 612,252 bytes for `FM-1_63770001`. The source checkpoint is `77c2e2720471b0cb347df4bc7c5a74cdf4370a9d` on `fix/0.9.6-radio-display` before this note. This contains all Radio, Hub, Display and `MIX.MENU` work above. The checked-in download and candidate manifest still point to an earlier package; do not promote them.

- On the Sample and Vocal rows, SELECT chooses the layer, ALGORITHM changes its mode, and PRESETS changes the city. In the Vocal text editor SELECT chooses a character; ALGORITHM cannot discard or swap the draft, and PRESETS changes city. In Sampler, SELECT still selects actions or steps. On Sample and Vocal strips in Advanced Mixer, FX, EQ and Meters, ALGORITHM changes the session mode and PRESETS changes city.
- Dedicated editors and shared strips now use the same stable Sample and Vocal accents as LIST; the city label retains its own color.
- All 20 quick suites passed. The updated panel and palette suites checked 9,681 frames and matched PCM across skin changes. The FM-1 emulator verified that turning ALGORITHM in the Sampler does not change the city and that PRESETS does. All 13 Advanced sections still returned cleanly. This has not been validated on the physical FM-1.

## Current hardware candidate · FX Menu and Radio VU

**Use this package instead of the earlier 0.9.6 test files.** `mdma-0.9.6-radio-vu-test.fwsc`, SHA-256 `4d131b48c70e8b93772285f44e8549eb66eef1d7c2c1f98f39e463993b7a08cc`, 612,252 bytes for `FM-1_63770001`. Source: `e023156cadb2e624ccbf9e393aa6175ee01869f3` on `fix/0.9.6-radio-display` before this note. Rebuild with `python3 firmware/build.py build --stage-release 0.9.6`. The numbered download and manifest still refer to the older candidate. Keep stable 0.8.5 until the new package is physically validated.

- GLO and shared Advanced pages show the active city with a strike-through. City navigation and color accents remain functional. Generate, Delete and Reset Cities stay in Global as explicit management actions. The remaining Global preferences apply across cities and skins.
- Double FX opens **FX.MENU**: Mixer, FX, EQ, Sampler, Sound, Tempo and Meters. These detail screens retain the ordinary city label. Short and held FX keep their existing behavior; focused Sample/Vocal delay the single action briefly so a double tap cannot start playback or leave LIST. In Tempo, KNOB1 edits only CITY BPM, while KNOB2 (BPM Release) and KNOB3 (Swing) share their settings with GLO.
- Sample and Vocal have matching per-skin accents across LIST and the detail panels. Idle Vocal uses the normal idle fill. No synthesis settings or source PCM were altered by those presentation changes.
- Radio now includes a 55-pixel meter between KNOB1 RADIO VOLUME and its percentage. It measures the browser Radio input after Radio level, independently of MASTER and without including the groove, Sample, Bluetooth or USB playback. Only the meter rectangle redraws while the Radio page is steady.
- Targeted tests covered Radio gain and meter values, raw Sample preservation, Global scope across cities/skins, 9,791 panel frames without text collisions, and identical PCM across live skin changes. FM-1 Emu confirmed the city header, the two menu lists, return paths, retained save pairs and the idle Radio meter. Physical live-radio metering and the full retest remain pending. Test Radio with all layers on, then turn Radio volume to 0% and back to 100%.

## Current hardware candidate · TOOLS and Sampler pattern

**Use this test package in place of earlier 0.9.6 test builds.** `mdma-0.9.6-tools-test.fwsc` (612,252 bytes, FM-1_63770001), SHA-256 `732f7f884e6d72455ee3f3a6c1401a426fe176c30d8f314ea4112ad313ea2ca3`. The existing numbered download remains unchanged. Build twice with `python3 firmware/build.py build --stage-release 0.9.6`; the delivered binary was reproduced byte-for-byte.

- Double FX opens TOOLS: Tempo, Sound, Mixer, EQ, FX, Sampler and Meters. Tempo has per-city BPM and shared BPM Release and Swing; the latter two no longer appear in GLO. Meters uses SELECT for layers and PRESETS for cities. ALGORITHM no longer duplicates PRESETS. Skin changes are available only in GLO; REC retains its recording shortcuts.
- In Sampler, FREE and DERIVE show a read-only grid. DERIVE keeps playing and KNOB4 controls variation. Switch explicitly to USER to edit the manual grid. Help and current guides match.
- The 20 quick checks and package/reference checks passed. FM-1 emulator checks verified menu routes, save pairs, locked DERIVE and USER editing, and display settings across reboot. Awaiting physical validation before refreshing the release assets, merging, tagging or publishing. Stable remains 0.8.5.
- Follow-up design: CHOP should be a one-shot MIDI instrument with a waveform, trim and filter view. LOOP should capture and repeat one full 4/4 bar at the city's tempo, not a fixed-length substitute. Neither is included in this binary.

## Current hardware candidate · CHOP, LOOP and Live Master FX

**Use this file instead of earlier 0.9.6 test builds.** `mdma-0.9.6-chop-loop-live-test.fwsc` (612,252 bytes, FM-1_63770001) SHA-256 `0227734e2a204f5549b180eb35fd355539ec0694e07bb39981b8c4726395ce22`. The numbered in-repository download is unchanged. Rebuild with `python3 firmware/build.py build --stage-release 0.9.6`. Two clean builds matched byte-for-byte.

- CHOP still captures 4,096 original mono PCM samples at 11,025 Hz. MIDI channel 7, note 60 previews the original pitch as a one-shot. EDIT opens the CHOP waveform, trim and actual TONE response. FREE and DERIVE cannot edit steps.
- In Sampler press ENV to choose the capture format. LOOP covers one 4/4 bar at the capture tempo, waits for the next downbeat when the groove is running, and uses compact mono storage. Recapture after substantial tempo changes. The two capture types share one session-only recording.
- Hold FX and turn the four knobs for LIVE MASTER FX across all eight layers. Release FX to restore the saved controls. The gesture remains available over scene FX and no longer lives on EDIT. Short FX, double FX and the explicit FX + SELECT bank picker remain.
- The review fixed Radio search results getting stuck behind queued PCM, bounded search options, trimmed the losslessly compressed Hub document and recovered 8,192 bytes in the audio pool by overlaying mutually exclusive captures. The final link reports application 485,988/581,564 B; RAM code plus loop 23,856/24,576 B; data/BSS 95,560/98,304 B; pool 334,772/344,064 B. These are static measurements, not physical CPU or stack measurements.
- 20/20 quick suites and references passed. Host coverage includes all 181 integer BPM values (60–240), original short PCM, MIDI one-shots and both post-inserts. FM-1 emulator checks covered menu/back paths, save pairs, display retention and live controls with synth, Sample and Vocal focus. Offline Chromium covered desktop/mobile Radio search during PCM streaming. Physical Wi-Fi/Radio, live audio deadlines, MIDI and full retest remain pending.
- Keep stable 0.8.5 published. Do not promote manifests or merge/tag draft PR #36 before the owner confirms this exact binary on the FM-1. See the [physical checklist](docs/hardware.md).

## Current hardware candidate · Simple Sampler and separate Hub images

Use `mdma-0.9.6-sampler-simplified-test.fwsc`, SHA-256 `2bb97096086f4c4e6dfe74efeaabc557ced2a84508291bf1067911a7cc69dfdb` (612,252 bytes, FM-1_63770001). The numbered public archive was not changed. Rebuild with `python3 firmware/build.py build --stage-release 0.9.6`.

- Radio REC and TOOLS → Sampler open CAPTURE. SELECT chooses CHOP (0.37 seconds) or LOOP (one bar), REC records. The LIST always includes Vocal and only adds Sample after capture. Select a Sample and use SEL to play/mute, KNOB1 for level, EDIT for waveform and SEQ for CHOP pattern. Normal, Grain and Lorenz playback are in SOUND, not CAPTURE. FX opens the selected Sample strip and no longer changes the player.
- Radio now mixes separately from the Sample strip. Capture taps raw source before Radio gain; a completed clip retains gain, tone and session inserts when Radio is stopped or disconnected, and a muted clip can be restarted without networking.
- Hub Wallpaper, Screensaver and City Backup use separate containers. Each picture has independent upload, preview and clear with the original full-size RGB332 tile. Hub typography, logo, starting skin/accent and theme behavior are unchanged. GLO uses Workflow rather than repeating the Advanced Performance heading.
- 20/20 quick checks passed. Host audio covered independent levels and replay without Radio, and Hub native and mocked Chromium tests verified independent image slots. Native FM-1 emulation verified menu return paths, capture format selection and display settings. The owner reported that LOOP continued on an earlier binary when Radio was off; the new binary still needs its hardware retest.
- Do not merge, tag or publish until physical validation. Stable remains 0.8.5.

## Current hardware candidate · 0.9.9 with Live Visual MAP capture

Use the private `mdma-0.9.9.fwsc` delivered with matching `MDMA-Live-Visual-0.9.9.html` (the existing Hub link still serves the earlier public archive). Firmware: 612,252 bytes, FM-1_63770001, SHA-256 `6e6210a3677c7a7f3df1f3dc81558d45d01aba143a702be7e289a7062cc6f578`. Live Visual: SHA-256 `a20e61f7ccf22628ca5c96a055d5361905fff126fdfd4d6c76a405a283363d5f`. Rebuild with `python3 firmware/build.py build --stage-release 0.9.9`. Two builds matched byte-for-byte.

- CAPTURE separates CHOP and LOOP. Sample appears in LIST and MAP only after recording, while Vocal stays visible. Sample and Radio gains and routing are independent. Grain and Lorenz are playback options in SOUND. SEQ opens the selected Sample CHOP or Vocal pattern; Vocal BEAT steps are editable per city. Five generated cities fill the eight slots, and a ninth is rejected.
- Reset Cities restores current or all city defaults, clears the shared session Sample and keeps global display/network settings. GLO → Factory Reset uses OCT+ to review, SEL to confirm and OCT− to cancel. Preflights storage ownership, erases and verifies the main and recognized internal project and network/preferences records, and reboots. It never wipes unowned sectors, firmware or radio calibration. Back up before physical testing.
- The Hub preserves its look and skin/color handshake. Wallpaper, Screensaver and City Backup use separate containers. Advanced → Battery reports estimated level and read-only power/charger status; real charger behavior remains to be checked on the FM-1.
- Live Visual opts into USB MIDI MAP/1 during a take. The first snapshot and subsequent changes carry the FM-1 audio frame counter, and the browser records its separate receipt clock. Sample, Vocal, city, scene, BPM, layers, mix/FX and approximate screen coordinates can be reconstructed. An optional initial audio transient suggests a starting cue without applying an offset. Camera/video-to-audio latency remains a physical calibration check.
- 20 quick suites, offline references/checksums, native timed display and menu smoke, Vocal pattern navigation, Factory Reset with saved city/point/preferences sectors and unowned-sector tests, and mocked Chromium Hub and Live Visual (including wrap, deltas, privacy and synthetic transient) passed. The 0.9.8-final build was superseded before delivery. The earlier 0.9.6 device test confirmed an offline LOOP on the owner’s unit, not this exact package.
- Do not promote public downloads or merge/tag/publish until this firmware is physically validated. The existing 0.8.5 stable and draft PR #36 remain unchanged in status.

## Current hardware candidate · 0.9.9 panel follow-up

Test `mdma-0.9.9-panel-retest.fwsc`, 612,252 bytes, FM-1_63770001, SHA-256 `fec1f2fd02da4604b94386dab56660cc270d4aacd23603841a10a55f9a670f71`. Rebuild with `python3 firmware/build.py build --stage-release 0.9.9`. It supersedes the earlier private 0.9.9 firmware. The Live Visual HTML and MAP/1 wire format are unchanged. Distributed separately; do not update the public download, merge or tag before hardware validation.

- **TOOLS → Sound** owns each city's Bass and Lead HOLD / ALIEN settings. The original city fields are persisted in project records; the old global bytes are reserved for downgrade compatibility, not used or copied over cities. OCT+ on LAYER EDIT opens the instrument editor.
- **LIST** has six original instruments on page one. SELECT past SPARKS opens Vocal and Sample. Sample is EMPTY without a clip; SEL or REC opens Radio directly. Both layers use the same aligned footer and controls as the six instruments. Their status is separate from the playback mode. PUNCH is Vocal one-shot; LOOP repeats; BEAT uses the editable word pattern when armed with SEL. Vocal control cards use the existing skin styles. GLO puts START SAVER directly below SAVER STYLE and shows only a checkbox for Silent Startup.
- **Wi-Fi → Open Radio** enters the actual Radio page without a second login screen. OCT− returns to Wi-Fi without ending playback; ENV closes Radio and its code. Sample LOOP retains Level and Tone; KNOB3 and KNOB4 now edit existing low/high Sample EQ, centered at zero, with no new effects at defaults. For CHOP SEQ, the grid and hit, slice, pitch and level are exposed only in USER. FREE and DERIVE show their gate mode without the grid.
- **Battery** adds USB host detection as a fallback when the charger detector does not report power. USB POWER alone never means charging. Retest data USB plug/unplug and a wall adapter separately on the physical FM-1; the percent is still an estimate. Confirm the per-city sound settings, paged LIST, Radio back path, and Sample EQ with actual audio.
- Checks: 20/20 quick suites, offline package/reference checks and 9,785 host panel/help frames with no text overlaps. The host route checks cover EMPTY to Radio to Capture and back, USER hit edits, separate session EQ, and per-city modes. Native smoke tests are not a substitute for USB power or audio tests on the physical unit.


## Current review checkpoint · 0.9.9-ne

This supersedes the previous 0.9.9 panel candidate. Read [the compiled candidate review](docs/review-0.9.9-ne.md) and [the release direction](docs/direction-0.9.9-ne.md). Code and reports are saved on `fix/0.9.6-radio-display`. Do not merge/tag/publish before the exact candidate is physically accepted.

- Build: `python3 firmware/build.py build --stage-release 0.9.9`. Two builds matched; local review filename `mdma-0.9.9-ne.fwsc`, 612,252 B, FM-1_63770001, SHA-256 `62fcd18b8bec5792a9514e0dc98b7a1c4d3fbe65266870e26a633c9e750ecfa2`. No firmware file is being sent with this review.
- Vocal and Sample use a shared MIX / FX / EQ footer, keep playback mode separate, and retain focus during the short FX cycle. SAMPLE EMPTY opens Radio. Hold PLAY and tap HOME to pause or resume the current paired source without changing the page or groove.
- Factory Reset now takes over local audio, USB monitoring/capture and wireless before storage preflight and erase. SAVE stops local session playback without deleting completed clips. An active radio stream blocks writes until paused; an idle listener does not. Both Reset Cities actions leave the separate Radio session alone.
- Host checks, native routes, active-groove Factory Reset, unknown-sector refusal, Vocal LOOP save and browser pause/resume passed. Actual USB charging and active-radio endurance remain on the physical checklist. The existing public downloads and draft PR are unchanged.

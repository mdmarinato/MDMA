# MDMA 0.9.6 · release handoff

[Draft PR #36](https://github.com/mdmarinato/MDMA/pull/36) · [Candidate and checksums](downloads/v0.9.6/README.md) · [Checks](docs/qualification.md) · [Hardware checklist](docs/hardware.md)

Continue on `release/0.9.5`. The target is **0.9.6**. Stable is still 0.8.5. The candidate at `62b3aec1608df891f9dd2e9c142e5fec4f1f2284` supersedes earlier builds with the same version number. Check the SHA-256 before flashing.

## Saved changes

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

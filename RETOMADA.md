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

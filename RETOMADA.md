# MDMA 0.8.6-rc8 test handoff

Stable firmware stays at 0.8.5. Keep [RC7](downloads/v0.8.6-rc7/README.md) available for comparison. Do not promote this test until the owner confirms the physical FM-1 results.

## RC7 reports

The owner heard FIP briefly. Nightride failed near startup. Both photos show vector 1, RETI 00000470, RETS 020148E8, DEBUG 00080000, STACK 01C7BFFC and trace 0000046F, 020138A0, 02013898, 020138A0. The matching RC7 rebuild locates the timer interrupt at 0200046E. The application was painting a rectangle. Investigate the radio supply before changing the drawing code. Full Radio has a separate upstream stream issue.

## RC8 work

- [x] Check the FM-1 supply setup before either wireless mode starts. Test successful and failed readback.
- [ ] Recheck station endpoints, replace the unavailable preset and test browser audio through the firmware receiver.
- [ ] Add the MDMA GitHub link and contextual help for mouse, keyboard and touch.
- [ ] Test two quick GLO taps, single-tap navigation, held help, LED feedback and shared layer labels in both skins.
- [ ] Distinguish the shared Radio login from direct UDP input in the list, help, Reader and guide.
- [ ] Rebuild, verify the package, run host and emulator checks and publish pinned test links.
- [ ] On the FM-1, test cold start, local file, live stations, switching, playback with a groove, USB, LEDs and controls. Note any fault screen and version. Keep codes and network names private.

# FM-1 device checklist · 0.8.6-rc3

Start with the [candidate review](release-review.md). Also repeat the instrument checks below. Record device ID, firmware digest and any failure, with personal data removed.

The final firmware still needs a physical pass. [Software results](qualification.md) cover the emulator and host. Keep a [backup](backup.md) and test with a copy of a set.

- [ ] Confirm the [package checksum and device ID](install.md). Boot normally. Check both skins by holding REC in LIST.
- [ ] Play all six layers. Switch cities and scenes on the beat. Check ARP and the four manual scene keys.
- [ ] Hold GLO and release on each page. Tap GLO for settings. Confirm MAP can freeze visually while the sound moves.
- [ ] In LIST, MAP and MIXER try EDIT, FX, ENV and LFO, then hold EDIT while turning all four controls. Check the return to the previous mix.
- [ ] With drums off, generate and audition a rhythm in SEQ. Wait two bars, cancel and check silence. Repeat with external MIDI clock and Start.
- [ ] Record, cancel, keep and undo a take. Check the audio output and late block count during a full set.
- [ ] Test USB backup and restore on a spare project. Save all cities, wait for verification, then restart and compare the set.
- [ ] Verify safe boot and the [documented recovery paths](install.md#recovery) on a test unit.

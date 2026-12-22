# MDMA 1.2.1 · navigation fix

[Staged firmware](mdma-1.2.1.fwsc) · [SHA-256](SHA256SUMS) · [Back up your cities](../../docs/backup.md)

This test build leaves the 1.2.0 release intact. Start with low output volume.

- Walk through Vocal and Sample in SEQ. Turn SELECT to continue, press SEL to enter the step editor or capture, and press SEQ to return to LIST. Opening a session editor directly from LIST keeps the existing shortcuts.
- Use OCT−/OCT+ in EDIT and ROUTES to reach both session strips. In ROUTES, SELECT chooses LFO A–D. K1 through K4 adjust shape, phase, depth and rate.
- OCT− returns from System to Global. Advanced → Dynamics labels the shared effect DUCKING. Hold GLO for controls.

The STRIP_NAV emulator regression stops at Vocal on 1.2.0 and passes at 60 and 100 MHz on this image. It checks both LIST encoders after leaving SEQ, the eight EDIT and ROUTES labels and System navigation. Physical verification is pending.

# MDMA 0.8.1-rc1 · FM-1 startup preview

![Startup captured from FM-1 Emu](../../docs/screens/boot.gif)

The ink burst, MDMA lettering and FIRMWARE stamp play once at startup. The GIF loops for review. The firmware stays silent and opens the layer list after 1.2 seconds. Press a button, play a note or turn an encoder to start earlier. Holding HOME at power-on opens diagnostics directly.

[Download the test firmware](mdma-0.8.1-rc1.fwsc) · [SHA-256](../../firmware/candidate.sha256) · [Stable 0.8.0](https://github.com/mdmarinato/MDMA/releases/tag/v0.8.0)

[Back up your cities](../../docs/backup.md) before testing on hardware. Verify the test file against the candidate checksum. Check the first key press, text readability, automatic exit and HOME startup on the device.

The artwork is [generated at build time](../../firmware/tools/mdma_splash.cjs). The [player](../../firmware/src/mdma_splash.c) uses the existing 240 × 240 display buffer. The audio engine and city format are unchanged.

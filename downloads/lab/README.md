# MDMA 0.7.0 · Emulator build

Use [FM-1 Emu](https://joakimeriksson.github.io/fm1-emu/) at 100 MHz. Load the local [test image](mdma-0.7.0.fwsc), press Start and then PLAY. Tap EDIT followed by REC for Matrix. The updater identifier is `FM-1_63700001`. This build has no hardware sign-off. Keep it off physical instruments until installation and recovery have been checked.

Verify the package from this directory with `sha256sum -c ../../firmware/release.sha256`. Rebuild it from this commit with [make verify](../../docs/build.md). The [published 0.6.2 pre-release](../v0.6.2/README.md) has its own checksum and its original updater identifier.

[Controls and measurements](../../docs/lab.md) · [Hardware checklist](../../docs/roadmap.md) · [License](../../LICENSE)

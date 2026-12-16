# MDMA roadmap

[Documentation](README.md) · [Build and test](build.md)

| Next check | Evidence to record |
| --- | --- |
| Detect the FM-1 over USB | Record the host OS, product name and updater ID. |
| Install and upgrade | Test a first installation and an upgrade independently. Check city and POINT saves after restarting. |
| Validate recovery | Record the stock revision and verify rescue mode and return to stock V16 on a test device. |

[Installation and recovery](install.md) · [City backups](backup.md)

## Five proposals for review

1. **Mute groups.** Store a drum subset per scene and recall it on the next bar.
2. **Undo.** Keep one previous step, variation or chain in RAM so a performer can recover from a bad edit without stopping.
3. **Step capacity.** Prototype a versioned compact format and test migration from a full eight-city save.
4. **Clock diagnostics.** Measure incoming USB and TRS jitter, dropped pulses and transport recovery over a long set.
5. **Hardware listening tests.** Capture the analog output on the same FM-1 before and after each DSP change and compare level, noise and aliasing at matched gain.

These proposals are separate from the [0.6.0 candidate](release-0.6.0.md).

MDMA by [mdmarinato](https://github.com/mdmarinato)

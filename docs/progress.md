# MDMA development log

[Roadmap](roadmap.md) · [Build](build.md) · [Published 0.8.1](../downloads/v0.8.1/README.md)

Work on `feature/fm1-production-lab` starts at `8d36e8e`. The public release remains 0.8.1. Keep the development build separate until device validation.

## 1. Flash integrity and regression tests

Commit `eba49ee` aborts before erase on a failed read of either copy. The ownership check also requires the target sequence to match. The boot path no longer scans all ten slots twice to derive a global sequence. CRC32 uses a 64-byte nibble table. The host and firmware builds reject implicit function declarations.

The new [storage suite](../firmware/tests/test-storage.c) and the existing integration suite passed with ASan and UBSan. Five save kinds × three generation layouts covered 455 injected read failures, 15 interrupted erases, 285 save boundaries and 1,020 failed or partial page and commit writes. A synthetic 0.6.2 orphan record allowed export of the older set with writes blocked. An original affected device image remains unavailable. These are simulated faults.

## Resume

Next, build and test the performance and production controls. Continue with project migration, City Designer, export and the complete host and emulator matrix. Record results and limitations before considering a release. Physical testing belongs to the owner.

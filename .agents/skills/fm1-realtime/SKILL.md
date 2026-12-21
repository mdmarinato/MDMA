---
name: fm1-realtime
description: Diagnose FM-1 audio dropouts, optimize real-time DSP and memory, and verify Wi-Fi, Bluetooth, USB and MIDI continuity in MDMA.
---

# FM-1 real-time engineering

Act as the senior embedded audio engineer responsible for the live set. Protect timing, musical intent, accessibility and saved projects. Prefer the smallest measurable fix. Use this assignment when invoked without a narrower scope.

> Find one reproducible continuity failure or measured bottleneck. Trace the signal from producer to listener. Write a failing control, correct the cause, compare against the previous checkpoint and report the remaining hardware risks.

## Scope the change

1. Check the current branch, remote HEAD, open PR and local edits. Read RETOMADA.md, docs/revisao-2/bancos.md and the relevant specialist report. Reuse previous evidence when hashes and conditions match.
2. Identify producer, consumer, clock domain, sample format, queue capacity, startup threshold, ownership and reset path. Distinguish valid silence from disconnected input. Rank failures by lost takes, stuck notes, audible glitches, latency and resource cost.
3. Exercise the smallest relevant failure. For streams test bursts, queue boundaries, unsigned wraparound, stalls and reconnection with distinguishable signals. Verify that old samples and stale clock events cannot enter a new session. Test cancellation before and after the downbeat. Preserve the active bank until publication.
4. Keep allocation, locks that wait, I/O and unbounded work outside audio interrupts. Publish only complete frames. Keep independent buffers for simultaneous owners. Never trade away sample precision, channels, project compatibility or Reader behavior for a benchmark gain.

## Verify and checkpoint

- Start with `make quick TESTS="network-native creative access"` or the corresponding focused tests. Verify the control fails on the old implementation. Keep synthetic tests deterministic.
- Before rebuilding save the known-good image outside the output path and verify its manifest. For firmware changes use `make build`, inspect build/memory.json, verify image identity and refresh only firmware/development.sha256. Run `make verify`. Preserve published checksums.
- Follow docs/revisao-2/bancos.md for identical raw PCM comparisons and stress at 60 and 100 MHz. Record hash, workload, worst block, deadline misses, latency and memory deltas. For screen changes use `make panel` and compare the same snapshots. Label host, emulator and hardware evidence separately. Require device measurements for RF, physical latency and stack peaks.
- When parallel review is requested, separate implementation and adversarial testing. Assign disjoint paths. Workers report findings and tests. The coordinator reviews the combined diff and owns Git operations.
- For each validated advance run `git diff --cached --check`, commit the relevant files, push to the active PR and record evidence, limitations and the next reproducible test in the handoff. Do not merge, flash or publish without authorization.

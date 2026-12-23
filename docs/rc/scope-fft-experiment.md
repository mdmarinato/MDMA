# SCOPE FFT experiment — stage 5 (host only)

**Decision: investigate, do not integrate.** This does not enable a hardware
peripheral, change the scope, alter the synthesizer, or qualify a firmware.
Baseline MDMA main: `eb71b650ad5ac9f5efb8e811555faa2b0712302b` (1.2.5).
Baseline scope source SHA-256:
`3a6cc20f6721b88e5c8c6b844178053040c11196f93785e50feca6e6092cb1de`.
Recheck the source after earlier stages; if it changes, rerun rather than
assuming these measurements reproduce.

## Reproducible host reference

From the checkout root (POSIX host, C compiler and libm, no SDK needed):

```sh
cc -O2 -std=c11 -Wall -Wextra -Werror -Wno-unused-function firmware/tests/scope-fft-bench.c -lm -o /tmp/mdma-scope-bench
/tmp/mdma-scope-bench
cc -O1 -g -fsanitize=undefined -fno-sanitize-recover=all -std=c11 -Wall -Wextra -Werror -Wno-unused-function firmware/tests/scope-fft-bench.c -lm -o /tmp/mdma-scope-ubsan
/tmp/mdma-scope-ubsan
```

The harness includes the actual baseline implementation of scope_capture and
scope_band; only qa_clip16 is reproduced from mdma_qa.c. No production source
is edited. A software double-precision radix-2 FFT computes all 512 complex bins
on the same 512-sample mono frame with the exact signed integer triangular
window. The legacy scope obtains its twelve bars through quantized Goertzel
recurrences. Nominal FFT bins are 1,2,3,5,8,12,18,27,40,60,90,135; effective
Goertzel frequencies inferred from Q14 coefficients are approximately
0.9003,2.0132,2.9862,5.0135,8.0054,12.0057,17.9978,26.9974,39.9989,
60.0018,89.9996,134.9990. Integer rounding within the recurrence also changes
power near threshold boundaries. The FFT is unnormalized; power is squared
complex magnitude. No single-sided doubling is applied because the comparison
uses the original bin-power convention, not calibrated RMS or PSD.

Fixtures: 0 zero; 1 positive DC; 2 alternating positive/negative full scale
(Nyquist); 3 impulse at 255; 4 deterministic xorshift noise; 5 half-bin
sinusoid; 6 two-tone mixture; 7–18 centered tones for each nominal scope bin.
Capture is segmented at sample 135; a complete frame ignores later writes.
All 257 unique FFT bins, conjugate symmetry, DC/Nyquist imaginary parts,
and centered-tone maxima are checked. The direct DFT also computes the
effective fractional frequencies for comparison against the legacy Goertzel;
it is not timed. Absolute FFT-to-DFT error must remain below 1e-5 for
these fixtures. Scope bar differences are measured, not suppressed.

### Host results (one actual run)

Linux x86_64, Debian GCC 14.2.0, optimized build; UBSan completed successfully.
4883 FFT/DFT bin comparisons; maximum absolute complex error 8.47003658e-9.
33/228 bar outputs differed, maximum difference 16 of 54 possible height steps.
Even fractional-frequency DFT differed from the legacy recurrence by up to 8
steps. A mathematically correct integer-bin FFT is not a visually faithful
drop-in replacement.

| Host algorithm | Calls | Median (ns) | p99 (ns) | Max (ns) |
| --- | ---: | ---: | ---: | ---: |
| Goertzel (12 bands) | 1024 | 12499 | 92778 | 568024 |
| FFT double (all bins, 12 bars) | 1024 | 4396 | 33480 | 366234 |

Alternating algorithm order; frame generation/ISR capture excluded; both
window/copy and bar mapping included. One FFT twiddle setup: 18417 ns.
FFT host scratch 8192 B plus 4096 B twiddles, excluding capture frame/test
fixtures and timing arrays. These are actual host latencies (shared machine
scheduling can dominate tail), not performance or RAM predictions for AC791N.
The double implementation is a numerical oracle, not an MCU implementation.
Neither PCM equivalence of two firmware builds nor physical timing has been
tested: no firmware build, emulator, flash, or MMIO access was performed.

## Reference hardware API — gate remains closed

JieLi's [WL82 platform and acceleration documentation](https://doc.zh-jieli.com/SDKWiki/master/Jieli-Tech/fw-AC79_AIoT_SDK/6-chip-platform/6.1-wl82-platform.html)
identifies AC791N, hardware FFT v4 and a 512/1024-point real transform used via
`vc_hw_fft` in [jl_fft.c, SDK V1.2.0](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK/blob/release/AC79NN_SDK_V1.2.0/apps/common/jl_math/jl_fft.c).
The SDK source link is currently not retrievable via browsing. The published
family documentation does not prove the symbol is linked in MDMA's distinct
SDK pin `d179b4484759423312073f5fbb232501aa491047`, nor its ABI, flags,
clocking, alignment, scaling, DMA accessibility, mutex or actual board stepping.
Real-transform output of N+2 integer lanes is documented in the family
reference; confirm actual width, interleaving, endpoint packing and scaling
from the exact driver/header/library before any adapter. An assumed int32
512-lane input and 514-lane output would require 4104 B if separate, before
alignment and buffers; this is sizing arithmetic only, not verified hardware
scratch or a memory reservation. Do not write registers or call a guessed ABI.

## Next physical experiment (requires explicit bench access and authorization)

1. Record chip ID/revision, exact SDK/firmware SHAs, symbols/map, driver header,
   documented requirements and actual clock, safe scratch placement, ownership
   and timeout policy. Confirm recoverability, back up cities and keep volume
   low. No guessed addresses, no register pokes, no disabling watchdog.
2. Build a separate, non-default bench adapter against the verified SDK API.
   Use immutable completed mono frames and aligned guarded buffers per ABI;
   check canaries, aliasing policy and whether input is destroyed. Do not
   expose the audio callback, its DMA buffers, or synth state to the hardware.
   Initialize once (measure setup separately) and release per documentation.
   If ABI, peripheral locking, timeout or recovery are unknown, stop here.
3. Feed the same synthetic cases; additionally low-amplitude tones, phase
   sweeps, off-bin tones and randomized seed series, polarity, overflow edges,
   both DC signs and Nyquist. Verify real/imaginary lane ordering and signs,
   DC/Nyquist packing, expected symmetry, quantization and fixed/block-floating
   scale against the unnormalized software FFT. Check impulse and known
   sine/cosine amplitude to derive scale, validate on independent fixtures
   rather than adjusting per input. Record saturation and rounding, exact RAM
   scratch/stack watermark and guard outcomes. If these fail, do not time.
4. Measure separately cold setup, copy/window, engine launch/wait, conversion,
   bar extraction and complete path; include idle and simultaneous audio/LCD/
   USB/BT workloads only after standalone correctness is established. Alternate
   reference and candidate, at least 30 repetitions per workload, at least
   1024 completed frames per path; capture median/p99/max, not just means.
   Handle clock wrap, IRQ preemption, failures and timeout; use real target
   counter or calibrated logic analyzer timing with trace overhead measured.
5. Compare all 12 legacy heights. Current integer-bin substitution fails:
   require exact legacy output or separately approved visual tolerance and
   threshold/phase behavior; never quietly change the approved meter. Test
   synthetic and recorded completed scope frames. Check scope frame ownership,
   audio underruns/DMA lateness, clipped samples and PCM from baseline versus
   candidate under matching deterministic inputs; require byte-exact PCM,
   zero added late blocks, no guard/stack/heap regressions or reset, and no
   p99/max deadline regression. Repeat over 30 minutes and multiple units if
   available. No claim of physical compatibility until completed.
6. Only after all gates pass, discuss a separate opt-in shadow-mode feature
   and fallback to Goertzel. If savings are negligible including copies,
   RAM/latency tails get worse, or compatibility fails, leave legacy alone.
   The display-only scope is a safer experiment than audio DSP, not proof
   acceleration belongs in the musical engine.

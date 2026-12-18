# Software checks · MDMA 0.8.5

[Download](../downloads/v0.8.5/README.md) · [Reproduce the checks](build.md) · [Physical FM-1 checklist](hardware.md)

## Coverage

- All eight quick checks and the full host suite passed.
- The LCD suite exercised both skins, manual scenes, help, bank switching, recording, drum auditions and city changes.
- The offline renderer matched all 19 reference MGR6 mixes and event streams. Chromium and Firefox passed the editor suite with simulated SysEx, MIDI, six stems and mobile layout.
- Migration checks covered old saves, interrupted conversion, CRC recovery and restart after saving a project.
- Against RC4, playback and the six-layer recording matched sample for sample at 60 MHz. At 100 MHz the RMS differences were 0.0166 dB and 0.0553 dB respectively. Neither capture clipped.

The measurements below describe FM-1 Emu. The final package still needs a hardware pass.

## Audio timing

`mdma-0.8.5.fwsc` · SHA-256 `76cb48dddc4296ff47cb4bd5b001597fc3b3448a227853388fcec49a32d1cda1`

| Workload | 60 MHz peak | Margin | Blocks | 100 MHz peak | Margin | Blocks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Dry | 4,095.21 µs | 29.43% | 6,207 | 3,584.83 µs | 38.22% | 6,207 |
| EQ | 3,792.46 µs | 34.64% | 6,205 | 3,557.88 µs | 38.69% | 6,207 |
| Roll | 4,118.67 µs | 29.02% | 1,379 | 2,949.21 µs | 49.17% | 1,378 |
| Stress | 4,661.38 µs | 19.67% | 6,891 | 3,790.67 µs | 34.67% | 6,891 |
| Lab | 4,477.58 µs | 22.84% | 2,068 | 3,079.17 µs | 46.94% | 2,067 |
| Studio | 4,607.79 µs | 20.59% | 2,067 | 3,512.08 µs | 39.47% | 2,068 |
| City 16 | 4,618.96 µs | 20.40% | 5,512 | 3,313.67 µs | 42.89% | 5,513 |
| Live | 4,076.58 µs | 29.75% | 1,380 | 3,519.62 µs | 39.34% | 1,380 |

22 emulator jobs passed with zero late blocks in 63,420 timed blocks.
Minimum margin at 60 MHz was 19.67%.
Minimum margin at 100 MHz was 34.67%.

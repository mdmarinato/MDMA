# Roadmap

## Testing 0.8.6-rc5

1. Prioritize the two reported RC2 resets. Test MIDI Learn and the Wi-Fi keyboard while connected and playing a groove. Check both skins and note any red screen or audio gap. Repeat with Radio closed and streaming.
2. Verify each [native section](advanced.md#sections) on the device. Track missing functions separately from features awaiting physical tests. Recheck memory and audio deadlines under load.
3. Compare the new build with the RC1 feature list before release. Document any remaining gaps and obtain owner sign-off on the exact package.

## Accessibility before the next candidate

The [USB accessibility preview](accessibility.md) is separate from RC5. Test Reader speech, repeat, confirmation prompts and single-control updates with a screen reader user. Test Big Screen in both skins while playing and recording. Confirm that wireless credentials and codes stay private. Check audio timing and memory under load before including these changes in RC7. Wait for device feedback and owner approval before packaging.

## RC1 test plan

1. [Test the candidate](../downloads/v0.8.6-rc1/README.md) on a backed-up FM-1. Verify isolation, save recovery, navigation, recording, USB, Bluetooth, Wi-Fi and endurance in the [RC1 review](release-review.md#rc1-archive).
2. Resolve any reproducible failures in a separate candidate. Keep the raw link and checksum for each shared build fixed. Record hardware, negotiated codecs, test duration and unsupported cases.
3. Obtain owner sign-off before preparing an official package. Rebuild, verify and retest the exact release image. Keep 0.8.5 public while testing.

## After device qualification

- Improve independent Wi-Fi setup for blind players while keeping credentials and pairing codes off the shared display.
- Prototype rhythm transfer with preview, cancel and undo, followed by knob recording into step locks. Check space before modifying a pattern.
- Consider a read-only compatibility report before project restore and four favorite live controls. Measure audio headroom before adding voices.
- Keep any work on internet radio, sample transfer, module slots or bootloaders separate from the current project format.

[Current controls](controls.md) · [Advanced modes](advanced.md) · [FM-1 research](fm1-ecosystem.md) · [Release history](../CHANGELOG.md)

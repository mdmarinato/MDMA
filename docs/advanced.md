# Advanced modes · development log

[Draft PR #29](https://github.com/mdmarinato/MDMA/pull/29) · [Controls](controls.md) · [Hardware checks](hardware.md)

The public package remains **0.8.5**. The integration is for development. No device qualification, package publication or update to a connected FM-1 is implied.

## Scope and decisions

| Area | Evidence | Work remaining |
| --- | --- | --- |
| Instrument | Commit `0076d14` groups Global rows, adds Record Monitor and restores layer switching in Tuning, Mutes and Scope. The host suite, two-skin LCD tour and 22 timing cases passed on the panel-only build. | Repeat on the combined image. Check help, controls, scrolling and transitions. |
| Audio Router | [Pinned source](https://github.com/maxravedj/fm1-audio-router/tree/db71f370aa3b327e298b818855ba952dd3b9948f) compiled with its open toolchain. Its linked runtime uses 394,144 bytes. The instrument alone uses 219,436 bytes of static RAM. | Launch the linked SRAM code from Global, check audio, FX, pairing, MIDI and return to the instrument. |
| Wi-Fi | [FM-1 Radio](https://github.com/charlesvestal/fm1-radio/tree/494c2a655f4cf3bd5130886133b6ab67103c6bf9) documents a 576 KB application and an additional station cache. Its network browser uses the fm1-base station API. | Adapt network selection to the fm1-base WPA2 station. Check search, manual entry, connection, address and forgetting. Radio Garden, streaming and the station cache are outside this Wi-Fi task. |
| Integration | The runtimes cannot share 491,264 bytes of application SRAM simultaneously. Use an explicit mode change, exclusive audio ownership and a one-shot request. | Test the complete image, recovery and storage boundaries. Retain the current bootloader, update path and instrument default. |

## Acceptance on an FM-1

Back up the project first. Open Advanced from both skins. Confirm switching is blocked while recording or saving. Cancel once, then open each mode, return and verify the same saved song. Check a cold start, a reset during entry and OCT- recovery. Run the normal instrument checklist again. Never include Wi-Fi credentials, private network names, pairing data or flash dumps in issue reports.

Keep this log and the PR current. Obtain approval before freezing a version or publishing an image.

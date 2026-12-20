# Project status

## Resume

- Start with [retomada.md](../retomada.md). RC4 adds experimental in-session Wi-Fi scanning. RC2 preserves the separate wireless runtimes.
- Check calibration, scan, cancel and audio recovery on hardware before network association.

## Integration notes

- `0076d14` grouped Global settings and added independent record monitoring and layer navigation.
- `cf6f8a3` added two exclusive SRAM runtimes, a one-use mailbox, CRC checks, guarded storage and return to the instrument. The embedded melodies expand before playback.
- `502a500` split Advanced into Wireless, Audio Router and Tools. Each row has a purpose, a restart prompt and contextual help. Wi-Fi reports rejected storage and port errors.
- `5158e8e` added license notices and identified the matching editor. `da372f4` added power-loss retry for private Advanced records. An incomplete write used to preserve the last preset but leave the spare sector unwritable. The new marker records ownership before any payload. The final header still commits last. Foreign data and failed reads block writes.
- `b4a0a81` added the Advanced storage test to CI. [PR #30](https://github.com/mdmarinato/MDMA/pull/30) synchronized the checks, public release guides and original license notices. The 0.8.5 and 0.5.7 firmware downloads match their tags byte for byte.
- Source review and deferred experiments are in the [FM-1 ecosystem notes](fm1-ecosystem.md). The [Advanced guide](advanced.md) documents the USB routes, gesture changes and local audio transport.

## History

[Release history](../CHANGELOG.md) · [Earlier development log](https://github.com/mdmarinato/MDMA/blob/8922268593edfdded14e53a158e05bd47721f09b/docs/progress.md)

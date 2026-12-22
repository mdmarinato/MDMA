# Project status

[RETOMADA · fila atual, skills e próxima rodada](../RETOMADA.md) · `make resume`

## Resume

- PR 41 · [Native capture audit](revisao-2/auditoria-native.md) · 25415b9 · physical tests pending.

- [0.9.9 handoff](../RETOMADA.md) · [Creative Tools](creative-tools.md) · [Bluetooth OUT study](bluetooth-out.md) · [Radio](stations.md)
- Public test archive [MDMA 0.9.6](../downloads/v0.9.6/README.md). Follow the [branch workflow](../.github/CONTRIBUTING.md) and run `make quick` after changes.
- Review [software results](qualification.md) and [Advanced](advanced.md). Confirm all three skins, wireless playback, USB recording and accessibility on the [physical FM-1](hardware.md). Record the exact digest for each run.

## RC1 evidence

- Test package **0.8.6-rc1** at [da372f4](https://github.com/mdmarinato/MDMA/commit/da372f4451f1e553d934e78250d12660f542e406). [Draft PR #29](https://github.com/mdmarinato/MDMA/pull/29) keeps stable 0.8.5 unchanged.
- Start with the [RC1 release review](release-review.md#rc1-archive) and the [RC1 hardware checklist](https://github.com/mdmarinato/MDMA/blob/f4600c1ff6d4d15b9d20ac9c9f1c2f13e5738cf8/docs/hardware.md). Test only on a backed-up FM-1. No physical sign-off yet.
- Use [build and test](build.md) to reproduce the [software results](qualification.md). Record any device failures before choosing the next candidate or requesting release approval.

## RC1 integration notes

- `0076d14` grouped Global settings and added independent record monitoring and layer navigation.
- `cf6f8a3` added two exclusive SRAM runtimes, a one-use mailbox, CRC checks, guarded storage and return to the instrument. The embedded melodies expand before playback.
- `502a500` split Advanced into Wireless, Audio Router and Tools. Each row has a purpose, a restart prompt and contextual help. Wi-Fi reports rejected storage and port errors.
- `5158e8e` added license notices and identified the matching editor. `da372f4` added power-loss retry for private Advanced records. An incomplete write used to preserve the last preset but leave the spare sector unwritable. The new marker records ownership before any payload. The final header still commits last. Foreign data and failed reads block writes.
- `b4a0a81` added the Advanced storage test to CI. [PR #30](https://github.com/mdmarinato/MDMA/pull/30) synchronized the checks, public release guides and original license notices. The 0.8.5 and 0.5.7 firmware downloads match their tags byte for byte.
- Source review and deferred experiments are in the [FM-1 ecosystem notes](fm1-ecosystem.md). The [RC1 Advanced guide](advanced.md#rc1-archive) documents the USB routes, gesture changes and local audio transport.

## History

[Release history](../CHANGELOG.md) · [Earlier development log](https://github.com/mdmarinato/MDMA/blob/8922268593edfdded14e53a158e05bd47721f09b/docs/progress.md)

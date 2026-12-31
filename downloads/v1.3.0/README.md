# MDMA 1.3.0 · M-VAVE FM-1 stock firmware

**[Download mdma-1.3.0.fwsc](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/mdma-1.3.0.fwsc)** · [SHA-256](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/SHA256SUMS-STOCK.txt) · [Install and recover](../../docs/install.md) · [GitHub release](https://github.com/mdmarinato/MDMA/releases/tag/v1.3.0)

Use the full 612,252-byte file directly in the Firmware Hub. Verify the SHA-256 before connecting the instrument.

```text
a404cb7c10bce4fee64705c964ec359c70f1f539e923322436f546022974c141  mdma-1.3.0.fwsc
```

[All attachment hashes](SHA256SUMS-STOCK.txt) · [Firmware digest](../../firmware/release.sha256) · [Software checks and hardware limits](../../docs/qualification.md)

## Sources and licenses

[Corresponding source](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/MDMA-1.3.0-source.zip) · [Notices](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/MDMA-1.3.0-NOTICES.md) · [GPLv3](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/LICENSE.txt) · [Apache 2.0](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/Apache-2.0.txt)

The [source tag](https://github.com/mdmarinato/MDMA/tree/v1.3.0) stays at `1a60352fe5e93a1977623982e2b1263796ff4a1c`. The source ZIP includes pinned dependencies, original SDK inputs, licenses, build scripts and a reproducible local build. See [rebuild instructions](../../tools/stock-1.3.0/NOTICES.md#rebuild-and-install) and the [AC79 assessment](../../firmware/notices/ac79-distribution.md).

## Browser tools

Extract the [performance cockpit](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/MDMA-Performance-1.3.0.zip) for City Designer, Live Visual, projection, remote radio and capture. Follow the [local server instructions](../../docs/live.md#localhost-fallback). The ZIP preserves earlier manuals. Use the current installation guide above. Stock radio requires a paired browser. Native radio and experimental MIDI profiles are excluded.

## Optional incremental route

[HTML updater](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/mdma-1.3.0.html) · [Python updater](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/mdma-1.3.0.py) · [Original checksums](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/SHA256SUMS)

These preserved tools use the verified 1.2.9 base to reproduce the same file offline. The [original manifest](SHA256SUMS-RELEASE.txt) still covers the original five payloads. See [UPDATE.md in its source context](../../tools/update-1.3.0/README.md) and the [updater tests](../../tools/update-1.3.0/test.py). No physical device test is claimed.

# MDMA 1.3.0 · incremental update

The FM-1 stock application was staged with `python3 firmware/build.py build --stage-release 1.3.0` from [1a60352](https://github.com/mdmarinato/MDMA/tree/1a60352fe5e93a1977623982e2b1263796ff4a1c). It has 18 changed bytes relative to the original 612,252-byte 1.2.9 file. They cover the release identifier and checksums. Both tools are source under [GPL version 3](../../LICENSE). The update carries no SDK payload, loader, audio or other firmware image.

1. Keep an authorized, unmodified copy of `mdma-1.2.9.fwsc`. You only need the file. Do not downgrade the instrument.
2. Download the HTML file and open it locally. Select the previous file and save the verified output. Alternatively run `python3 mdma-1.3.0.py mdma-1.2.9.fwsc` with Python 3.8 or later. The Python tool refuses to overwrite an existing output.
3. Verify the output against the hashes below. Follow the [backup](../../docs/backup.md) and [installation and recovery](../../docs/install.md) instructions for FM-1. Use the newly generated file for this update. Keep the old file, matching editor and compatible backups for rollback. No physical device was used in the software checks.

| Local file | SHA-256 |
|---|---|
| mdma-1.2.9.fwsc | `fe5bd26058ab56d20993802d49152d4d7a090124a910f16f6cda59e982649b0d` |
| mdma-1.3.0.fwsc | `a404cb7c10bce4fee64705c964ec359c70f1f539e923322436f546022974c141` |

The distribution unit is an incremental update. The complete image is assembled only on your computer. The three AC79 files stay in the original package. Their [standalone redistribution review](../../firmware/notices/ac79-distribution.md) remains open. No redistribution grant for the original file is asserted here. The native-radio runtime and experimental MIDI profiles are excluded. Keep this guide and the license with the update tools.

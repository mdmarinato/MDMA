# Bluetooth OUT · 0.9.5 development

The FM-1 package still uses its Bluetooth receiver. **Output to headphones and speakers is experimental and offline only.** The [source adapter](../firmware/src/mdma_bluetooth_source.h) compiles as an isolated PI32v2 object. No device pairing, range, latency or sustained playback has been verified.

## Reproduce

From the repository root, point the test at the [pinned router checkout](https://github.com/maxravedj/fm1-audio-router/tree/db71f370aa3b327e298b818855ba952dd3b9948f). The script reads its tracked sources with `git archive`. It uses no network or Bluetooth hardware. Set `JIELI_TOOLCHAIN` to the [toolchain](build.md) root for the optional device compiler probe.

```sh
sh firmware/tests/bluetooth-out.sh /path/to/fm1-audio-router
JIELI_TOOLCHAIN=/path/to/toolchain sh firmware/tests/bluetooth-out.sh /path/to/fm1-audio-router
```

- The [audio queue](../firmware/src/mdma_bluetooth_out.h) accepts interleaved signed Q15 stereo after MASTER at 44.1 kHz. With one audio interrupt producer and one foreground consumer, the queue and scratch space cost 5,136 bytes. A full queue drops a whole render block. The encoder runs in the foreground.
- The [test](../firmware/tests/test-bluetooth-out.c) feeds real SBC and RTP/L2CAP code from the router. The connected state and packet queue are simulated. The decoder recovered all 180 SBC frames across 60 packets. Checks cover stereo isolation, clipping, wraparound, overload and disconnect.
- The optional object probe measured 48,070 bytes of text, 8,469 read-only, 27,138 BSS, 224 data and 10,880 pool before linker garbage collection. These numbers include shared radio initialization. They cannot be added directly to the [0.9.2 memory report](../downloads/v0.9.2/memory.json).

## Remaining integration

1. Resolve the role choice in [bt_own_audio.c](https://github.com/maxravedj/fm1-audio-router/blob/db71f370aa3b327e298b818855ba952dd3b9948f/src/device/bt_own_audio.c) and [bt_inq.c](https://github.com/maxravedj/fm1-audio-router/blob/db71f370aa3b327e298b818855ba952dd3b9948f/src/bt/br/bt_inq.c). The receiver and source use different link handlers and DMA table sizes, with common IRQ 40/41 vectors. Use a single controller owner. Stop and drain the old role before switching. Keep Wi-Fi exclusive.
2. The source media queue alone uses 13,368 bytes of BSS. Investigate a shared allocation with the receiver's 32,768-byte PCM ring after teardown. Keep bond data session-local. Verify the final linker map and worst-case stack before enabling a panel choice.
3. Connect the post-MASTER, pre-I2S tap and drain at least two 128-frame blocks per 256-frame render interval on average. Reset partial packets on disconnect. Measure underruns and audio deadlines with all layers and USB active.
4. Add a role choice to Advanced → BT in both skins. Use SELECT to browse, OCT+ to confirm and OCT- to cancel. Exercise connection loss, reconnect, audio fallback, Wi-Fi exclusion and return to receiver on a physical FM-1.

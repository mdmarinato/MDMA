# Bluetooth OUT · MDMA 0.9.6

The firmware includes experimental SBC output. Turn Wi-Fi off, open **Advanced → Bluetooth** and stop any active role with ENV. Turn SELECT to **Headphones**. Press OCT+ to scan, SELECT to choose a device, then OCT+ to connect. Keep MASTER low. Press ENV to end the session and allow the controller to finish disconnecting before switching modes. No device pairing, range, latency or sustained playback has been verified.

## Reproduce

From the repository root, point the test at the [pinned router checkout](https://github.com/maxravedj/fm1-audio-router/tree/db71f370aa3b327e298b818855ba952dd3b9948f). The script reads its tracked sources with `git archive`. It uses no network or Bluetooth hardware. Set `JIELI_TOOLCHAIN` to the [toolchain](build.md) root for the optional device compiler probe.

```sh
sh firmware/tests/bluetooth-out.sh /path/to/fm1-audio-router
JIELI_TOOLCHAIN=/path/to/toolchain sh firmware/tests/bluetooth-out.sh /path/to/fm1-audio-router
```

- The [audio queue](../firmware/src/mdma_bluetooth_out.h) accepts interleaved signed Q15 stereo after MASTER at 44.1 kHz. With one audio interrupt producer and one foreground consumer, the queue and scratch space cost 5,136 bytes. A full queue drops a whole render block. The encoder runs in the foreground.
- The [test](../firmware/tests/test-bluetooth-out.c) feeds real SBC and RTP/L2CAP code from the router. The connected state and packet queue are simulated. The decoder recovered all 180 SBC frames across 60 packets. Checks cover stereo isolation, clipping, wraparound, overload and disconnect.
- The optional object probe measured 48,070 bytes of text, 8,469 read-only, 27,138 BSS, 224 data and 10,880 pool before linker garbage collection. These numbers include shared radio initialization. They cannot be added directly to the [0.9.2 memory report](../downloads/v0.9.2/memory.json).

## Device checks

The transmitter uses the shared receiver memory only while it owns the radio. See the [role adapter](../firmware/src/mdma_bluetooth_source.h). Confirm scan, connection loss, reconnect, stop, the local audio path, Wi-Fi exclusion and recovery of the receiver. Measure the audio deadline with USB and all layers active. Record the headphones model and negotiated rate.

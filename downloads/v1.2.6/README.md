# MDMA 1.2.6 · MIDI recovery, backup feedback and companion tools

- USB MIDI: preserve transport substeps through session loss for an explicit Continue. Start and a change of clock source still reset; incoming clocks alone do not restart playback.
- FM Reader: CREATE and REPLACE CITY BACKUP state that Sample and Vocal are not saved. In Tempo, announce only the adjusted K1–K3 control and value; WHERE still reads the full panel.
- City Designer keeps the selected preset during redraw and does not switch to another MIDI route after disconnect.
- Live Visual ends the current take cleanly if MIDI disappears immediately after recording starts.
- Build evidence binds linked symbols and memory reports to the firmware digest. New host and emulator fixtures cover timing, encoder, city and storage contracts. The FFT experiment remains host-only; production retains Goertzel.

[Install and back up](https://github.com/mdmarinato/MDMA/blob/v1.2.6/docs/install.md) · [Software qualification and limits](https://github.com/mdmarinato/MDMA/blob/v1.2.6/docs/qualification.md) · [FM-1 checklist](https://github.com/mdmarinato/MDMA/blob/v1.2.6/docs/hardware.md) · [1.2.5 rollback package](https://github.com/mdmarinato/MDMA/releases/tag/v1.2.5)

Verify the download before use. Back up CITY data and record any Sample or Vocal material you need to preserve. Start with MASTER low.

```text
c96a164cd360eb19b53cb43998e5af27575e5e74f105bde906297d3773635051  mdma-1.2.6.fwsc
```

The reported physical FM-1 smoke test used 1.2.6-rc1, not this newly numbered package. Do not treat software results or that earlier smoke test as qualification of the final 1.2.6 image.

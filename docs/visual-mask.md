# Mask Visual — local performance lab

Open [Mask Visual](visual-mask.html) from the [performance cockpit](performance-cockpit.html). This experimental companion is separate from the LCD and event recorder [Live Visual](live.md), city editor [City Designer](backup.md) and the instrument's own [Radio controls](advanced.md#radio).

Serve the checkout's docs directory with `python3 -m http.server 8765 --bind 127.0.0.1` and open `http://127.0.0.1:8765/visual-mask.html` in a supported desktop browser.

1. Configure the FM-1 USB Audio record source as MIX, or select a trusted interface input; check audio levels externally. **Enable selected input** explicitly requests browser audio permission. It does not monitor or output sound. Input labels might only become visible after permission is granted; stop, select the desired input, then start again. **Silent synthetic demo** has no audio source or output.
2. Choose waveform or Prism bloom, plus a palette. **Open second view** copies the current frames into a separate window; its Full screen button provides a clean black backdrop. Keep the source tab visible; browsers may throttle a hidden source tab.
3. **Export transparent PNG** saves a single alpha canvas frame. **Record opaque WebM** composites against black and captures the canvas at a target 30 fps, with the selected audio track if available. No alpha claim is made for WebM. Browser support, permission and device routing are required. Use a short take and compare hits at the start and end in your editor; browser timestamps, USB and audio hardware may introduce delay.
4. Stop recording to prepare a local download, then stop input. Closing the page stops input and closes the projection. There is no network stream integration or data upload.

Physical FM-1 audio input, browser recording, second-window behavior, and measured audio/video sync require a real hardware/browser check. The rendering algorithm can be tested with a silent synthetic waveform; no station or external music is needed.

Run `node firmware/tests/test-visual-mask.cjs` from the repository root to exercise the renderer's geometry, palette/animation selection, synthetic waveform and private-Hub address validation. This test uses a tracing canvas context; it does not certify rendered pixels, WebM, alpha PNG, browser windows, or physical hardware.

# Radio stations · MDMA 1.3.0

Stock Radio still requires the paired browser. The FM-1 receives PCM from the Hub. Native playback remains experimental.

[Current release · MDMA 1.3.0](https://github.com/mdmarinato/MDMA/releases/tag/v1.3.0) · [Changes](../CHANGELOG.md) · [City Designer in the cockpit ZIP](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/MDMA-Performance-1.3.0.zip) · [Verification](qualification.md)

[Radio setup](advanced.md#radio) · [Hub](../firmware/hub/index.html) · [Offline test](../firmware/tests/browser-radio.py)

## Listening

Start with MASTER low. Open the Hub at the address on your FM-1, enter its six-digit code and press **Connect**. This gesture also asks the browser to enable audio. Keep the tab visible.

On the FM-1 Radio page, turn **SELECT** to Nightride, FIP, FIP Electro, FIP Jazz, FIP Groove, Chillsynth, RMF FM or Datawave. Press **OCT+** to start the station. You can also choose a station and press **Play** in the browser. If the browser blocks or suspends audio, press **Play** once in this tab to enable it. The browser downloads and decodes the stream and sends stereo PCM to the FM-1.

- **Save** remembers up to 16 station names and HTTPS addresses in this browser at the current FM-1 address. **Favorites** selects one. **Remove** clears its bookmark. If browser storage is blocked, favorites last until reload. Moving the FM-1 to another IP can show a different list.
- Station errors, unexpected ends and 15-second stalls trigger up to three retries after 1, 2 and 4 seconds. **Stop** or changing the source cancels pending attempts. Local files never retry. Losing the FM-1 session requires a new login.
- **ENV** on Radio closes the session. Treat the network as private. The page and PCM link use local HTTP.

## Tools in the Hub

For 1.3.0, [extract the cockpit](install.md#verify-city-designer) and open `docs/performance-cockpit.html` inside the extracted folder. Open the paired Hub in a separate tab for Radio.

The built-in Hub links to the standalone [City Designer](backup.html) and [Live Visual](live.html) from 1.2.8. Both match the standalone HTML files in the 1.3.0 ZIP byte for byte. See the [recorded digests](../downloads/v1.2.8/SHA256SUMS-ALL.txt). Open either tool in Chrome or Edge and connect the FM-1 via USB MIDI.

## Station links and checks

The Hub plays the configured HTTPS audio addresses. Use these provider pages as references. Pasting an HTML page into an audio URL field will not work.

- [Nightride](https://nightride.fm/?station=nightride) · [Chillsynth](https://nightride.fm/?station=chillsynth) · [Datawave](https://nightride.fm/?station=datawave). The audio server rejects HEAD requests with HTTP 405. Check the station directory and the server’s [Icecast status](https://stream.nightride.fm/status-json.xsl) for the matching MP3 paths. An idle, on-demand mount may have no media type until a listener connects.
- [FIP on Radio France](https://www.radiofrance.com/professionnels/regie-publicitaire/fip) gives station information if the Hub’s credit page returns HTTP 403. The [broadcaster](https://www.radiofrance.com/) still lists that credit URL. FIP, FIP Electro, FIP Jazz and FIP Groove use separate audio endpoints.
- [RMF FM](https://www.rmf.fm/) maintains the RMF stream.

Run `python3 tools/check-radio-links.py --live` from the repository root to check the eight presets. It reads provider pages and status metadata, and sends only HEAD requests to the five audio endpoints that support them. It does not fetch audio, connect to the FM-1 or verify playback. Run without `--live` for offline fixtures.

## Local audio

Open **LOCAL AUDIO FILE** in the paired Hub, choose a WAV on the computer or phone and press **Play**. Keep the tab visible and MASTER low. The browser sends audio over the local Wi-Fi network. To grab a short clip, select [Sample](creative-tools.md#sampler) on LIST and press REC while the file is playing. Capturing again replaces the shared clip. For offline multitrack export, use **Import WAV** in [City Designer](production.md).

## Appearance and background

The local Hub follows the instrument's skin and city color. For a custom background, choose a JPEG, PNG or WebP image of up to 12 MB. The browser prepares a 60 × 60 RGB332 preview. Apply it to LIST and MAP, or reset it to restore the built-in background. The image lives in RAM and stays out of the city backup. Stop audio before transferring the image.

## Standalone playback remains open

The presets point to HTTPS MP3 streams. A phone-free player needs verified HTTPS and MP3 decoding on the FM-1. The current [lwIP settings](../firmware/hub/lwipopts.h) select raw TCP with sockets and DNS disabled. The [network driver](../firmware/src/mdma_network_driver.c) admits local port 80 traffic for the Hub. Its transmitter needs a learned peer MAC address.

1. Keep the Hub's LAN filter. Add a separate outbound client with gateway routing, DNS and replies limited to its active connections. Support bounded redirects and validate TLS certificates and hostnames with a trusted clock.
2. Budget memory before enabling any preset. The [fm1-radio decoder](https://github.com/charlesvestal/fm1-radio/blob/494c2a655f4cf3bd5130886133b6ab67103c6bf9/app/radio.c) uses 20,480 bytes for network data plus 18,432 for PCM. The [0.9.2 build](../downloads/v0.9.2/memory.json) had 20,300 free pool bytes. Reuse mutually exclusive browser or Bluetooth buffers and remeasure with TLS and decoder workspace included. The reference [network layer](https://github.com/charlesvestal/fm1-radio/blob/494c2a655f4cf3bd5130886133b6ab67103c6bf9/app/net/radio_net.c) uses SDK sockets and skips certificate checks.
3. Feed decoded stereo into the existing 44.1 kHz path outside the audio interrupt. Verify all eight presets with the browser closed, then test cancellation, expired certificates, reconnect, active grooves and USB recording on hardware.

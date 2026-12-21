# Radio stations · 0.9.6

[Radio setup](advanced.md#radio) · [Hub](../firmware/hub/index.html) · [Offline test](../firmware/tests/browser-radio.py)

## Listening

Connect a browser on your trusted Wi-Fi and keep the tab open. Choose a station, then press **Play**. The FM-1 can request Nightride, FIP, FIP Electro, FIP Jazz, FIP Groove, Chillsynth, RMF FM or Datawave with **SELECT** and **OCT+**. The browser downloads and decodes the stream. It sends stereo PCM to the FM-1.

- **Save** remembers up to 16 station names and HTTPS addresses in this browser at the current FM-1 address. **Favorites** selects one. **Remove** clears its bookmark. If browser storage is blocked, favorites last until reload. Moving the FM-1 to another IP can show a different list.
- Station errors, unexpected ends and 15-second stalls trigger up to three retries after 1, 2 and 4 seconds. **Stop** or changing the source cancels pending attempts. Local files never retry. Losing the FM-1 session requires a new login.
- **ENV** on Radio closes the session. Treat the network as private. The page and PCM link use local HTTP.

## Appearance and background

The local Hub follows the instrument's skin and city color. For a custom background, choose a JPEG, PNG or WebP image of up to 12 MB. The browser prepares a 60 × 60 RGB332 preview. Apply it to LIST and MAP, or reset it to restore the built-in background. The image lives in RAM and stays out of the city backup. Stop audio before transferring the image.

## Standalone playback remains open

The presets point to HTTPS MP3 streams. A phone-free player needs verified HTTPS and MP3 decoding on the FM-1. The current [lwIP settings](../firmware/hub/lwipopts.h) select raw TCP with sockets and DNS disabled. The [network driver](../firmware/src/mdma_network_driver.c) admits local port 80 traffic for the Hub. Its transmitter needs a learned peer MAC address.

1. Keep the Hub's LAN filter. Add a separate outbound client with gateway routing, DNS and replies limited to its active connections. Support bounded redirects and validate TLS certificates and hostnames with a trusted clock.
2. Budget memory before enabling any preset. The [fm1-radio decoder](https://github.com/charlesvestal/fm1-radio/blob/494c2a655f4cf3bd5130886133b6ab67103c6bf9/app/radio.c) uses 20,480 bytes for network data plus 18,432 for PCM. The [0.9.2 build](../downloads/v0.9.2/memory.json) had 20,300 free pool bytes. Reuse mutually exclusive browser or Bluetooth buffers and remeasure with TLS and decoder workspace included. The reference [network layer](https://github.com/charlesvestal/fm1-radio/blob/494c2a655f4cf3bd5130886133b6ab67103c6bf9/app/net/radio_net.c) uses SDK sockets and skips certificate checks.
3. Feed decoded stereo into the existing 44.1 kHz path outside the audio interrupt. Verify all three sources with the browser closed, then test cancellation, expired certificates, reconnect, active grooves and USB recording on hardware.

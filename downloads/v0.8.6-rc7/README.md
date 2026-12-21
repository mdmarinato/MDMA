# MDMA 0.8.6-rc7 for FM-1

[Download test firmware](https://raw.githubusercontent.com/mdmarinato/MDMA/e36d8458db913be0c8a47d522f8800ce36c33a21/downloads/v0.8.6-rc7/mdma-0.8.6-rc7.fwsc) · [City Designer](https://raw.githubusercontent.com/mdmarinato/MDMA/e36d8458db913be0c8a47d522f8800ce36c33a21/docs/backup.html) · [SHA-256](SHA256SUMS) · [Memory](memory.json)

Use a [backup](../../docs/backup.md) and a spare project. Start with MASTER low. Follow [USB installation and recovery](../../docs/install.md). Stable firmware remains 0.8.5. The RC5 device crashed during Radio playback. RC7 needs a physical retest.

## Test in this order

1. With Bluetooth off, open **GLO → Advanced → Wi-Fi**. Join a private 2.4 GHz WPA2 network. Choose **Open Web Login** with **OCT+**. Type the address exactly as shown on your phone or computer and enter the code. The separate UDP input is for direct PCM senders.
2. Play a local audio file for two minutes. Then try Nightride or FIP. Keep the browser open. Use **OCT-** to leave playback running or **ENV** on the login or Radio screen to stop it. Close the session before saving. If a red screen appears, stop and photograph the diagnostic lines without credentials.
3. Test **ALGORITHM** in the Advanced list, EQ, Mixer and MIDI Learn. Test while stopped and playing. Check NEXT and the city change at the next bar. Check that SELECT still navigates.
4. Test [Reader and Big Screen](../../docs/accessibility.md) over USB. Check private pages, instrument playback and disconnects. Finally try [USB recording](../../docs/advanced.md) with monitoring off on the computer.

[Hardware checklist](../../docs/hardware.md) · [Software results](../../docs/qualification.md) · [Notices](../../firmware/notices/README.md)

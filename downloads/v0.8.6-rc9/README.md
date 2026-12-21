# MDMA 0.8.6-rc9 for FM-1

[Download test firmware](https://raw.githubusercontent.com/mdmarinato/MDMA/cb25b6dfe79904d721336359330327a1f8b79a7e/downloads/v0.8.6-rc9/mdma-0.8.6-rc9.fwsc) · [City Designer](https://raw.githubusercontent.com/mdmarinato/MDMA/cb25b6dfe79904d721336359330327a1f8b79a7e/docs/backup.html) · [SHA-256](SHA256SUMS) · [Memory](memory.json)

Use a [backup](../../docs/backup.md) and a spare project. Start with MASTER low. Follow [USB installation and recovery](../../docs/install.md). Stable firmware remains 0.8.5. The RC5 and RC7 Radio crashes still need a physical retest.

## Verify before installing

Save the firmware and checksum file. From the firmware folder, run `Get-FileHash .\mdma-0.8.6-rc9.fwsc` in PowerShell or `shasum -a 256 mdma-0.8.6-rc9.fwsc` on macOS or Linux. Compare the digest with the first field of SHA256SUMS. The RC9 image is 612,252 bytes and uses package ID `FM-1_63900001`. The stable package uses a different ID.

## What changed

The player keeps Nightride, FIP and FIP Electro. It drops the Full Radio preset and link. The splash credit and motto sit beside the logo. The receiver, wireless startup and project format are unchanged from RC8.

## Test in this order

1. Tap **GLO** twice quickly. Check that Advanced opens. A single tap opens Global and holding GLO shows Help. Check the button backlights and the brighter active buttons in both skins.
2. With Bluetooth off, join a private 2.4 GHz WPA2 network in **Wi-Fi**. RC9 sets and checks the stock V15 regulator levels before starting Wi-Fi or Bluetooth. Stop if **RADIO POWER CHECK FAILED** appears.
3. Choose **OPEN RADIO LOGIN** with **OCT+**. Enter the displayed address and code in a browser on the same network. **Radio** controls that same session. **UDP AUDIO FROM COMPUTER** is a separate input for programs such as FFmpeg.
4. Play a local WAV for two minutes. Repeat with FIP, Nightride and FIP Electro. Then try a groove and a city change. Keep the tab visible. Confirm the three presets match the FM-1 order. Search for a station twice. Each address should appear once, with numbered alternatives for shared names. Hover over, focus or tap **?** for help.
5. Press **OCT-** to leave the screen during playback. Use **ENV** on the login or Radio screen to stop and close it. Allow automatic saving to resume before switching off. If the device restarts or shows a red screen, stop and record the last action, elapsed time and diagnostic lines. Hide network names and codes.
6. Check the shared layer in Mixer, FX, EQ and Meters. Test ALGORITHM in Advanced and MIDI Learn, then try [Reader and Big Screen](../../docs/accessibility.md) over USB.

[Hardware checklist](../../docs/hardware.md) · [Software results](../../docs/qualification.md) · [Notices](../../firmware/notices/README.md)

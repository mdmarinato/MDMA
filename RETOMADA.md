# MDMA 0.8.6-rc2 handoff

[PR 29](https://github.com/mdmarinato/MDMA/pull/29) includes main through PR 31 and the [native test image](downloads/v0.8.6-rc2/README.md). Stable firmware remains 0.8.5. No release has been published for RC2.

Advanced now uses the instrument process, OCT navigation and both skins. Wi-Fi scanning and radio toggles avoid unnecessary flash writes. Bluetooth and Wi-Fi use the radio alternately. See [controls and remaining differences](docs/advanced.md) for the scope of the DSP and routing.

Rebuild with `python3 firmware/build.py build --candidate 0.8.6-rc2`. Compare the result with firmware/candidate.sha256. Run `make check` and `make quick`. The 14 local suites passed across separate runs. See [software results](docs/qualification.md) for the exact image and archived RC1 data.

Next, back up the FM-1 and follow the [hardware checklist](docs/hardware.md) at low volume. Validate radio startup during playback, USB duplex, MIDI, silent recording and project recovery. Obtain approval before release.

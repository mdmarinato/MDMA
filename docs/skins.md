# Prisma, Classic and Fractal

[MDMA 1.3.0](https://github.com/mdmarinato/MDMA/releases/tag/v1.3.0) · [Changes](../CHANGELOG.md) · [City Designer in the cockpit ZIP](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/MDMA-Performance-1.3.0.zip) · [Verification](qualification.md)

Change skins only in **GLO → Skin** with ALGORITHM (or OCT− / OCT+). Holding REC in LIST does not change the skin. The selection is shared by all cities and saves when idle. The three skins share one instrument, transport, signal path and project format. Hold GLO for the current controls.

| Prisma | Classic | Fractal |
| --- | --- | --- |
| ![Prisma](screens/v0.9.9/home.png) | ![Classic](screens/v0.9.9/classic-home.png) | ![Fractal](screens/v0.9.9/fractal-home.png) |
| Split prism, rounded rows and tinted meters | Compact type and outlined selection | Angular lettering, violet panels and a Sierpiński triangle |

Classic aligns the transport and steps with the tempo digits on rows 6–19. The common header shows a play or pause symbol, a four-beat strip with 16 steps, and the current tempo. SAFE, LOCK, WAIT, USB and TRS can replace the BPM label. The pending destination appears in the city column until the next bar.

## Display

Under **GLO → Display**, above Performance, turn SELECT to a row and ALGORITHM to change its value. OCT- and OCT+ also adjust the selected row. The local Radio Hub follows your current skin and city color.

![Display settings](screens/v0.9.9/fractal-display.png) ![Moving bitmap](screens/v0.9.9/saver.png)

| Setting | Default | Choices |
| --- | --- | --- |
| Screen Saver | On | On or Off |
| Idle Time | 5 minutes | 1, 3, 5, 10 or 15 minutes |
| Animation Speed | Normal | Slow, Normal or Fast |
| Colors | Random | Original artwork, City accent or Random on each bounce |
| Saver Style | Type | Original typography, Logo with the full splash artwork, or Custom with your photo |
| Wallpaper | Dark | Dark, Light inverse, or the Custom Hub photo on Home, FX and Stage |
| Silent Startup | Unchecked | Check to keep the animation silent |

The default startup speaks “MDMA. Make music, not projects.” Start with MASTER low. A control input skips the voice. The voice and [Vocal layer](creative-tools.md#vocal) run on the FM-1. Safe boot skips the intro and locks preference writes.

The saver graphic travels diagonally. Type keeps the original wordmark; Logo moves the splash graphic, and Custom puts the wordmark over your photo. Wallpaper Light inverts the Dark panel on Home, FX and Stage on every skin. The Hub has independent Wallpaper and Screensaver panels. Upload or clear either image separately. Both images last until restart. If a custom slot is empty, Wallpaper falls back to Dark and Screensaver falls back to Type. Playback can continue. A panel input wakes the display and performs its action. Recording, text entry, confirmation prompts, saving, protected wireless screens and connected accessibility clients keep the display awake.

Use **Start Saver → OCT+** to preview the logo even with automatic activation off. The moving bitmap reduces static exposure. The LCD backlight stays on behind black pixels.

To keep these options after power cycling, stop playback and USB monitoring, turn off Wi-Fi and Bluetooth, release the controls and wait for the save hint to clear. Changes are grouped after a one-second pause. A storage error restores the previous options. This record stays separate from city saves and exports.

## City colors

Choose **GLO → City Color**. DEFAULT follows each city. ALGORITHM selects a persistent override shared by all cities. The Hub follows the selected skin and accent.

| City | Accent | City | Accent |
| --- | --- | --- | --- |
| Búzios | Lemon | Ratanaba | Honey |
| Rio | Coral | Atlantis | Iris |
| Ibiza | Violet | Babilonia | Orchid |
| Pompeii | Apricot | Tartaria | Pearl |
| Agartha | Mauve | Zion | Amber |
| Sodoma | Peach | Gomorra | Rose |
| Canudos | Sand | Troia | Sun |
| Chornobil | Butter | Kosovo | Lilac |
| Pangeia | Cherry | Leopoldina | Plum |
| São Paulo | Silver | | |

## Side by side

See the [visual guide](screens.md) for native captures and archived layouts.

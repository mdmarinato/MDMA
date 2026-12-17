# Prisma and Classic

Hold **REC in LIST** for 600 ms or use **GLO → SKIN** to switch skins while playing. The FM-1 starts in Prisma. The single firmware image gives both skins the same menus, buttons, knobs, MIDI mapping and sound engine. Only the display changes. The switch leaves scenes, notes, mutes and saves alone. In MIXER, REC still opens encoder calibration.

Both skins start with a black background. Prisma uses the city color on filled selections and subtly tinted rows. Classic keeps neutral rows and a colored border. Text and shape identify the selected layer, ON, OFF and MUTE. Red is reserved for warnings in GLOBAL. Look for SAVE LOCKED, SAVE PAUSED, LOAD GUARD or MIDI WAIT beside the transport. If multiple conditions apply, save status takes priority.

## City colors

Choose **GLO → PALETTE**. PRESETS selects the city. Turn ALGORITHM to choose AUTO or a named color. AUTO follows the city even if its slot changes. A manual choice stays with that city's identity across both skins for this session. Power cycling restores Prisma and AUTO. Display preferences stay out of MGR6, POINT and JSON.

Each of the three factory cities and 16 generator recipes has an automatic accent. Up to five generated cities fit alongside the factory set. The host test measured a minimum contrast ratio of 6.10:1 across the text and background pairs it checks at RGB565 precision. Check the physical panel in daylight before a live set.

| Factory city | Color | Generated city | Color |
| --- | --- | --- | --- |
| Búzios | Mint | Ratanaba | Honey |
| Rio | Guava | Atlantis | Lagoon |
| Ibiza | Lilac | Babilonia | Orchid |

| Generated city | Color | Generated city | Color |
| --- | --- | --- | --- |
| Pompeii | Apricot | Tartaria | Ice |
| Agartha | Jade | Zion | Lime |
| Sodoma | Peach | Gomorra | Rose |
| Canudos | Sand | Troia | Sun |
| Chornobil | Acid | Kosovo | Blue |
| Pangeia | Seafoam | Leopoldina | Iris |
| São Paulo | Silver | | |

## Side by side

These are native 240 × 240 captures from the FM-1 emulator running MDMA 0.8.0-rc2. The playheads move independently between captures.

| Prisma | Classic |
| --- | --- |
| ![Prisma list with drums selected](screens/prisma-list.png) | ![Classic list with drums selected](screens/classic-list.png) |
| ![Prisma steps with four muted rows](screens/prisma-drums.png) | ![Classic steps with four muted rows](screens/classic-drums.png) |
| ![Prisma performance page](screens/prisma-performance.png) | ![Classic performance page](screens/classic-performance.png) |

Prisma uses a hand-drawn seven-column display alphabet, graphite rows tinted by city and rounded step markers. Classic keeps its rectangular steps and the original compact text. An X marks each muted lane in either view. Outlined hits show the steps that will return when the mute is lifted.

| MIXER | EDIT | GLOBAL |
| --- | --- | --- |
| ![Mixer strips and active bank](screens/prisma-mixer.png) | ![Four labeled knob rows](screens/prisma-edit.png) | ![Global settings](screens/prisma-global.png) |

LIST highlights the manual selection immediately and shows V1–V8 alongside each layer state. A running chain highlights the playing scene and outlines the next one. The triangle beside BPM marks a running transport. A small arrow shows the next change. MIXER shows the volume below each meter and an exclamation mark when the measured layer reaches full scale. In EDIT, a turn shows the previous and current value on a 0–127 scale. SAVE identifies the scope before confirmation and reports the verification result.

[All screens and shortcuts](screens.md) · [Controls](controls.md) · [Published 0.7.7](../downloads/v0.7.7/README.md) · [Documentation](README.md)

MDMA by [mdmarinato](https://github.com/mdmarinato)

# Prisma and Classic

Hold **REC in LIST** for 600 ms or use **GLO → SKIN** to switch skins while playing. The FM-1 starts in Prisma. The single firmware image gives both skins the same menus, buttons, knobs, MIDI mapping and sound engine. Only the display changes. The switch leaves scenes, notes, mutes and saves alone. In MIXER, REC opens mix A/B. In the development build, press SEL in MIXER to open the menu. Turn SELECT to Encoder Test and press OCT+ to start calibration. OCT- backs out of the menu.

Prisma highlights the selection with a tinted row. Classic uses a border and a solid marker. Both keep the same title size, help controls and footer positions. **NEXT** replaces the current city while a change waits for the next bar. **SAFE**, **LOCK**, **WAIT**, **USB** and **TRS** share the tempo label position. Check SAVE for write protection and autosave details.

## City colors

Choose **GLO → CITY COLOR**. PRESETS selects the city. Turn ALGORITHM to choose DEFAULT or a named color. DEFAULT follows the city even if its slot changes. A manual choice stays with that city's identity across both skins for this session. Power cycling restores Prisma and DEFAULT. Display preferences stay out of MGR6, MGR7, CITY BACKUP and JSON.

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

These are native 240 × 240 captures from FM-1 Emu. The playheads move independently between captures.

| Prisma | Classic |
| --- | --- |
| ![Prisma list with drums selected](screens/prisma-list.png) | ![Classic list with drums selected](screens/classic-list.png) |
| ![Prisma steps with four muted rows](screens/prisma-drums.png) | ![Classic steps with four muted rows](screens/classic-drums.png) |
| ![Prisma performance page](screens/prisma-performance.png) | ![Classic performance page](screens/classic-performance.png) |

Prisma uses a hand-drawn seven-column display alphabet, graphite rows tinted by city and rounded step markers. Classic keeps its rectangular steps and the original compact text. An X marks each muted lane in either view. Outlined hits show the steps that will return when the mute is lifted.

| MIXER | EDIT | GLOBAL |
| --- | --- | --- |
| ![Mixer strips and active bank](screens/prisma-mixer.png) | ![Four labeled knob rows](screens/prisma-edit.png) | ![Global settings](screens/prisma-global.png) |

LIST shows the active scene in the header. Prisma uses dots for variations and bars on the four knob cards. Classic shows V1–V8, key numbers and exact values. The triangle beside BPM marks playback. MIXER shows an exclamation mark when a layer reaches full scale. EDIT retains detailed values. SAVE shows the scope and verification result.

[All screens and shortcuts](screens.md) · [Controls](controls.md) · [Download 0.8.5](../downloads/v0.8.5/README.md) · [Documentation](README.md)

MDMA by [mdmarinato](https://github.com/mdmarinato)

# Live performance on the FM-1

[Controls](controls.md) · [Skins](skins.md) · [City Designer](backup.md)

## Play a transition · 0.8.5-rc3

1. Start PLAY. Count four beats. Hold EDIT and turn knob 1 to the left to soften the mix.
2. Turn knob 2 up on the last beat. Release EDIT on beat one. The mix comes back and the echo decays. Try knob 3 for space or knob 4 for drive. The four knobs affect all sounding layers. [Both skins](screens.md#development-controls--085-rc3)
3. In SEQ hold SEQ and tap OCT−. Choose a new variation. Hold SEQ and tap OCT+ to paste. Try REC to undo, then SEL to redo. [What gets copied](production.md#move-a-pattern)

## Choose any combination of drums

Start DRUMS in LIST with black key 5. Tap **SEQ** and select **DRUMS** with knob 4. Count the black keys from the left.

| Black key | 5 | 6 | 7 | 8 | 9 | 10 | 11 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Tap | Kick | Hat | Open | Clap | Perc | Noise | Mute or restore all |

- Tap a lane to mute or unmute it. The LED is lit for an audible lane. An X marks a mute.
- Hold **LFO**, tap one lane, then release LFO to keep only that lane. Tap any other lanes to add them. For example, solo CLAP and add PERC and NOISE.
- Key 11 mutes the whole kit when all lanes are audible. If any lane is muted, it restores all six. The DRUMS layer has its own on/off switch in LIST.
- Mutes apply to fills, delayed hits, repeats and manual hits. The extra shaker follows HAT. Reverb and delay already in the returns can decay after a mute.
- Mutes follow you across pages and cities. With [mute groups](lab.md#live-edits), an assigned mute group recalls the scene mask at the bar boundary. They leave every step in place.

## Edit a drum step

SELECT picks the lane. The 16 white keys toggle hits. The footer lists the four active parameters. Press ENVELOPE to cycle through the following banks. Hold a white key for 275 ms, then turn a knob.

| Bank | Knob 1 | Knob 2 | Knob 3 | Knob 4 |
| --- | --- | --- | --- | --- |
| Dynamics | Velocity | Timing | Attack | Release |
| Rules | Hit probability, 0–100% | Every 1–4 bars | 1–4 strikes | Tone |
| Step effects | Filter | Resonance | Reverb | Delay |

Dynamics and rules enable the hit when you edit it. Rules belong to a lane, step and variation across all four scenes. The probability decision applies to the entire roll. Step effects offset the drum bus for one step of the current scene and variation. The mixer returns to its previous values on the next step. Hold a step and press REC to clear just the selected bank. Negative timing uses internal clock lookahead within a bar.

## Edit a melody

In SEQ, release all steps and use OCT−/+, or turn knob 4, to choose BASS, PLUCK, LEAD or SPARKS. Tap a white key to cycle through a note, REST, TIE and AUTO. A dash marks an AUTO step that follows the built-in phrase. Hold the step to see its full value. Hold the key and use knob 1 for MIDI pitch 24–96, knob 2 for mode, knob 3 for octave or knob 4 for AUTO. TIE skips retriggering. Percussive sounds still decay. AMB remains a playable drone.

Step memory holds **16 shared records** in MGR6 or **64** in [MGR7](production.md#step-memory-and-migration). A group of four adjacent melodic steps costs one record. Each edited drum shape, rule or bus lock costs one record. A full set of 64 edited melodic steps uses all 16 records. Returning all values in a record to neutral frees it. Back up before upgrading. Older firmware can reject saves with the new step types.

## ARP and performance controls

1. Tap **ARP**. It opens enabled. Choose a layer with **OCTAVE −/+**. PRESETS changes the city. READY means the arpeggiator is enabled. MIDI WAIT means the external clock is stopped.
2. Hold a chord on the white keys, even with all six layers off. While PLAYING, colored bars mark held keys and a white bar marks the sounding step. Release the keys to stop. With an external clock, start the MIDI transport on the source.
3. Turn knob 1 for note order, knob 2 for speed, knob 3 for octaves and knob 4 for note length. Percussive sounds still decay naturally.
4. Tap the last black key for DIRECT play. Tap it again to resume arpeggiation. Press **ARP** to exit.

Hold **EDIT** for the [current controls](screens.md#arpeggiator). The full shortcut list follows. Black keys count from the left.

| Gesture on the ARP page | Action |
| --- | --- |
| Black keys 1–4 | Append INTRO, GROOVE, TENSION or PEAK to a stopped chain. Up to eight bars fit. |
| Black keys 9 and 10 | Key 9 clears the chain. Key 10 starts or stops it. Each entry lasts one bar. Select a scene outside ARP to stop chaining. |
| Black keys 5 and 6 | Store the current mixer in A or B. |
| Black keys 7 and 8 | Recall A or B, including layers, drum mutes, mix, FX and EQ. |
| ALGORITHM and REC | Set a fill length of 1–16 steps and queue or cancel a fill. Enable DRUMS first. |
| SELECT and SEL | Choose a MIDI target and arm learning. Move one controller. Press ENV to clear the selected assignment. |

**DRUM FILL 2 STEPS** means a short drum variation on steps 15 and 16 of the next bar. Set the length with ALGORITHM. The fill waits for REC before it is queued.

**NO MIDI KNOB** in RC2 (**NO MIDI ASSIGNMENT** in 0.8.2) means the selected parameter has no custom controller. For example, turn SELECT to VOLUME, press SEL and move an external MIDI knob. The MIDI channel selects the layer. Press SEL again to cancel learning or ENV to clear the mapping. Press LFO to undo the last chain edit.

ARP settings, the chain, fill length, learned CCs and A/B snapshots last for the session. Recalling a snapshot changes actual mixer values, which can be saved. Use CITY BACKUP for a separate copy of one city.

## MIDI

MIDI Continue preserves the position and starts a new tempo measurement so the pause does not affect BPM. Start resets the position.

Channels 1–6 control DRUMS, BASS, PLUCK, LEAD, AMB and SPARKS in that order. The same mapping applies to USB and TRS. Explicit melodic steps and ARP send notes on the matching channel.

| Parameter | VOL | PAN | FLT | RES | REV | DLY | PHS | SAT |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Default CC | 7 | 10 | 74 | 71 | 91 | 94 | 93 | 95 |

A learned CC from 0–119 takes precedence over the default on all six channels. Each target accepts one learned CC. Reassigning the same number moves it to the new target.

MDMA by [mdmarinato](https://github.com/mdmarinato)

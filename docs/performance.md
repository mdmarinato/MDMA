# Live performance on the FM-1

[MDMA 1.3.0](https://github.com/mdmarinato/MDMA/releases/tag/v1.3.0) · [Changes](../CHANGELOG.md) · [City Designer in the cockpit ZIP](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/MDMA-Performance-1.3.0.zip) · [Verification](qualification.md)

[Controls](controls.md) · [Skins](skins.md) · [City Designer](backup.md)

## Play a transition

1. Start PLAY. Count four beats. Hold FX and turn knob 1 to the left to soften the mix.
2. Turn knob 2 up on the last beat. Release FX on beat one. The mix comes back and the echo decays. Try knob 3 for space or knob 4 for drive. The four knobs affect all eight layers, including Sample and Vocal. [Both skins](screens.md#playing-live)
3. In SEQ hold SEQ and tap OCT-. Choose a new variation. Hold SEQ and tap OCT+ to paste. Try REC to undo, then SEL to redo. [What gets copied](production.md#move-a-pattern)

## Choose any combination of drums

Start DRUMS in LIST with black key 5. Tap **SEQ** and select **DRUMS** with knob 4. Count the black keys from the left.

| Black key | 5 | 6 | 7 | 8 | 9 | 10 | 11 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Tap | Kick | Hat | Open | Clap | Perc | Noise | Mute or restore all |

- Tap a lane to mute or unmute it. The LED is lit for an audible lane. An X marks a mute.
- Hold **LFO**, tap one lane, then release LFO to keep only that lane. Tap any other lanes to add them. For example, solo CLAP and add PERC and NOISE.
- Key 11 mutes or recalls the mix, including Vocal and Sample, without changing the six drum mutes. The DRUMS layer has its own on/off switch in LIST.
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

In SEQ, release all steps and use OCT- and OCT+, or turn knob 4, to choose BASS, PLUCK, LEAD or SPARKS. Tap a white key to cycle through a note, REST, TIE and AUTO. A dash marks an AUTO step that follows the built-in phrase. Hold the step to see its full value. Hold the key and use knob 1 for MIDI pitch 24–96, knob 2 for mode, knob 3 for octave or knob 4 for AUTO. TIE skips retriggering. Percussive sounds still decay. AMB remains a playable drone.

Step memory holds **16 shared records** in MGR6 or **64** in [MGR7](production.md#step-memory-and-migration). A group of four adjacent melodic steps costs one record. Each edited drum shape, rule or bus lock costs one record. A full set of 64 edited melodic steps uses all 16 records. Returning all values in a record to neutral frees it. Back up before upgrading. Older firmware can reject saves with the new step types.

## ARP and performance controls

1. Tap **ARP**. It opens enabled. Choose a layer with **OCT- and OCT+**. PRESETS changes the city. READY means the arpeggiator is enabled. MIDI WAIT means the external clock is stopped.
2. Hold a chord on the white keys, even with all six layers off. While PLAYING, colored bars mark held keys and a white bar marks the sounding step. Release the keys to stop. With an external clock, start the MIDI transport on the source.
3. Turn knob 1 for note order, knob 2 for speed, knob 3 for octaves and knob 4 for note length. Percussive sounds still decay naturally.
4. Tap the last black key for DIRECT play. Tap it again to resume arpeggiation. Press **ARP** to exit.

Hold **GLO** for the [current controls](screens.md#arpeggiator). The full shortcut list follows. Black keys count from the left.

| Gesture on the ARP page | Action |
| --- | --- |
| Black keys 1–4 | Choose Intro, Groove, Tension or Peak by hand. The last choice plays from the next bar. |
| Black keys 5–10 | Toggle individual layers without moving the keyboard to another instrument. |
| Last black key or SEL | Switch between ARP and Direct. |
| SELECT or OCT- and OCT+ | Choose the instrument. |
| ALGORITHM and REC | Set a fill length of 1–16 steps and queue or cancel a fill. Enable DRUMS first. |

**DRUM FILL 2 STEPS** means a short drum variation on steps 15 and 16 of the next bar. Set the length with ALGORITHM. The fill waits for REC before it is queued.

**Mix A/B.** Press REC in MIXER. Turn SELECT to choose Store or Recall for A or B. In 0.9.6, OCT+ confirms and OCT- returns. In 0.8.5 and RC1, SEL confirms. A snapshot includes layers, drum mutes, mix, FX and EQ. Recalling changes the actual mixer values, which you can save. Snapshots, ARP settings, fill length and MIDI assignments last for the session.

## MIDI

**Learn a controller.** In 0.9.6, open GLO → MIDI LEARN with OCT+. Turn SELECT to a target, press OCT+ and move one controller. OCT- cancels learning or goes back. For 0.8.5 and RC1, use SEL to open, arm or cancel. ENV clears the selected mapping. FREE means there is no assignment. Leaving this page disarms learning.

MIDI Continue preserves the position and starts a new tempo measurement so the pause does not affect BPM. Start resets the position.

Channels 1–6 control DRUMS, BASS, PLUCK, LEAD, AMB and SPARKS in that order. The same mapping applies to USB and TRS. Explicit melodic steps and ARP send notes on the matching channel.

| Parameter | VOL | PAN | FLT | RES | REV | DLY | PHS | SAT |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Default CC | 7 | 10 | 74 | 71 | 91 | 94 | 93 | 95 |

A learned CC from 0–119 takes precedence over the default on all six channels. Each target accepts one learned CC. Reassigning the same number moves it to the new target.

MDMA by [mdmarinato](https://github.com/mdmarinato)

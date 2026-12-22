// SPDX-License-Identifier: GPL-3.0-only
// Host experiment only. Inputs are snapshots after rate conversion, before gain.
#pragma once
#include <stdbool.h>
#include <stdint.h>

enum source { SYNTH, BT, USB_IN, SOURCES };
enum { UNITY = 4096, FADE = 64 };
typedef struct { int16_t ch[2]; } Stereo;
typedef struct { Stereo pcm; uint32_t epoch; bool valid; } Input;
typedef struct { enum source source; uint32_t epoch; bool armed; } Tap;
typedef struct { Tap b; Stereo last; unsigned remaining; } Deck;
typedef struct { Stereo host, phones; } Mix;

// A drop or changed epoch latches the tap off until explicitly rearmed.
// Digital silence is valid. The producer retains sole ownership of its FIFO.
static bool read_tap(Tap *tap, const Input in[SOURCES], Stereo *out)
{
    *out = (Stereo){0};
    if (!tap->armed || (unsigned)tap->source >= SOURCES ||
        !in[tap->source].valid || in[tap->source].epoch != tap->epoch) {
        tap->armed = false;
        return false;
    }
    *out = in[tap->source].pcm;
    return true;
}

static int16_t limit(int value)
{
    return value > 32767 ? 32767 : value < -32767 ? -32767 : value;
}

// Active DECK only. B is Bluetooth. USB playback never enters the host send.
// Gains are unsigned Q12. Keep both local contributions wide until the fade.
static Mix deck_frame(Deck *deck, const Input in[SOURCES], Stereo sample,
                      unsigned x, unsigned monitor)
{
    if (x > UNITY) x = UNITY;
    if (monitor > UNITY) monitor = UNITY;
    Stereo b;
    if (deck->b.source == BT && read_tap(&deck->b, in, &b)) {
        deck->last = b;
        deck->remaining = FADE;
    } else if (deck->remaining) {
        --deck->remaining;
    }
    Mix out;
    for (int c = 0; c < 2; ++c) {
        int local = sample.ch[c] + (in[SYNTH].valid ? in[SYNTH].pcm.ch[c] : 0);
        int external = deck->last.ch[c] * (int)deck->remaining / FADE;
        int usb = in[USB_IN].valid ? in[USB_IN].pcm.ch[c] : 0;
        out.host.ch[c] = limit((local * (UNITY - (int)x) + external * (int)x) / UNITY);
        out.phones.ch[c] = limit(out.host.ch[c] + usb * (int)monitor / UNITY);
    }
    return out;
}

// Continuous controls for the host experiment. A full throw takes 64 frames
// (~1.45 ms at 44.1 kHz). Reversals start from the current gain.
typedef struct {
    Deck deck;
    unsigned x, monitor, wet;
} DeckControls;

static unsigned slew(unsigned current, unsigned target)
{
    const unsigned step = UNITY / FADE;
    if (target > UNITY) target = UNITY;
    if (current + step < target) return current + step;
    if (target + step < current) return current - step;
    return target;
}

static Stereo blend(Stereo dry, Stereo active, unsigned wet)
{
    for (int c = 0; c < 2; ++c)
        dry.ch[c] = (dry.ch[c] * (UNITY - (int)wet) + active.ch[c] * (int)wet) / UNITY;
    return dry;
}

// dry contains the original host send and monitor from this same frame.
// Freeze faders during HOME so only the return to the original mix moves.
static Mix deck_process(DeckControls *ctl, const Input in[SOURCES], Stereo sample,
                        Mix dry, bool enabled, unsigned x, unsigned monitor)
{
    if (!ctl->wet && !enabled) return dry;
    if (!ctl->wet) {
        // Enter at the requested balance. Sweeping through A on entry
        // would leak a muted deck even when both endpoints are silent.
        ctl->x = x > UNITY ? UNITY : x;
        ctl->monitor = monitor > UNITY ? UNITY : monitor;
    } else if (enabled) {
        ctl->x = slew(ctl->x, x);
        ctl->monitor = slew(ctl->monitor, monitor);
    }
    ctl->wet = slew(ctl->wet, enabled ? UNITY : 0);
    if (!ctl->wet) {
        *ctl = (DeckControls){0}; // Require fresh B selection after bypass.
        return dry;
    }
    Mix active = deck_frame(&ctl->deck, in, sample, ctl->x, ctl->monitor);
    return (Mix){blend(dry.host, active.host, ctl->wet),
                 blend(dry.phones, active.phones, ctl->wet)};
}

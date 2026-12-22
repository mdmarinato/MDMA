// SPDX-License-Identifier: GPL-3.0-only
// Host-only INPUT experiment. A single audio owner consumes immutable snapshots
// at the mixer rate. Each raw stereo bank fits the existing 20,480-byte budget.
// This short PCM proof does not model the device's compressed bar codec.
#pragma once
#include "deck.h"

enum { INPUT_FRAMES = 20480 / sizeof(Stereo) };
typedef struct {
    Stereo banks[2][INPUT_FRAMES];
    Tap tap;
    unsigned active, length, cursor, written, target;
} InputLoop;

static bool input_arm(InputLoop *loop, enum source source, const Input in[SOURCES],
                      unsigned length)
{
    if (loop->tap.armed || (source != BT && source != USB_IN) ||
        !length || length > INPUT_FRAMES || !in[source].valid)
        return false;
    loop->tap = (Tap){source, in[source].epoch, true};
    loop->target = length;
    loop->written = 0;
    return true;
}

static void input_cancel(InputLoop *loop)
{
    loop->tap.armed = false;
    loop->written = 0;
}

// Returns true only on the frame publishing a complete replacement.
static bool input_record(InputLoop *loop, const Input in[SOURCES])
{
    if (!loop->tap.armed) return false;
    Stereo frame;
    if (!read_tap(&loop->tap, in, &frame)) {
        input_cancel(loop);
        return false;
    }
    loop->banks[loop->active ^ 1][loop->written++] = frame;
    if (loop->written < loop->target) return false;
    loop->active ^= 1;
    loop->length = loop->target;
    loop->cursor = 0;
    loop->tap.armed = false;
    return true;
}

static Stereo input_replay(InputLoop *loop)
{
    if (!loop->length) return (Stereo){0};
    Stereo frame = loop->banks[loop->active][loop->cursor++];
    if (loop->cursor == loop->length) loop->cursor = 0;
    return frame;
}

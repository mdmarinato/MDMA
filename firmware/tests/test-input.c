// SPDX-License-Identifier: GPL-3.0-only
#include <assert.h>
#include <stdio.h>
#include "input.h"

static Stereo signal_at(enum source source, unsigned i)
{
    if (!i) return (Stereo){0};
    if (i == 1) return (Stereo){{INT16_MIN, INT16_MAX}};
    int v = source == BT ? (int)i : -(int)i;
    return (Stereo){{v, 29000 - v / 2}};
}

static void check_frame(Stereo frame, Stereo expected)
{
    for (int c = 0; c < 2; ++c) assert(frame.ch[c] == expected.ch[c]);
}

static void exercise(enum source source)
{
    InputLoop loop = {0};
    Input in[SOURCES] = {
        [SYNTH] = {{{12345, -4567}}, 1, true},
        [BT] = {{{-20000, 12000}}, UINT32_MAX, true},
        [USB_IN] = {{{15000, -22000}}, UINT32_MAX, true}
    };
    DeckControls deck = {.deck.b = {BT, UINT32_MAX, true}};
    assert(!input_arm(&loop, SYNTH, in, 1));
    assert(!input_arm(&loop, source, in, 0));
    assert(!input_arm(&loop, source, in, INPUT_FRAMES + 1));
    assert(input_arm(&loop, source, in, INPUT_FRAMES));
    assert(!input_arm(&loop, source, in, 1));
    for (unsigned i = 0; i < INPUT_FRAMES; ++i) {
        in[source].pcm = signal_at(source, i);
        // Concurrent local music, SAMPLE, crossfader and USB monitoring.
        Mix mix = deck_process(&deck, in, (Stereo){{3000, -1000}}, (Mix){0},
                               true, i % UNITY, i & 256 ? UNITY : 0);
        if (i == 128) assert(mix.host.ch[0] != in[source].pcm.ch[0]);
        check_frame(input_replay(&loop), (Stereo){0});
        assert(input_record(&loop, in) == (i == INPUT_FRAMES - 1));
    }
    in[source].valid = false;
    assert(!input_arm(&loop, source, in, 1));
    for (unsigned i = 0; i < 2 * INPUT_FRAMES; ++i)
        check_frame(input_replay(&loop), signal_at(source, i % INPUT_FRAMES));

    // Interrupt B at every offset across a 256-frame block and its boundary.
    // Replay A without resetting its phase, including across epoch wrap.
    unsigned pos = 0;
    for (unsigned reason = 0; reason < 3; ++reason) {
        for (unsigned cut = 0; cut < 257; ++cut) {
            in[source].valid = true;
            in[source].pcm = (Stereo){{5555, -5555}};
            assert(input_arm(&loop, source, in, 257));
            for (unsigned i = 0; i < cut; ++i) {
                assert(!input_record(&loop, in));
                check_frame(input_replay(&loop), signal_at(source, pos++ % INPUT_FRAMES));
            }
            if (reason == 0) ++in[source].epoch;
            if (reason == 1) in[source].valid = false;
            if (reason == 2) input_cancel(&loop);
            assert(!input_record(&loop, in));
            in[source].valid = true;
            assert(!input_record(&loop, in) && !loop.tap.armed);
            check_frame(input_replay(&loop), signal_at(source, pos++ % INPUT_FRAMES));
        }
    }
    assert(input_arm(&loop, source, in, 1));
    assert(input_record(&loop, in));
    in[source].valid = false;
    for (int i = 0; i < 3; ++i) check_frame(input_replay(&loop), in[source].pcm);
}

int main(void)
{
    exercise(BT);
    exercise(USB_IN);
    puts("INPUT isolated stereo replay and 1542 interrupted replacements passed");
}

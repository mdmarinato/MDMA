// SPDX-License-Identifier: GPL-3.0-only
#include <assert.h>
#include <stdio.h>
#include "deck.h"

static void check(Stereo pcm, int left, int right)
{
    assert(pcm.ch[0] == left && pcm.ch[1] == right);
}

int main(void)
{
    Input in[SOURCES] = {
        [SYNTH] = {{{1000, -500}}, 1, true},
        [BT] = {{{-2048, 1024}}, 2, true},
        [USB_IN] = {{{700, 900}}, 3, true}
    };
    Stereo sample = {{1048, -524}}, take;
    Tap rec = {USB_IN, 3, true};
    Deck deck = {.b = {BT, 2, true}};
    for (int level = 0; level <= UNITY; level += UNITY) {
        Mix m = deck_frame(&deck, in, sample, UNITY / 2, level);
        check(m.host, 0, 0);
        check(m.phones, level ? 700 : 0, level ? 900 : 0);
        assert(read_tap(&rec, in, &take));
        check(take, 700, 900);
    }
    check(deck_frame(&deck, in, sample, 0, 0).host, 2048, -1024);
    check(deck_frame(&deck, in, sample, UNITY, 0).host, -2048, 1024);
    rec = (Tap){SYNTH, 1, true};
    assert(read_tap(&rec, in, &take));
    check(take, 1000, -500); // No recapture of SAMPLE or either external input.
    rec = (Tap){BT, 2, true};
    in[USB_IN].valid = false;
    assert(read_tap(&rec, in, &take));
    check(take, -2048, 1024);
    in[BT].pcm = (Stereo){0};
    assert(read_tap(&rec, in, &take));
    check(take, 0, 0);
    in[BT].pcm = (Stereo){{2048, -1024}};
    for (int x = 0; x <= UNITY; ++x)
        check(deck_frame(&deck, in, sample, x, 0).host, 2048, -1024);

    in[BT].valid = false;
    assert(!read_tap(&rec, in, &take));
    for (int i = FADE - 1; i >= 0; --i) {
        check(deck_frame(&deck, in, sample, UNITY / 2, 0).host, 1024 + i*16, -512 - i*8);
        in[BT].valid = true; // No automatic restart on reconnect.
    }
    assert(!read_tap(&rec, in, &take));
    rec = deck.b = (Tap){BT, 2, true};
    ++in[BT].epoch;
    assert(!read_tap(&rec, in, &take));
    check(deck_frame(&deck, in, sample, UNITY, 0).host, 0, 0);

    sample = in[SYNTH].pcm = (Stereo){{32767, -32768}};
    in[BT].pcm = (Stereo){{-32768, 32767}};
    deck.b = (Tap){BT, 3, true};
    check(deck_frame(&deck, in, sample, UNITY / 2, 0).host, 16383, -16384);
    check(deck_frame(&deck, in, sample, 0, 0).host, 32767, -32767);
    puts("Offline INPUT isolation, DECK fades and USB return passed");
}

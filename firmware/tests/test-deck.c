// SPDX-License-Identifier: GPL-3.0-only
#include <assert.h>
#include <stdio.h>
#include "deck.h"

static void check(Stereo pcm, int left, int right)
{
    assert(pcm.ch[0] == left && pcm.ch[1] == right);
}

static void test_gestures(void)
{
    Input in[SOURCES] = {
        [SYNTH] = {{{32000, -32000}}, 1, true},
        [BT] = {{{-32000, 32000}}, 1, true},
        [USB_IN] = {{{640, -640}}, 1, true}
    };
    Mix dry = {{{32767, -32768}}, {{-32768, 32767}}};
    DeckControls ctl = {.deck.b = {BT, 1, true}};
    Stereo sample = {0};
    Mix m = deck_process(&ctl, in, sample, dry, false, UNITY, UNITY);
    check(m.host, 32767, -32768);
    check(m.phones, -32768, 32767);
    for (int i = 1; i <= FADE; ++i) {
        m = deck_process(&ctl, in, sample, dry, true, 0, 0);
        check(m.phones, (-32768*(FADE-i)+32000*i)/FADE, (32767*(FADE-i)-32000*i)/FADE);
    }
    // Opposite-polarity throw, reverse partway, then complete. The old
    // immediate switch stepped 64000 counts in one frame instead of 1000.
    int position = 0;
    for (int i = 0; i < FADE + 18; ++i) {
        bool reverse = i >= 17 && i < 26;
        position += reverse ? -1 : 1;
        m = deck_process(&ctl, in, sample, dry, true, reverse ? 0 : UINT32_MAX, UNITY);
        int l = 32000 - 1000*position;
        int usb = i < FADE ? (i+1)*10 : 640;
        check(m.host, l, -l);
        check(m.phones, l+usb, -l-usb);
    }
    for (int i = 1; i <= FADE; ++i) {
        m = deck_process(&ctl, in, sample, dry, false, 0, 0);
        check(m.host, (-32000*(FADE-i)+32767*i)/FADE, (32000*(FADE-i)-32768*i)/FADE);
        check(m.phones, (-31360*(FADE-i)-32768*i)/FADE, (31360*(FADE-i)+32767*i)/FADE);
    }
    assert(!ctl.deck.b.armed && !ctl.deck.remaining);
    for (int i = 0; i < FADE; ++i) {
        m = deck_process(&ctl, in, sample, (Mix){0}, true, UNITY, 0);
        check(m.host, 0, 0);
    }
}

int main(void)
{
    test_gestures();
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

// SPDX-License-Identifier: GPL-3.0-only
#pragma once

// Session-only control in the panel and audio translation unit.
// 0 bypass, 1..101 moves from local audio to the Bluetooth receiver.
static volatile unsigned deck_position;
static inline unsigned creative_deck(void){return deck_position;}
static inline void creative_deck_set(unsigned value)
{
    if(value<=101)deck_position=value;
}

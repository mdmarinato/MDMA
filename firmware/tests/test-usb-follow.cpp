// SPDX-License-Identifier: GPL-3.0-only
#include <cassert>
#include <cstdlib>
#include <cstdio>
#include "usb_midi_transport.h"
#include "ble_midi.h"
struct Owner {
    unsigned pulses=0,tempo=0,stops=0;
    void midiFollowerMode(bool){}
    void midiFollowerReset(){pulses=0;}
    void midiFollowerFirst(){++pulses;}
    void midiFollowerTick(){++pulses;}
    void midiFollowerPause(){++stops;}
    void midiFollowerResume(){assert(false);}
    void midiFollowerTempo(unsigned bpm){tempo=bpm;}
};
int main(int argc,char **argv)
{
    assert(argc==2);
    const unsigned bpm=std::atoi(argv[1]);
    seed::ble_midi::Follower follower;
    Owner owner;
    follower.connect(owner);
    unsigned ms,word,count=0;
    while(std::scanf("%u %x",&ms,&word)==2){
        seed::usb_midi::Message m{};
        assert(seed::usb_midi::decode({uint8_t(word),uint8_t(word>>8),uint8_t(word>>16),uint8_t(word>>24)},m));
        assert(m.status==(count==0?0xfa:count==98?0xfc:0xf8));
        if(m.status==0xf8){
            const unsigned expected=(count-1)*2500/bpm;
            assert(ms+1>=expected && ms<=expected+1);
        }
        follower.receive({0,m.status,m.data1,m.data2},ms,owner,false);
        ++count;
    }
    assert(count==99 && owner.pulses==97 && owner.stops==1 && owner.tempo==bpm);
    assert(follower.state()==seed::ble_midi::Follower::State::Paused);
    std::printf("USB %u BPM: FA, downbeat + 96 intervals, FC, follower paused\n",bpm);
}

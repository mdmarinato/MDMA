// SPDX-License-Identifier: GPL-3.0-only
/* Real LittleSeed wire codec and optional remote-note monitor communicate
 * with the actual FM-1 native MIDI dispatch and BLE queues via C bridge. */
#include <cassert>
#include <cstdint>
#include <cstdio>
#include "ble_midi.h"
#include "terminal.h"
extern "C" {
void mdma_fixture_setup();
int mdma_fixture_feed(const uint8_t*,unsigned,uint32_t);
unsigned mdma_fixture_timestamp();
void mdma_fixture_other(unsigned,uint8_t,uint8_t,uint8_t);
void mdma_fixture_filter(unsigned);
void mdma_fixture_manual(unsigned,unsigned,unsigned);
void mdma_fixture_future_owner(unsigned,unsigned,unsigned);
int mdma_fixture_held(unsigned,unsigned);
unsigned mdma_fixture_gate(unsigned);
unsigned mdma_fixture_drum();
unsigned mdma_fixture_voice_owner();
void mdma_fixture_clock_role(unsigned);
unsigned mdma_fixture_ticks();
unsigned mdma_fixture_layers();
unsigned mdma_fixture_running();
unsigned mdma_fixture_usb_messages();
int mdma_fixture_output_empty();
void mdma_fixture_local(uint8_t,uint8_t,uint8_t,uint32_t);
unsigned mdma_fixture_notify(uint8_t*,unsigned);
int mdma_fixture_clock_send(uint8_t,uint32_t);
void mdma_fixture_abort();
void mdma_fixture_overload();
unsigned mdma_fixture_overflow();
}
using namespace seed::ble_midi;

static void send(uint8_t st,uint8_t a=0,uint8_t b=0,uint32_t ms=100)
{
    uint8_t p[5]{};
    unsigned n=encode({uint16_t(ms&8191),st,a,b},p);
    assert(n && mdma_fixture_feed(p,n,ms));
    assert(mdma_fixture_timestamp()==(ms&8191));
    assert(mdma_fixture_output_empty());
}

int main()
{
    mdma_fixture_setup();
    // FM-1 ch1 maps note modulo six, not General MIDI. LS opt-in map.
    const uint8_t drum[]={36,39,45,37,38,41,40};
    const uint8_t lane[]={0,3,3,1,2,5,4};
    for(unsigned i=0;i<sizeof drum;++i){
        send(0x90,drum[i],100);
        assert(mdma_fixture_drum()==lane[i]);
        send(0x80,drum[i]);
    }
    mdma_fixture_manual(77,1,41);
    mdma_fixture_other(1,0x91,60,90);
    assert(mdma_fixture_gate(1));
    mdma_fixture_other(2,0x91,62,90);
    const unsigned trs_gate=mdma_fixture_gate(1);
    send(0x91,65,100,8191);
    assert(mdma_fixture_held(34,65) && mdma_fixture_held(2,60) && mdma_fixture_held(18,62));
    assert(mdma_fixture_gate(1)!=trs_gate);
    // Change incoming channel selection while held. New attacks remain
    // filtered; releases preserve other physical input owners.
    mdma_fixture_filter(4);
    send(0x91,66,100,8192);
    assert(!mdma_fixture_held(34,66));
    send(0x91,65,0,8193);
    assert(!mdma_fixture_held(34,65) && mdma_fixture_gate(1)==trs_gate);
    mdma_fixture_filter(0);
    send(0x91,66,100);
    mdma_fixture_other(2,0x81,66,0);
    assert(mdma_fixture_held(34,66)); // rival port cannot release BLE
    mdma_fixture_filter(4);
    send(0x81,66,0);
    assert(!mdma_fixture_held(34,66) && mdma_fixture_gate(1)==trs_gate);
    mdma_fixture_filter(0);
    send(0x93,67,90);
    mdma_fixture_other(1,0x93,69,100);
    send(0x93,70,100);
    mdma_fixture_filter(2);
    send(0xb3,123,0);
    assert(!mdma_fixture_held(36,67) && !mdma_fixture_held(36,70) && mdma_fixture_held(4,69));
    mdma_fixture_filter(0);
    send(0x94,72,100);assert(mdma_fixture_held(37,72));
    send(0x97,75,100);assert(mdma_fixture_voice_owner()==40);
    mdma_fixture_filter(2);
    send(0xb7,123);assert(!mdma_fixture_voice_owner());
    mdma_fixture_filter(0);

    // The BLE leader does not follow received transport, nor echo notes.
    mdma_fixture_clock_role(0);
    unsigned layers=mdma_fixture_layers();
    send(start);send(clock);send(stop);
    assert(mdma_fixture_layers()==layers && !mdma_fixture_running());
    send(0x91,60,100);
    assert(mdma_fixture_held(34,60));
    mdma_fixture_future_owner(49,1,40);
    mdma_fixture_abort();
    assert(!mdma_fixture_held(34,60) && !mdma_fixture_held(37,72));
    assert(mdma_fixture_held(2,60) && mdma_fixture_held(18,62) && mdma_fixture_held(49,40));
    assert(mdma_fixture_layers()==layers && mdma_fixture_output_empty());

    mdma_fixture_clock_role(1);
    send(start);send(clock);
    assert(mdma_fixture_running() && mdma_fixture_ticks()==1);
    send(0x91,62,99);assert(mdma_fixture_held(34,62));
    for(unsigned i=0;i<6;++i)send(clock);
    assert(mdma_fixture_ticks()==2);
    send(stop);assert(!mdma_fixture_running() && mdma_fixture_held(34,62));
    send(resume);send(clock);
    assert(mdma_fixture_running());
    mdma_fixture_overload();
    assert(mdma_fixture_overflow()==1 && !mdma_fixture_running() &&
           !mdma_fixture_held(34,62) && mdma_fixture_held(49,40));
    send(clock);assert(!mdma_fixture_running());
    assert(mdma_fixture_usb_messages()==0 && mdma_fixture_output_empty());

    // MDMA's local note-output wrapper drives real BLE queue/encoder.
    // LittleSeed's decoder/ledger receives it; this is not LS sequencer TX.
    uint8_t packet[64];
    Batch batch{};
    Keys keys;RemoteNotes monitor;monitor.reset(true);
    mdma_fixture_local(0x91,60,100,8191);
    mdma_fixture_local(0x91,64,91,8192);
    mdma_fixture_local(0x81,60,0,8193);
    auto n=mdma_fixture_notify(packet,sizeof packet);
    assert(n && decode(packet,n,batch) && batch.count==3);
    assert(batch.events[0].timestamp==8191 && batch.events[1].timestamp==0);
    for(unsigned i=0;i<batch.count;++i){keys.apply(batch.events[i]);monitor.apply(batch.events[i],22050);}
    assert(keys.count()==1 && keys.held(1,64) && monitor.held(1,64));
    float peak=0;
    for(unsigned i=0;i<128;++i){float v=monitor.sample(22050);if(v<0)v=-v;if(v>peak)peak=v;}
    assert(peak>0 && monitor.voices()==1);
    mdma_fixture_local(0x93,69,100,8194);
    n=mdma_fixture_notify(packet,sizeof packet);
    assert(n && decode(packet,n,batch) && batch.count==1);
    keys.apply(batch.events[0]);monitor.apply(batch.events[0],22050);
    assert(keys.count()==2 && monitor.held(3,69));
    // Overflow sends source-channel CC123, clears the actual receiver ledger.
    for(unsigned i=0;i<=16;++i)mdma_fixture_local(0x91,67,90,8200);
    n=mdma_fixture_notify(packet,sizeof packet);
    assert(n && decode(packet,n,batch) && batch.count==2 && batch.events[0].status==0xb1 && batch.events[0].a==123);
    keys.apply(batch.events[0]);monitor.apply(batch.events[0],22050);
    assert(keys.count()==1 && monitor.held(3,69) && !monitor.held(1,64));
    assert(batch.events[1].status==0xb3 && batch.events[1].a==123);
    keys.apply(batch.events[1]);monitor.apply(batch.events[1],22050);
    assert(keys.count()==0 && monitor.keys()==0);
    for(unsigned i=0;i<1024;++i)monitor.sample(22050);
    assert(monitor.voices()==0);

    // FM-1 leader output codec -> real LS follower engine, no browser.
    seed::Terminal engine(22050);
    assert(engine.submit("kick(techno,130,sub)")==seed::Reply::Started);
    Follower follower;follower.connect(engine);
    auto wire=[&](uint8_t st,uint32_t ms){
        assert(mdma_fixture_clock_send(st,ms));
        const auto size=mdma_fixture_notify(packet,sizeof packet);
        assert(size && decode(packet,size,batch) && batch.count==1);
        follower.receive(batch.events[0],ms,engine);
    };
    wire(start,9000);assert(!engine.midiClockState().active);
    wire(clock,9000);assert(engine.midiClockState().active && engine.midiClockState().tick==0);
    for(unsigned i=1;i<=24;++i){
        wire(clock,9000+i*20u);
        for(unsigned sample=0;sample<512;++sample)engine.sample();
        assert(engine.midiClockState().tick==i);
    }
    wire(stop,9500);assert(!engine.midiClockState().active);
    wire(clock,9520);assert(engine.midiClockState().tick==24 && !engine.midiClockState().active);
    wire(start,9600);wire(clock,9600);assert(engine.midiClockState().tick==0 && engine.midiClockState().active);
    follower.disconnect(engine);assert(!engine.midiFollowing() && !engine.midiClockState().active);
    puts("LittleSeed codec and actual follower/monitor ↔ native FM-1 notes/clock, filter releases, exact source ownership, no echo, BLE overload and CC123 passed");
}

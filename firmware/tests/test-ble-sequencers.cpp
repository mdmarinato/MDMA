// SPDX-License-Identifier: GPL-3.0-only
/* Real generated LittleSeed note+clock trace through native FM-1 dispatch;
 * reciprocal native FM-1 clock+melody output into real LittleSeed follower.
 * No physical radio, hardware scheduler or browser is involved. */
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
#include "ble_midi.h"
#include "library.h"

extern "C" {
void mdma_fixture_setup();
int mdma_fixture_feed(const uint8_t*,unsigned,uint32_t);
void mdma_fixture_other(unsigned,uint8_t,uint8_t,uint8_t);
void mdma_fixture_manual(unsigned,unsigned,unsigned);
void mdma_fixture_future_owner(unsigned,unsigned,unsigned);
int mdma_fixture_held(unsigned,unsigned);
unsigned mdma_fixture_ble_held_count();
unsigned mdma_fixture_drain_hits(uint8_t*,unsigned);
void mdma_fixture_filter(unsigned);
void mdma_fixture_clock_role(unsigned);
void mdma_fixture_full_layers();
void mdma_fixture_program_notes();
void mdma_fixture_native_stop();
void mdma_fixture_render();
unsigned mdma_fixture_ticks();
unsigned mdma_fixture_layers();
unsigned mdma_fixture_running();
unsigned mdma_fixture_usb_messages();
int mdma_fixture_output_empty();
unsigned mdma_fixture_notify(uint8_t*,unsigned);
unsigned mdma_fixture_overflow();
}
using namespace seed::ble_midi;

struct Ledger {
    Keys keys;
    unsigned ons=0,offs=0;
    void apply(Message m) {
        auto kind=m.status&0xf0,ch=m.status&15;
        if(kind==0x90 && m.b) {assert(!keys.held(ch,m.a));++ons;}
        else if(kind==0x80 || (kind==0x90 && !m.b)) {assert(keys.held(ch,m.a));++offs;}
        keys.apply(m);
    }
    void balanced() const {assert(!keys.count() && ons==offs);}
};

static void lsLeads()
{
    mdma_fixture_setup();mdma_fixture_program_notes();mdma_fixture_clock_role(1);mdma_fixture_full_layers();
    // Competing held owners remain local to the FM-1.
    mdma_fixture_manual(77,1,41);
    mdma_fixture_other(1,0x91,60,90);mdma_fixture_other(2,0x91,62,90);
    mdma_fixture_future_owner(49,1,40);
    seed::Terminal engine(22050),control(22050);seed::Player player,other;
    engine.midiLocalNotesSet(true);
    Leader leader;leader.setLink(1,engine.midiClockState());
    assert(player.submit(engine,"study D1")==seed::Reply::PresetStarted);
    assert(other.submit(control,"study D1")==seed::Reply::PresetStarted);
    RemoteNotes remote;remote.reset(true);
    Ledger outgoing,returning;
    unsigned clocks=0,packets=0,returnedPackets=0,drums=0,frame=0;
    unsigned mdmaTicks=0,pulsePhase=0;
    bool mdmaRunning=false;
    uint32_t traceHash=2166136261u;
    std::vector<ClockEvent> staged;
    auto push=[&](ClockEvent e){assert(staged.size()<96);staged.push_back(e);return true;};
    auto observe=[&](ClockState state,unsigned position,bool restart){
        // Match the actual central's ordering: clock/control before note drain.
        const uint32_t ms=uint64_t(position)*1000/22050;
        leader.observe(state,ms,restart,push);
        assert(engine.midiLocalNotesDrain([&](Message m){return push({ms,m.status,m.a,m.b});}));
    };
    auto flush=[&](bool filtered=false){
        unsigned at=0;
        while(at<staged.size()){
            Packet p{};uint8_t expectedDrums[16];unsigned drumCount=0;
            const auto time=staged[at].milliseconds;
            while(at<staged.size()){
                const auto e=staged[at];Message m{uint16_t(e.milliseconds&8191),e.status,e.a,e.b};
                if(!p.append(m))break;
                outgoing.apply(m);
                if(m.status==start){mdmaRunning=true;mdmaTicks=pulsePhase=0;}
                else if(m.status==resume)mdmaRunning=true;
                else if(m.status==stop)mdmaRunning=false;
                else if(m.status==clock){
                    ++clocks;
                    if(mdmaRunning && pulsePhase++%6==0)++mdmaTicks;
                }
                else if(m.status==0x90 && m.b)expectedDrums[drumCount++]=m.a%6;
                ++at;
            }
            assert(p.size>=3 && p.size<=20);
            for(unsigned i=0;i<p.size;++i)traceHash=(traceHash^p.bytes[i])*16777619u;
            const auto usb=mdma_fixture_usb_messages();
            assert(mdma_fixture_output_empty());
            assert(mdma_fixture_feed(p.bytes,p.size,time));
            assert(mdma_fixture_output_empty() && usb==mdma_fixture_usb_messages());
            assert(mdma_fixture_running()==unsigned(mdmaRunning) && mdma_fixture_ticks()==mdmaTicks);
            uint8_t observed[32];const auto count=mdma_fixture_drain_hits(observed,sizeof observed);
            assert(count==drumCount && !std::memcmp(observed,expectedDrums,count));drums+=count;
            if(!filtered){
                unsigned expected=0;
                for(unsigned ch:{1u,3u,4u})for(unsigned note=0;note<128;++note){
                    const bool held=outgoing.keys.held(ch,note);
                    assert(mdma_fixture_held(33+ch,note)==held);expected+=held;
                }
                assert(mdma_fixture_ble_held_count()==expected);
            }
            ++packets;
        }
        staged.clear();
        assert(!mdma_fixture_overflow());
    };
    auto renderReturn=[&]{
        // The LS renders at 22.05 kHz; two FM-1 256-frame blocks are the
        // corresponding native rendering interval. These are virtual clocks.
        for(unsigned k=0;k<2;++k){
            mdma_fixture_render();uint8_t packet[64];
            while(auto n=mdma_fixture_notify(packet,sizeof packet)){
                Batch batch{};assert(decode(packet,n,batch));
                for(unsigned i=0;i<batch.count;++i){
                    const auto m=batch.events[i];
                    assert(m.status<0xf0); // follower never outputs clock/transport
                    returning.apply(m);remote.apply(m,22050);
                }
                ++returnedPackets;
            }
        }
    };
    auto block=[&]{
        int16_t a[256]{},b[256]{};
        player.prepare(engine);other.prepare(control);
        player.renderObserved(engine,a,[&](ClockState state,unsigned pos,bool restart){observe(state,frame+pos,restart);});
        other.render(control,b);
        assert(!std::memcmp(a,b,sizeof a)); // note TX and remote monitor don't change native base PCM
        flush();renderReturn();remote.mix(a,22050);frame+=256;
    };

    observe(engine.midiClockState(),0,true);flush();renderReturn();
    assert(mdma_fixture_running() && mdma_fixture_ticks()==1 && drums);
    // D1 has a lead on its initial downbeat. Change the selected MIDI
    // channel while actual LS notes are held, then pause and release.
    assert(mdma_fixture_ble_held_count()>0);
    mdma_fixture_filter(2);
    assert(player.submit(engine,"pause")==seed::Reply::Paused);
    assert(other.submit(control,"pause")==seed::Reply::Paused);
    engine.midiLocalNotesReconcile();observe(engine.midiClockState(),frame,false);
    flush(true);renderReturn();
    outgoing.balanced();assert(!mdma_fixture_ble_held_count() && !mdma_fixture_running());
    returning.balanced();
    mdma_fixture_filter(0);
    assert(player.submit(engine,"play")==seed::Reply::Resumed);
    assert(other.submit(control,"play")==seed::Reply::Resumed);
    observe(engine.midiClockState(),frame,false);flush();
    for(unsigned i=0;i<300;++i)block();
    assert(player.submit(engine,"pause")==seed::Reply::Paused);
    assert(other.submit(control,"pause")==seed::Reply::Paused);
    engine.midiLocalNotesReconcile();observe(engine.midiClockState(),frame,false);flush();renderReturn();
    outgoing.balanced();returning.balanced();
    assert(!mdma_fixture_ble_held_count() && !mdma_fixture_running());
    assert(player.submit(engine,"play")==seed::Reply::Resumed);
    assert(other.submit(control,"play")==seed::Reply::Resumed);
    observe(engine.midiClockState(),frame,false);flush();
    for(unsigned i=0;i<32;++i)block();
    assert(player.submit(engine,"stop")==seed::Reply::Stopped);
    assert(other.submit(control,"stop")==seed::Reply::Stopped);
    engine.midiLocalNotesReconcile();observe(engine.midiClockState(),frame,false);flush();renderReturn();
    outgoing.balanced();returning.balanced();
    assert(!mdma_fixture_ble_held_count() && !mdma_fixture_running() && !leader.fault());
    assert(mdma_fixture_held(2,60) && mdma_fixture_held(18,62) && mdma_fixture_held(49,40));
    if(!outgoing.ons || !returning.ons || !drums || !clocks)std::fprintf(stderr,"counts out=%u return=%u drum=%u clock=%u\n",outgoing.ons,returning.ons,drums,clocks);
    assert(outgoing.ons>0 && returning.ons>0 && drums>0 && clocks>0);
    std::printf("LittleSeed leader → native MDMA follower: %u real note pairs, %u drum hits, %u clocks, %u packets, trace=%08x; %u native MDMA return note pairs (%u packets), %u LS PCM frames unchanged\n",
                outgoing.ons,drums,clocks,packets,traceHash,returning.ons,returnedPackets,frame);
}

static void mdmaLeads()
{
    mdma_fixture_setup();mdma_fixture_program_notes();mdma_fixture_clock_role(0);mdma_fixture_native_stop();
    mdma_fixture_render();assert(mdma_fixture_output_empty());
    seed::Terminal engine(22050);seed::Player player;
    assert(player.submit(engine,"study D1")==seed::Reply::PresetStarted);
    Follower follower;follower.connect(engine);engine.midiLocalNotesSet(true);
    RemoteNotes monitor;monitor.reset(true);
    Ledger notes;unsigned clocks=0,packets=0,starts=0,stops=0,frame=0;
    auto read=[&]{
        uint8_t packet[64];
        while(auto n=mdma_fixture_notify(packet,sizeof packet)){
            Batch batch{};assert(decode(packet,n,batch));
            for(unsigned i=0;i<batch.count;++i){
                const auto m=batch.events[i];notes.apply(m);monitor.apply(m,22050);
                follower.receive(m,uint64_t(frame)*1000/44100,engine);
                if(m.status==start)++starts;else if(m.status==clock)++clocks;else if(m.status==stop)++stops;
                else assert(m.status!=resume); // native internal reset never invents Continue
            }
            ++packets;
        }
    };
    mdma_fixture_full_layers();
    for(unsigned i=0;i<300;++i){
        mdma_fixture_render();frame+=256;read();
        if(i%2==1){
            int16_t samples[256]{};player.render(engine,samples);monitor.mix(samples,22050);
            assert(engine.midiLocalNotesDrain([](Message){assert(false);return false;})); // follower never transmits local notes
        }
    }
    assert(starts==1 && clocks>0 && notes.ons>0 && engine.midiClockState().active);
    mdma_fixture_native_stop();mdma_fixture_render();frame+=256;read();
    assert(stops==1 && !engine.midiClockState().active && follower.state()==Follower::State::Paused);
    notes.balanced();assert(!monitor.keys());
    const auto ticks=engine.midiClockState().tick;
    for(unsigned i=0;i<10;++i){mdma_fixture_render();frame+=256;read();}
    assert(engine.midiClockState().tick==ticks && !engine.midiClockState().active);
    assert(engine.midiLocalNotesDrain([](Message){assert(false);return false;}));
    assert(!mdma_fixture_overflow());
    std::printf("Native MDMA leader → real LittleSeed follower: %u clocks, %u local melody note pairs, %u packets; follower note TX silent, balanced stop\n",clocks,notes.ons,packets);
}

int main(int argc,char **argv)
{
    assert(argc==2);
    if(!std::strcmp(argv[1],"ls-leads"))lsLeads();
    else {assert(!std::strcmp(argv[1],"mdma-leads"));mdmaLeads();}
}

/* SPDX-License-Identifier: GPL-3.0-only
 * Host-only complete station lifecycle fixture. Uses exact pinned Wi-Fi
 * frame-builder and raw lwIP/BearSSL peer from the other tests. Fake AP
 * generates ARP/DNS/802.11 replies; no real radio device or public server. */
#define MDMA_TEST_HUB_NATIVE 1
#define main previous_tls_tcp_fixture_main
#include "test_tls_tcp.c"
#undef main
#include "wifi_ip.c"
#include "station_provision.h"
#include "station_catalog.h"
#include "station_arm.h"
#include "station_retry.h"
#include "station_reason.h"

static NativeStationSession session;
static StationProvision provision;
static StationArm arm;
#ifdef MDMA_NATIVE_ISOLATED_BENCH
#define fixture_preset (*nsc_by_index(0))
#else
static const NativePreset fixture_preset={HUB_NIGHTRIDE,"Synthetic",FIXTURE_URL};
#endif
static const NativePreset replacement_preset={HUB_FIP,"Replacement",FIXTURE_URL};
static uint32_t entropy_state=0x12345678,boot=101;
static unsigned entropy_reads,entropy_mode;
static int fixture_word(void *ctx,uint32_t *word)
{
    (void)ctx;++entropy_reads;
    uint32_t x=entropy_state;x^=x<<13;x^=x>>17;x^=x<<5;entropy_state=x;
    *word=entropy_mode?0xabcdef01u:x;return 1;
}
static struct wifi_ip lease;
static const uint8_t sta_mac[6]={2,1,2,3,4,5},ap_mac[6]={2,6,7,8,9,10},gw_mac[6]={2,11,12,13,14,15};
#ifdef MDMA_NATIVE_ISOLATED_BENCH
enum { DNS_LOCAL=0xc0a83203u };
#else
enum { DNS_LOCAL=0xc0000202u };
#endif
static uint32_t association=101;
static uint8_t tx_frame[600],control_reply[600],rx_frame[600];
static size_t control_len;
static unsigned paced_renew_delay;
static uint32_t control_due;
#ifdef MDMA_TEST_RENEW_FAILURE_FIXTURE
static unsigned renew_fault_mode,renew_early_attempts,renew_hard_attempts,renew_changed_replies;
static const uint8_t changed_peer_mac[6]={2,31,32,33,34,35};
#endif
static unsigned arp_dns,arp_peer,dns_queries,tx_tcp,rx_tcp,real_retire,retired_actual_fill,retired_actual_capture;
#ifdef MDMA_NATIVE_ISOLATED_BENCH
static uint32_t isolated_bad_address;
#endif
static HubNativeSend session_send;
static void *session_ctx;

/* Link wrapper only in this test: fake peer shares the single lwIP stack
 * for in-memory qualification. The client must go through the real
 * session's MAC encapsulation and Hub callback. Only the test peer's
 * outbound port443 packets bypass its own nonexistent physical station. */
extern int hub_native_open_impl(uint32_t,uint32_t,uint32_t,uint32_t,uint16_t,HubNativeSend,void *);
static int split_output(void *ctx,uint32_t ip,const uint8_t *data,uint32_t n)
{
    (void)ctx;
    if(n>=40&&radio_be16(data+20)==443)return native_output(0,ip,data,n);
    return session_send(session_ctx,ip,data,n);
}
int hub_native_open(uint32_t local,uint32_t mask,uint32_t gateway,uint32_t remote,uint16_t port,HubNativeSend send,void *ctx)
{
    session_send=send;session_ctx=ctx;
    return hub_native_open_impl(local,mask,gateway,remote,port,split_output,0);
}

static size_t from_ap(uint8_t *f,uint16_t ether)
{
    memset(f,0,32);f[0]=0x08;f[1]=0x42; /* protected, FromDS, fixture trusted */
    memcpy(f+4,sta_mac,6);memcpy(f+10,ap_mac,6);memcpy(f+16,gw_mac,6);
    memcpy(f+24,"\xaa\xaa\x03\0\0\0",6);wip_write_u16_be(f+30,ether);return 32;
}
static void arp_answer(uint32_t sender)
{
    assert(!control_len);
    uint8_t *a=control_reply+from_ap(control_reply,0x0806);memset(a,0,28);
    wip_write_u16_be(a,1);wip_write_u16_be(a+2,0x0800);a[4]=6;a[5]=4;wip_write_u16_be(a+6,2);
    memcpy(a+8,gw_mac,6);wip_write_u32_be(a+14,sender);memcpy(a+18,sta_mac,6);wip_write_u32_be(a+24,LOCAL);
    control_len=60;
}
static void dns_answer_fixture(const uint8_t *q,size_t qn)
{
    assert(!control_len&&qn>=12&&qn+16<512);
    uint8_t *ip=control_reply+from_ap(control_reply,0x0800),*udp=ip+20,*r=udp+8;
    memset(ip,0,28);memcpy(r,q,qn);
    r[2]=0x81;r[3]=0x80;r[7]=1;
    uint8_t rr[]={0xc0,12,0,1,0,1,0,0,0,60,0,4,REMOTE>>24,(REMOTE>>16)&255,(REMOTE>>8)&255,REMOTE&255};
#ifdef MDMA_NATIVE_ISOLATED_BENCH
    if(isolated_bad_address)wip_write_u32_be(rr+12,isolated_bad_address);
#endif
    memcpy(r+qn,rr,sizeof rr);size_t n=qn+sizeof rr;
    ip[0]=0x45;ip[8]=64;ip[9]=17;
    wip_write_u16_be(ip+2,(uint16_t)(n+28));wip_write_u32_be(ip+12,DNS_LOCAL);wip_write_u32_be(ip+16,LOCAL);
    wip_write_u16_be(ip+10,(uint16_t)~dns_checksum_sum(ip,20,0));
    wip_write_u16_be(udp,53);wip_write_u16_be(udp+2,session.route.dns.port);wip_write_u16_be(udp+4,(uint16_t)(n+8));
    wip_write_u16_be(udp+6,(uint16_t)~dns_checksum_sum(udp,n+8,dns_checksum_sum(ip+12,8,17+n+8)));
    control_len=32+28+n;
}
static uint8_t *fake_buffer(void *ctx,size_t *cap)
{(void)ctx;*cap=sizeof tx_frame-6;return tx_frame;}
static int fake_tx(void *ctx,size_t n)
{
    (void)ctx;assert(n>=32&&n<=sizeof tx_frame-6);
    assert(tx_frame[0]==0x08&&tx_frame[1]==0x41&&!memcmp(tx_frame+4,ap_mac,6)&&!memcmp(tx_frame+10,sta_mac,6));
    if(radio_be16(tx_frame+30)==0x0806){
        assert(n==60&&radio_be16(tx_frame+38)==1);
        uint32_t target=radio_be32(tx_frame+56);
        if(target==DNS_LOCAL)++arp_dns;else{assert(target==(((REMOTE^LOCAL)&route.mask)?GATEWAY:REMOTE));++arp_peer;}
#ifdef MDMA_TEST_RENEW_FAILURE_FIXTURE
        if(renew_fault_mode&&session.state==NSS_STREAM&&target!=DNS_LOCAL){
            if(session.route.state==SR_READY){
                ++renew_early_attempts;
                if(renew_fault_mode==1&&renew_early_attempts==2){
                    /* Well-formed solicited reply from a different MAC:
                     * candidate must not extend the still-valid peer. */
                    arp_answer(target);memcpy(control_reply+16,changed_peer_mac,6);
                    memcpy(control_reply+40,changed_peer_mac,6);++renew_changed_replies;
                    control_due=now+50;
                }
                return 0;
            }
            assert(session.route.state==SR_RENEW);++renew_hard_attempts;
            if(renew_fault_mode==2)return 0;
        }
#endif
        arp_answer(target);
        control_due=now;
        if(paced_renew_delay&&session.state==NSS_STREAM)control_due+=paced_renew_delay;
        return 0;
    }
    assert(radio_be16(tx_frame+30)==0x0800&&!memcmp(tx_frame+16,gw_mac,6));
    const uint8_t *ip=tx_frame+32;
    if(ip[9]==17){
        assert(radio_be32(ip+16)==DNS_LOCAL&&radio_be16(ip+22)==53);
        assert(dns_checksum_sum(ip,20,0)==65535);
        assert(dns_checksum_sum(ip+20,n-52,dns_checksum_sum(ip+12,8,17+n-52))==65535);
        ++dns_queries;dns_answer_fixture(ip+28,n-60);return 0;
    }
    assert(ip[9]==6&&radio_be32(ip+16)==REMOTE&&radio_be16(ip+22)==443);
    ++tx_tcp;return native_output(0,REMOTE,ip,(uint32_t)(n-32));
}
static uint32_t pcm_start(void *ctx){(void)ctx;return test_pcm_begin();}
static unsigned pcm_fill(void *ctx){(void)ctx;return test_pcm_fill();}
static int pcm_stop(void *ctx,uint32_t epoch)
{
    (void)ctx;++real_retire;retired_actual_fill=test_pcm_fill();retired_actual_capture=test_pcm_capture_pending();
    return test_pcm_stop(epoch);
}
static int pcm_finish(void *ctx,uint32_t epoch){(void)ctx;return test_pcm_finish(epoch);}
static NativeStationOps ops={fake_buffer,fake_tx,pcm_start,test_pcm_write,pcm_finish,pcm_stop,pcm_fill,0};

static unsigned paced_ingress_limit,paced_deferred,paced_rejected,paced_route_renewal;
extern int hub_native_input_impl(const uint8_t *,uint32_t);
int hub_native_input(const uint8_t *ip,uint32_t len)
{
    int result=hub_native_input_impl(ip,len);
    if(paced_ingress_limit&&result<0)++paced_rejected;
    return result;
}
static void station_wire(void)
{
    if(control_len&&(!paced_renew_delay||session.state!=NSS_STREAM||(int32_t)(now-control_due)>=0)){
        size_t n=control_len;control_len=0;
        assert(nss_frame_eligible(1,control_reply,n));
        assert(!nss_frame_eligible(0xff,control_reply,n));
        control_reply[1]&=(uint8_t)~0x40u;
        assert(!nss_frame_eligible(1,control_reply,n));control_reply[1]|=0x40u;
        assert(nss_receive(&session,session.epoch,association,now,control_reply,n)==1);
    }
    unsigned loops=0,inbound=0;
    while(rpos!=wpos){
        assert(++loops<10000);
        unsigned k=rpos%256;uint8_t *b=wire[k].bytes;
        if(paced_ingress_limit&&radio_be16(b+22)!=443&&inbound>=paced_ingress_limit){
            ++paced_deferred;break;
        }
        ++rpos;
        if(radio_be16(b+22)==443){
            /* Fake server only, no real station listener on native path. */
            struct pbuf *p=pbuf_alloc(PBUF_RAW,(u16_t)wire[k].n,PBUF_RAM);assert(p);
            assert(pbuf_take(p,b,(u16_t)wire[k].n)==ERR_OK);
            if(ip4_input(p,netif_default)!=ERR_OK)pbuf_free(p);
        }else{
            ++inbound;
            size_t h=from_ap(rx_frame,0x0800);
            assert(h+wire[k].n<=sizeof rx_frame);
            memcpy(rx_frame+h,b,wire[k].n);++rx_tcp;
            if(session.state==NSS_STREAM){
                assert(nss_frame_eligible(1,rx_frame,h+wire[k].n));
                int claimed=nss_receive(&session,session.epoch,association,now,rx_frame,h+wire[k].n);
                if(!claimed&&paced_ingress_limit&&session.route.state==SR_RENEW){
                    ++paced_route_renewal;
                }else assert(claimed==1);
            }
        }
    }
}
static void ensure_peer(void)
{
    if(listener||!hub_native_active())return;
    ip4_addr_t local={lwip_htonl(LOCAL)};
    listener=tcp_new();assert(listener&&tcp_bind(listener,&local,443)==ERR_OK);
    listener=tcp_listen(listener);assert(listener);tcp_accept(listener,accept_peer);
}
static void station_tick(void)
{
    ensure_peer();peer_service(32);station_wire();now+=10;
}
static unsigned phases;
unsigned test_pcm_capacity(void);
static int poll_observed(void)
{
    int state=nsp_poll(&provision,&session,&lease,association,boot,now,8,16);
    nss_observe(&session,now,now+2); /* synthetic counter step, not execution time */
    nst_ticks(&session.stats,0,2,now*24000u,now*24000u+48001u);
    StationStatus report;
    assert(nss_report(&session,session.epoch,&report));
    assert(report.max_poll_ms==2&&report.max_poll_ticks==48001u&&report.tick_samples==report.polls&&report.pcm_high<=test_pcm_capacity()&&report.fifo_high<=RI_CAP);
    phases|=1u<<report.phase;return state;
}
static void start_session(uint16_t port,uint32_t days,uint32_t seconds)
{
    uint8_t entropy[32];seed(entropy,sizeof entropy);
    StationEndpoint endpoint;
    const char url[]=FIXTURE_URL;
    assert(nsu_parse(&endpoint,url,sizeof url-1)==NSU_OK);
    assert(!strcmp(endpoint.host,FIXTURE_HOST)&&!strcmp(endpoint.path,FIXTURE_PATH));
    req_at=requests=server_sent=server_closing=server_fin=0;
    assert(!nss_begin(&session,&lease,association,0,&ops,FIXTURE_HOST,FIXTURE_PATH,TAs,TAs_NUM,1,days,seconds,1,entropy,sizeof entropy,1234,port-1,port,now));
    assert(!nss_begin(&session,&lease,association,1,&ops,FIXTURE_HOST,FIXTURE_PATH,TAs,TAs_NUM,0,days,seconds,1,entropy,sizeof entropy,1234,port-1,port,now));
    assert(!nss_begin(&session,&lease,association,1,&ops,FIXTURE_HOST,FIXTURE_PATH,TAs,TAs_NUM,1,days,seconds,0,entropy,sizeof entropy,1234,port-1,port,now));
    uint32_t old=session.epoch;
    assert(!nss_begin(&session,&lease,association,1,&ops,endpoint.host,"/bad#fragment",TAs,TAs_NUM,1,days,seconds,1,entropy,sizeof entropy,1234,port-1,port,now));
    assert(!nss_begin(&session,&lease,association,1,&ops,endpoint.host,"/%0d%0a",TAs,TAs_NUM,1,days,seconds,1,entropy,sizeof entropy,1234,port-1,port,now));
    char long_host[254],long_path[NSS_PATH_MAX];
    memset(long_host,'a',sizeof long_host-1);
    long_host[63]=long_host[127]=long_host[191]='.';long_host[253]=0;
    memset(long_path,'a',sizeof long_path-1);long_path[0]='/';long_path[255]=0;
    assert(nsu_host(long_host,253)&&nsu_target(long_path,255));
    assert(!nss_begin(&session,&lease,association,1,&ops,long_host,long_path,TAs,TAs_NUM,1,days,seconds,1,entropy,sizeof entropy,1234,port-1,port,now));
    assert(session.epoch==old&&!session.pcm_owned&&!hub_native_active());
    assert(nsp_clock(&provision,&session,1,boot,days,seconds,now));
    nsa_revoke(&arm);
    unsigned reads=entropy_reads;
    assert(!nsa_ready(&arm,&provision,association,now));
    assert(!nsa_arm(&arm,&provision,&session,association,0,TAs,TAs_NUM,boot,now));
    assert(nsa_arm(&arm,&provision,&session,association,1,TAs,TAs_NUM,boot,now));
    assert(nsa_start(&arm,&provision,&session,&lease,association,&ops,&fixture_preset,now));
    uint32_t active_epoch=session.epoch;
    assert(!nsa_arm(&arm,&provision,&session,association,1,TAs,TAs_NUM,boot,now));
    assert(!nsa_start(&arm,&provision,&session,&lease,association,&ops,0,now));
    assert(nsa_start(&arm,&provision,&session,&lease,association,&ops,&fixture_preset,now)&&session.epoch==active_epoch);
    assert(entropy_reads==reads+RT_SEED_WORDS&&provision.error==NSP_OK&&session.epoch==provision.session_epoch);
    assert(!nsp_clock(&provision,&session,1,boot,days,seconds,now));
    assert(!nsp_source(&provision,&session,1,fixture_word,0));
    assert(!nsp_begin(&provision,&session,&lease,association,1,&ops,url,sizeof url-1,TAs,TAs_NUM,boot,now)&&
        provision.error==NSP_ACTIVE&&entropy_reads==reads+RT_SEED_WORDS);
    memset(entropy,0,sizeof entropy);
}
#ifdef MDMA_NATIVE_ISOLATED_BENCH
static void isolated_route_reject(uint32_t days,uint32_t seconds)
{
    struct wifi_ip external_dns=lease;
    external_dns.dns=0x01010101u;
    RadioStation probe={0};
    assert(!sr_begin(&probe,&external_dns,1,association,1,123,49160,49161,FIXTURE_HOST));
    const uint32_t addresses[]={0xcb007109u,0xc0a83302u};
    for(unsigned i=0;i<sizeof addresses/sizeof *addresses;i++){
        isolated_bad_address=addresses[i];
        start_session(49176,days,seconds);
        unsigned before=real_retire,tcp_before=tx_tcp,loops=0;
        while(session.state!=NSS_FAILED){
            assert(++loops<5000);poll_observed();station_tick();
        }
        StationStatus d;
        assert(nss_report(&session,session.epoch,&d)&&d.error==NSE_ROUTE&&d.route_error==SRE_ISOLATED&&
               !strcmp(nsr_label(&d),"ISOLATED LAN ONLY")&&!nrr_transient(&d));
        assert(real_retire==before+1&&tcp_before==tx_tcp&&!hub_native_active()&&!test_pcm_fill());
        peer_abort();rpos=wpos;control_len=0;
    }
    isolated_bad_address=0;
    puts("isolated profile: external DNS and public/off-subnet answers refused before TCP or audio");
}
#endif
static void session_audio(const char *refpath,uint32_t days,uint32_t seconds)
{
    FILE *ref=fopen(refpath,"rb");assert(ref);phases=0;
    start_session(49154,days,seconds);
    unsigned loops=0,total=0,full=0,blocked=0;int started=0;
    while(session.state!=NSS_DONE){
        assert(++loops<25000&&poll_observed()!=NSS_FAILED);
        blocked+=(session.pipeline.state==RP_BLOCKED);full+=(session.ingest.used==RI_CAP);
        unsigned fill=test_pcm_fill();
        if(!started&&full&&blocked)started=1;
        if(started&&(fill>=4096||session.pipeline.state==RP_DONE)){
            unsigned n=fill>256?256:fill;
            if(n){
                int32_t out[512]={0};int16_t want[512];assert(fread(want,4,n,ref)==n);
                test_pcm_mix(out,n);for(unsigned i=0;i<2*n;i++)assert(out[i]==want[i]);total+=n;
            }
        }
        station_tick();
    }
    assert(arp_dns&&arp_peer&&dns_queries&&tx_tcp&&rx_tcp&&full&&blocked&&total>100000&&fgetc(ref)==EOF&&!ferror(ref));
    assert(session.pipeline.initial_accepted==MDMA_NATIVE_PRIME_FRAMES);
    assert(real_retire==1&&!hub_native_active()&&!session.pcm_owned&&!test_pcm_fill());
    NativePcmReport pcm_report;assert(test_pcm_report(session.pcm,&pcm_report)&&pcm_report.finished&&!pcm_report.active&&
        pcm_report.accepted==total&&pcm_report.played==total&&!pcm_report.discarded&&!pcm_report.underruns&&pcm_report.primes);
    assert_record_size();
    printf("station max actual encrypted server app record: %u bytes\n",record_max_app);
    printf("station session ARP -> DNS -> ARP -> TCP443 -> TLS -> PCM: %u exact frames, %u full FIFO steps\n",total,full);
    StationStatus report;
    assert(nss_report(&session,session.epoch,&report)&&report.preset==fixture_preset.choice&&report.phase==NSD_DONE&&report.polls==loops&&
        report.max_gap_ms==10&&report.max_poll_ms==2&&report.max_poll_ticks==48001u&&report.tick_samples==report.polls&&report.pcm_high>=4096&&report.fifo_high==RI_CAP&&report.blocked);
    assert((phases&(1u<<NSD_ROUTE))&&(phases&(1u<<NSD_HANDSHAKE))&&(phases&(1u<<NSD_PCM))&&(phases&(1u<<NSD_DONE)));
    printf("station report: %u polls, PCM high %u, FIFO high %u, %u blocked samples (synthetic timing only)\n",
        report.polls,report.pcm_high,report.fifo_high,report.blocked);
    fclose(ref);peer_abort();rpos=wpos;
}
static void ui_retune(uint32_t days,uint32_t seconds)
{
    unsigned before=real_retire;
    start_session(49156,days,seconds);
    unsigned loops=0;int armed=0;
    while(!armed||!session.tcp.wire.held){
        assert(++loops<10000&&poll_observed()!=NSS_FAILED);
        if(!armed&&test_pcm_fill()>=8192){
            int32_t out[512]={0};test_pcm_mix(out,256);assert(test_pcm_capture()&&test_pcm_capture_pending());armed=1;
        }
        station_tick();
    }
    uint32_t old=session.epoch;unsigned reads=entropy_reads;
    assert(!nsa_start(&arm,&provision,&session,&lease,association,&ops,0,now)&&session.epoch==old&&test_pcm_capture_pending());
    assert(nsa_start(&arm,&provision,&session,&lease,association,&ops,&replacement_preset,now));
    assert(session.epoch!=old&&session.stats.report.preset==HUB_FIP&&entropy_reads==reads+RT_SEED_WORDS);
    assert(real_retire==before+1&&retired_actual_capture&&!test_pcm_fill()&&!test_pcm_capture_pending()&&!session.tcp.wire.held);
    assert(!nss_stop(&session,old)&&nss_stop(&session,session.epoch)&&real_retire==before+2);
    peer_abort();rpos=wpos;control_len=0;
    puts("armed local preset retune: same choice inert, invalid choice preserves owner, explicit replacement retires real capture and obtains fresh seed");
}
static void lease_loss(uint32_t days,uint32_t seconds)
{
    unsigned before=real_retire;
    start_session(49156,days,seconds);
    unsigned loops=0;int armed=0;
    while(!armed||!session.tcp.wire.held){
        assert(++loops<10000&&poll_observed()!=NSS_FAILED);
        if(!armed&&test_pcm_fill()>=8192){
            int32_t out[512]={0};test_pcm_mix(out,256);assert(test_pcm_capture()&&test_pcm_capture_pending());armed=1;
        }
        station_tick();
    }
    uint32_t old=session.epoch;
    ++association; /* same IP/MAC but association generation changed */
    assert(!nsa_ready(&arm,&provision,association,now)&&!arm.association);
    assert(nsp_poll(&provision,&session,&lease,association,boot,now,8,16)==NSS_FAILED&&session.error==NSE_LEASE);
    assert(real_retire==before+1&&retired_actual_fill>=4096&&retired_actual_capture&&!hub_native_active()&&!session.tcp.wire.held&&!test_pcm_fill()&&!test_pcm_capture_pending());
    peer_abort();rpos=wpos;control_len=0;
    start_session(49158,days,seconds);
    StationStatus report;assert(!nss_report(&session,old,&report));
    assert(session.epoch!=old&&!nss_receive(&session,old,association-1,now,rx_frame,40)&&!nss_stop(&session,old));
    assert(session.state==NSS_ROUTE);
    /* Expiry with actual PCM/capture and a retained ciphertext pbuf,
     * not merely during preconnect. */
    armed=0;loops=0;
    while(!armed||!session.tcp.wire.held){
        assert(++loops<10000&&poll_observed()!=NSS_FAILED);
        if(!armed&&test_pcm_fill()>=8192){
            int32_t out[512]={0};test_pcm_mix(out,256);assert(test_pcm_capture()&&test_pcm_capture_pending());armed=1;
        }
        station_tick();
    }
    assert(nsp_poll(&provision,&session,&lease,association,boot,now+RT_MAX_AGE_MS,8,16)==NSS_FAILED);
    assert(provision.error==NSP_CLOCK&&session.error==NSE_TRUST&&real_retire==before+2&&retired_actual_capture&&
        retired_actual_fill>=4096&&!session.tcp.wire.held&&!test_pcm_fill()&&!test_pcm_capture_pending()&&!hub_native_active());
    peer_abort();rpos=wpos;control_len=0;
    assert(nss_report(&session,session.epoch,&report)&&report.phase==NSD_FAILED&&report.error==NSE_TRUST);
    puts("same-address reassociation retires queued ciphertext/audio/capture; stale receive/stop inert");
}
static void short_session(const char *audio,const char *reference,uint32_t days,uint32_t seconds)
{
    FILE *f=fopen(audio,"rb");assert(f);uint8_t data[4096];size_t n=fread(data,1,sizeof data,f);assert(n&&n<sizeof data&&feof(f));fclose(f);
    prepare_response(data,n);
    FILE *ref=fopen(reference,"rb");assert(ref);
    unsigned before=real_retire,loops=0,total=0;
    start_session(49160,days,seconds);
    while(session.state!=NSS_DONE){
        assert(++loops<5000&&poll_observed()!=NSS_FAILED);
        unsigned fill=test_pcm_fill();assert(fill<4096);
        if(fill&&session.pcm_finished){
            unsigned k=fill>32?32:fill;int32_t out[64]={0};int16_t want[64];
            assert(fread(want,4,k,ref)==k);
            test_pcm_mix(out,k);for(unsigned j=0;j<2*k;j++)assert(out[j]==want[j]);total+=k;
        }else if(fill){
            /* Before authenticated completion, a sub-prime burst is
             * deliberately withheld by the real mixer. */
            int32_t out[2]={0};test_pcm_mix(out,1);assert(!out[0]&&!out[1]&&test_pcm_fill()==fill);
        }
        station_tick();
    }
    assert(total&&total<4096&&fgetc(ref)==EOF&&!ferror(ref)&&real_retire==before+1&&!test_pcm_fill()&&!hub_native_active());
    NativePcmReport report;assert(test_pcm_report(session.pcm,&report)&&report.finished&&report.accepted==total&&report.played==total&&
        !report.underruns&&!report.discarded&&report.primes==1);
    printf("finite sub-prime HTTPS stream: %u exact frames drained after authenticated EOF\n",total);
    fclose(ref);peer_abort();rpos=wpos;
}
static void redirect_session(uint32_t days,uint32_t seconds)
{
    const char redirect[]="HTTP/1.1 302 Found\r\nLocation: https://should-not-contact.invalid/stream?token=synthetic\r\nContent-Length: 0\r\n\r\n";
    memcpy(response,redirect,sizeof redirect-1);response_n=sizeof redirect-1;
    unsigned before=real_retire;start_session(49162,days,seconds);uint32_t epoch=session.epoch;
    for(unsigned loops=0;session.state!=NSS_FAILED;){
        assert(++loops<5000);poll_observed();station_tick();
    }
    StationStatus report;NativePcmReport pcm;
    assert(nss_report(&session,epoch,&report)&&report.error==NSE_TLS&&report.transport_error==TLE_REDIRECT&&report.tls_error==0);
    assert(!strcmp(nsr_label(&report),"REDIRECT BLOCKED"));
    assert(test_pcm_report(session.pcm,&pcm)&&!pcm.accepted&&!pcm.played&&!pcm.discarded);
    assert(real_retire==before+1&&session.epoch==epoch&&!hub_native_active()&&!test_pcm_fill()&&requests==1);
    peer_abort();rpos=wpos;control_len=0;
    puts("authenticated redirect rejected distinctly; no second connection, no PCM owner leak");
}
static void first_audio_deadline(uint32_t days,uint32_t seconds)
{
    /* Feed a genuine authenticated HTTP response one character at a time,
     * with a fresh TLS record well inside the ordinary stall timeout. */
    const char partial[]="HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\n";
    memcpy(response,partial,sizeof partial-1);response_n=sizeof partial-1;
    peer_response_allow=1;
    start_session(49166,days,seconds);
    unsigned before=real_retire,loops=0;
    while(!requests){assert(++loops<5000&&poll_observed()!=NSS_FAILED);station_tick();}
    uint32_t begun=session.tcp.started,next=now+2000;
    while(session.state!=NSS_FAILED){
        assert(++loops<5000);
        if((int32_t)(now-next)>=0){++peer_response_allow;next+=2000;}
        poll_observed();
        if(session.state!=NSS_FAILED)station_tick();
    }
    StationStatus d;NativePcmReport pcm;
    assert(now-begun>=NSS_FIRST_AUDIO_MS&&now-begun<NSS_FIRST_AUDIO_MS+10);
    assert(now-session.tcp.last<TTC_STALL_MS&&server_sent>5);
    assert(nss_report(&session,session.epoch,&d)&&d.error==NSE_FIRST_AUDIO&&
        !strcmp(nsr_label(&d),"FIRST AUDIO TIMEOUT")&&!nrr_transient(&d));
    assert(test_pcm_report(session.pcm,&pcm)&&!pcm.accepted&&!pcm.played&&!pcm.discarded);
    assert(real_retire==before+1&&!hub_native_active()&&!test_pcm_fill());
    peer_response_allow=0;peer_abort();rpos=wpos;control_len=0;
    puts("real authenticated HTTP trickle: absolute first-audio deadline despite fresh TLS progress; no PCM or retries");
}
static void prebuffer_deadline(const uint8_t *bytes,uint32_t days,uint32_t seconds)
{
    /* Actual long MP3 fixture; allow enough authenticated data to decode
     * initial frames, then feed so slowly that the mixer cannot prime. */
    unsigned hz,channels,frame=rd_header(bytes,&hz,&channels);
    assert(frame);
    size_t body=frame+4;
#ifdef MDMA_TEST_TLS_ICY
    body+=body/997+((body/997+1)/2)*16;
#endif
    const char *end=strstr((const char *)response,"\r\n\r\n");assert(end);
    peer_response_allow=(unsigned)(end-(const char *)response+4+body);
    start_session(49168,days,seconds);
    unsigned before=real_retire,loops=0;
    while(!session.pipeline.initial_accepted){
        assert(++loops<5000&&poll_observed()!=NSS_FAILED);
        station_tick();
    }
    assert(rp_resampler(&session.pipeline)->primed&&session.pipeline.initial_accepted<MDMA_NATIVE_PRIME_FRAMES);
    uint32_t begun=session.tcp.started,next=now+2000;
    while(session.state!=NSS_FAILED){
        assert(++loops<6000);
        if((int32_t)(now-next)>=0){++peer_response_allow;next+=2000;}
        poll_observed();
        if(session.state!=NSS_FAILED)station_tick();
    }
    StationStatus d;NativePcmReport pcm;
    assert(now-begun>=NSS_PREBUFFER_MS&&now-begun<NSS_PREBUFFER_MS+10);
    assert(now-session.tcp.last<TTC_STALL_MS);
    assert(nss_report(&session,session.epoch,&d)&&d.error==NSE_PREBUFFER&&
        !strcmp(nsr_label(&d),"PREBUFFER TIMEOUT")&&!nrr_transient(&d));
    assert(test_pcm_report(session.pcm,&pcm)&&pcm.accepted&&pcm.accepted<MDMA_NATIVE_PRIME_FRAMES&&
           !pcm.played&&pcm.discarded==pcm.accepted);
    assert(real_retire==before+1&&!hub_native_active()&&!test_pcm_fill());
    peer_response_allow=0;peer_abort();rpos=wpos;control_len=0;
    puts("authenticated sub-prime trickle: exact discarded PCM, bounded absolute prebuffer, no retries");
}
static void media_stall(const uint8_t *bytes,uint32_t days,uint32_t seconds)
{
    unsigned hz,channels,frame=rd_header(bytes,&hz,&channels);assert(frame);
    size_t body=frame*6u+4;
#ifdef MDMA_TEST_TLS_ICY
    body+=body/997+((body/997+1)/2)*16;
#endif
    const char *end=strstr((const char *)response,"\r\n\r\n");assert(end);
    peer_response_allow=(unsigned)(end-(const char *)response+4+body);
    start_session(49170,days,seconds);
    unsigned before=real_retire,loops=0;
    while(session.pipeline.initial_accepted<MDMA_NATIVE_PRIME_FRAMES||
          session.pipeline.decoder.frames<6){
        assert(++loops<5000&&poll_observed()!=NSS_FAILED);station_tick();
    }
    uint32_t next=now+2000;
    unsigned played=0;
    while(session.state!=NSS_FAILED){
        assert(++loops<5000);
        if((int32_t)(now-next)>=0){++peer_response_allow;next+=2000;}
        poll_observed();
        if(session.state!=NSS_FAILED){
            unsigned fill=test_pcm_fill();
            if(fill){
                unsigned n=fill>256?256:fill;
                int32_t out[512]={0};test_pcm_mix(out,n);played+=n;
            }
            station_tick();
        }
    }
    StationStatus d;NativePcmReport pcm;
    assert(now-session.media_at>=NSS_MEDIA_STALL_MS&&now-session.media_at<NSS_MEDIA_STALL_MS+10);
    assert(now-session.tcp.last<TTC_STALL_MS&&session.pipeline.initial_accepted==MDMA_NATIVE_PRIME_FRAMES);
    assert(nss_report(&session,session.epoch,&d)&&d.error==NSE_MEDIA_STALL&&
        !strcmp(nsr_label(&d),"MEDIA STALLED")&&!nrr_transient(&d));
    assert(test_pcm_report(session.pcm,&pcm)&&pcm.played==played&&played>=MDMA_NATIVE_PRIME_FRAMES&&
           pcm.accepted==pcm.played&&!pcm.discarded);
    assert(real_retire==before+1&&!hub_native_active()&&!test_pcm_fill());
    peer_response_allow=0;peer_abort();rpos=wpos;control_len=0;
    puts("authenticated steady-state trickle: playable PCM drained, 15s no decoded media, no retries");
}
static void retry_policy_tests(void)
{
    StationRetry r={0};StationStatus d={.epoch=1,.phase=NSD_FAILED,.error=NSE_TLS,.transport_error=TLE_TIMEOUT};
    assert(!nsr_label(0)&&!nsr_label(&(StationStatus){.phase=NSD_PCM}));
    assert(!strcmp(nsr_label(&d),"NETWORK TIMEOUT"));
    nrr_begin(&r,HUB_NIGHTRIDE,17,1);assert(!nrr_fail(&r,&d,17,0));
    nrr_enable(&r,1);
    uint32_t now=UINT32_MAX-10;
    for(unsigned k=0;k<NRR_LIMIT;k++){
        assert(nrr_fail(&r,&d,17,now)&&r.delay==(1000u<<k));
        assert(!nrr_fail(&r,&d,17,now)&&!nrr_due(&r,17,now+r.delay-1,1));
        assert(nrr_due(&r,17,now+r.delay,1)&&!nrr_started(&r,17,d.epoch));
        now+=r.delay;assert(nrr_started(&r,17,++d.epoch));
    }
    assert(!nrr_fail(&r,&d,17,now));
    nrr_begin(&r,HUB_FIP,17,d.epoch);d.transport_error=TLE_REDIRECT;assert(!nrr_fail(&r,&d,17,now));
    d.transport_error=TLE_TLS;d.tls_error=BR_ERR_X509_BAD_SERVER_NAME;assert(!nrr_fail(&r,&d,17,now));
    d.transport_error=TLE_IO;d.tls_error=0;assert(!nrr_fail(&r,&d,17,now));
    d.error=NSE_TRUST;assert(!strcmp(nsr_label(&d),"TRUST NOT READY"));assert(!nrr_fail(&r,&d,17,now));
    d.error=NSE_ROUTE;d.route_error=SRE_DNS_TIMEOUT;assert(!strcmp(nsr_label(&d),"DNS TIMEOUT"));assert(nrr_fail(&r,&d,17,now));
    assert(!nrr_due(&r,18,now+1000,1)&&!r.pending);
    nrr_begin(&r,HUB_FIP,17,d.epoch);assert(nrr_fail(&r,&d,17,now));assert(!nrr_due(&r,17,now+30000,1)&&!r.pending);
    nrr_begin(&r,HUB_FIP,17,d.epoch);assert(nrr_fail(&r,&d,17,now));nrr_enable(&r,0);assert(!r.pending);
    puts("retry policy: explicit opt-in, 1/2/4s capped, security/redirect/local IO blocked, stale/association/stop cancels");
}
/* Test-only observation wrappers read the actual active creative take.
 * The receiver and sampler remain the production implementation. */
extern volatile unsigned mdma_radio_level;
unsigned test_pcm_chop_frames(void),test_pcm_clip_revision(void);
int test_pcm_chop_snapshot(int16_t *,unsigned),test_pcm_clip_live(void),test_pcm_clip_clear(void);
static void capture_session(const char *refpath,uint32_t days,uint32_t seconds)
{
    FILE *ref=fopen(refpath,"rb");assert(ref);
    start_session(49172,days,seconds);
    unsigned loops=0;
    while(test_pcm_fill()<8192){assert(++loops<10000&&poll_observed()!=NSS_FAILED);station_tick();}
    int32_t out[512]={0};int16_t want[512];
    assert(fread(want,4,256,ref)==256);test_pcm_mix(out,256);
    for(unsigned j=0;j<512;j++)assert(out[j]==want[j]);
    unsigned frames=test_pcm_chop_frames(),rev=test_pcm_clip_revision(),prior_level=mdma_radio_level;
    assert(frames==4096&&test_pcm_capture()&&test_pcm_capture_pending());
    /* Capture upstream of the radio's listening volume. Mute while the
     * actual authenticated stream is sampled, not source PCM itself. */
    mdma_radio_level=0;
    int16_t expected[4096],snapshot[4096],old[4096];
    unsigned produced=0;
    for(unsigned i=0;i<frames*4;i+=256){
        while(test_pcm_fill()<256){
            assert(++loops<10000&&poll_observed()!=NSS_FAILED);station_tick();
        }
        assert(fread(want,4,256,ref)==256);
        for(unsigned k=0;k<512;k+=8){
            int sum=0;for(unsigned x=0;x<8;x++)sum+=want[k+x];
            expected[produced++]=(int16_t)(sum>>3);
        }
        memset(out,0,sizeof out);test_pcm_mix(out,256);
        if(i>256&&i+256<frames*4)for(unsigned j=0;j<512;j++)assert(out[j]==0);
        assert(poll_observed()!=NSS_FAILED);station_tick();
    }
    assert(!test_pcm_capture_pending()&&produced==frames&&test_pcm_clip_revision()==rev+1);
    assert(test_pcm_chop_snapshot(snapshot,frames)&&!memcmp(expected,snapshot,frames*2));
    memcpy(old,snapshot,frames*2);
    assert(test_pcm_clip_live()&&test_pcm_capture()&&test_pcm_capture_pending());
    while(test_pcm_fill()<256){assert(++loops<10000&&poll_observed()!=NSS_FAILED);station_tick();}
    memset(out,0,sizeof out);test_pcm_mix(out,256);
    assert(test_pcm_capture_pending()&&test_pcm_clip_revision()==rev+1);
    peer_abort();station_wire();
    for(loops=0;session.state!=NSS_FAILED;){assert(++loops<5000);poll_observed();station_tick();}
    StationStatus d;
    assert(nss_report(&session,session.epoch,&d)&&d.transport_error==TLE_TCP_RESET&&!test_pcm_capture_pending());
    assert(test_pcm_clip_revision()==rev+1&&test_pcm_chop_snapshot(snapshot,frames)&&!memcmp(snapshot,old,frames*2));
    assert(!hub_native_active()&&!test_pcm_fill());
    assert(test_pcm_clip_clear());mdma_radio_level=prior_level;
    fclose(ref);peer_abort();rpos=wpos;control_len=0;
    printf("real HTTPS-to-sampler: %u exact stored CHOP samples while radio muted; reset during replacement preserves all prior samples/revision\n",frames);
}
int test_pcm_bar_begin(unsigned,int),test_pcm_bar_waiting(void),test_pcm_clock_stopped(void);
unsigned test_pcm_capture_progress(void);
void test_pcm_downbeat(unsigned),test_pcm_clock_stop(void);
int test_pcm_bar_snapshot(uint8_t *,unsigned,unsigned,unsigned);
static uint8_t independent_bar_code(int x)
{
    unsigned v=(unsigned)(x<0?-x:x)+132,e=0;
    if(v>32767)v=32767;
    while(v>=(256u<<e))++e;
    return (uint8_t)((x<0?128:0)+16*e+((v/(8u<<e))%16));
}
static void capture_bar_session(const char *refpath,uint32_t days,uint32_t seconds,unsigned bpm)
{
    FILE *ref=fopen(refpath,"rb");assert(ref);
    start_session(49174,days,seconds);
    unsigned loops=0;
    while(test_pcm_fill()<8192){assert(++loops<10000&&poll_observed()!=NSS_FAILED);station_tick();}
    int32_t out[512]={0};
    test_pcm_mix(out,256);
    unsigned rev=test_pcm_clip_revision(),prior_level=mdma_radio_level;
    mdma_radio_level=0;
    assert(test_pcm_bar_begin(bpm,1)&&test_pcm_bar_waiting()&&test_pcm_capture_pending());
    memset(out,0,sizeof out);test_pcm_mix(out,256);
    assert(test_pcm_bar_waiting()&&test_pcm_capture_progress()==0&&test_pcm_clip_revision()==rev);
    /* Synthetic clock event at in-block frame31; no capture before it.
     * Audio still traverses the actual receiver and real capture engine. */
    test_pcm_downbeat(31);
    unsigned duration=(44100u*240u+bpm/2)/bpm,period=(duration+20479u)/20480u;
    if(period<4)period=4;
    unsigned count=(duration+period-1)/period;assert(period<=9&&count<=20480);
    unsigned consumed=0;
    while(consumed<duration+31){
        unsigned n=duration+31-consumed;if(n>256)n=256;
        while(test_pcm_fill()<n){assert(++loops<15000&&poll_observed()!=NSS_FAILED);station_tick();}
        memset(out,0,sizeof out);test_pcm_mix(out,n);consumed+=n;
        if(consumed==256)assert(!test_pcm_bar_waiting()&&test_pcm_capture_progress()==225);
        assert(poll_observed()!=NSS_FAILED);station_tick();
    }
    assert(!test_pcm_capture_pending()&&test_pcm_clip_revision()==rev+1);
    uint8_t expected[20480],snapshot[20480];
    assert(fseek(ref,(256+256+31)*4,SEEK_SET)==0);
    for(unsigned i=0;i<count;i++){
        unsigned n=duration-i*period;if(n>period)n=period;
        int16_t x[18];int sum=0;assert(fread(x,4,n,ref)==n);
        for(unsigned j=0;j<2*n;j++)sum+=x[j];
        expected[i]=independent_bar_code(sum/(int)(2*n));
    }
    assert(test_pcm_bar_snapshot(snapshot,count,duration,period)&&!memcmp(snapshot,expected,count));
    assert(test_pcm_clip_live()&&test_pcm_bar_begin(120,1)&&test_pcm_bar_waiting());
    while(test_pcm_fill()<256){assert(++loops<15000&&poll_observed()!=NSS_FAILED);station_tick();}
    memset(out,0,sizeof out);test_pcm_mix(out,256);
    assert(test_pcm_capture_progress()==0);
    test_pcm_clock_stop();
    assert(test_pcm_clock_stopped()&&!test_pcm_capture_pending()&&test_pcm_clip_revision()==rev+1);
    assert(test_pcm_bar_snapshot(snapshot,count,duration,period)&&!memcmp(snapshot,expected,count));
    assert(nss_stop(&session,session.epoch)&&test_pcm_clip_clear());
    mdma_radio_level=prior_level;fclose(ref);peer_abort();rpos=wpos;control_len=0;
    printf("real HTTPS-to-sampler BAR %u BPM: exact %u source frames starting at in-block downbeat31, %u independent companded bytes, stopped clock preserves previous take\n",bpm,duration,count);
}
#ifdef MDMA_TEST_PACED_FIXTURE
/* A separate paced fixture: release actual encrypted peer response bytes
 * according to source duration, with a 450ms initial lead and temporary
 * application-delivery pause. Simulated network service advances 1ms;
 * mixer emits exact 256-frame quanta at a rational 44.1k clock. The
 * recovery policy is an explicit peer-side input, not a client change. This is
 * an input model, not measured target time or RF packet loss. */
static int paced_session(const char *refpath,uint32_t days,uint32_t seconds,unsigned stall_ms,unsigned recovery)
{
    assert(recovery<=2);
    FILE *ref=fopen(refpath,"rb");assert(ref);
    assert(!fseek(ref,0,SEEK_END));long size=ftell(ref);assert(size>0&&size%4==0);rewind(ref);
    unsigned total_frames=(unsigned)(size/4),loops=0;
    assert(test_pcm_clip_clear());
    peer_response_allow=1;
    start_session((uint16_t)(49178+stall_ms/100+recovery*20+paced_renew_delay/10),days,seconds);
    while(!requests){assert(++loops<5000&&poll_observed()!=NSS_FAILED);station_tick();}
    assert(server);tcp_nagle_disable(server); /* paced synthetic peer */
    paced_ingress_limit=6;paced_deferred=paced_rejected=paced_route_renewal=0;
    uint32_t started=now,original_learned=session.route.link.learned,refreshed_at=0;
    unsigned original_probes=arp_peer;
    int renewed=0;
    if(paced_renew_delay){
        /* Age only the learned-neighbor timestamp, not TCP/TLS timers.
         * Equivalent cached-route age: 27s, hard expiry 3s later. */
        session.route.link.learned=now-(RL_TTL_MS-RL_MAX_PROBES*RL_PROBE_MS);
        original_learned=session.route.link.learned;
    }
    unsigned due=0,read=0,startup_silence=0,mid_silence=0,final_silence=0,quanta=0;
    const unsigned pause_at=1200,lead_ms=450;
    int complete=1;
    while(session.state!=NSS_DONE){
        if(++loops>=30000){
            fprintf(stderr,"paced %ums mode %u stalled: now=%u allow=%u sent=%u response=%u session=%u tcp=%u pump=%u pipeline=%u decoded=%u http=%u fifo=%zu fill=%u played=%u finished=%u\n",
                stall_ms,recovery,now-started,peer_response_allow,server_sent,response_n,session.state,session.tcp.state,session.tcp.pump.state,
                session.pipeline.state,session.pipeline.decoded,session.ingest.http.state,session.ingest.used,test_pcm_fill(),read,session.pcm_finished);
            complete=0;break;
        }
        unsigned elapsed=now-started,effective=elapsed;
        if(elapsed>=pause_at&&elapsed<pause_at+stall_ms)effective=pause_at;
        else if(stall_ms&&elapsed>=pause_at+stall_ms&&recovery){
            unsigned after=elapsed-pause_at-stall_ms;
            /* Mode 1 resumes at source rate; mode 2 catches up at
             * twice source rate until its original deadline. */
            if(recovery==1)effective=elapsed-stall_ms;
            else if(after<stall_ms)effective=pause_at+2*after;
        }
        /* Bound tiny-record multiplication by releasing 100ms of source
         * bytes per application batch rather than flushing every 1ms. */
        effective=(effective/100)*100;
        uint64_t allowed=(uint64_t)response_n*(effective+lead_ms)*44100u/
                          ((uint64_t)total_frames*1000u);
        if(allowed>response_n)allowed=response_n;
        assert(allowed>=peer_response_allow);
        peer_response_allow=(unsigned)allowed;
        assert(poll_observed()!=NSS_FAILED);
        if(session.state==NSS_DONE)break;
        if(paced_renew_delay&&!renewed&&session.route.link.learned!=original_learned){
            renewed=1;refreshed_at=session.route.link.learned;
        }
        /* Advance the peer by at most four foreground actions per
         * tick. Unlike the burst stress fixture, don't intentionally
         * overflow the six-packet receiver handoff every 1ms. */
        ensure_peer();peer_service(4);station_wire();now+=1;
        due+=441; /* tenths of a frame: exactly 1ms of 44.1k audio */
        while(due>=2560){
            NativePcmReport before,after;
            assert(test_pcm_report(session.pcm,&before)&&before.active);
            int32_t out[512]={0};int16_t wanted[512];
            test_pcm_mix(out,256);
            assert(test_pcm_report(session.pcm,&after)&&after.active);
            unsigned n=after.played-before.played;
            assert(n<=256&&read+n<=total_frames);
            assert(fread(wanted,4,n,ref)==n);
            for(unsigned j=0;j<2*n;j++)assert(out[j]==wanted[j]);
            for(unsigned j=2*n;j<512;j++)assert(out[j]==0);
            read+=n;due-=2560;++quanta;
            if(after.finished)final_silence+=256-n;
            else if(!after.primes)startup_silence+=256-n;
            else mid_silence+=256-n;
        }
    }
    NativePcmReport final;
    assert(test_pcm_report(session.pcm,&final)&&final.played==read&&!final.discarded);
    if(complete){
        assert(final.finished&&!final.active&&final.accepted==total_frames&&read==total_frames);
        assert(fgetc(ref)==EOF&&!ferror(ref)&&!hub_native_active()&&!test_pcm_fill());
    }else{
        assert(final.active&&read<total_frames&&nss_stop(&session,session.epoch));
        assert(!hub_native_active()&&!test_pcm_fill());
    }
    assert(startup_silence&&quanta&&now-started>=pause_at+stall_ms&&
           read+startup_silence+mid_silence+final_silence==quanta*256);
    int qualified=complete;
#ifdef MDMA_NATIVE_CHAIN_RX_LAB
    if(stall_ms<=200
#ifdef MDMA_TEST_RENEW_FAILURE_FIXTURE
       &&!renew_fault_mode
#endif
#ifndef MDMA_NATIVE_EARLY_ARP_LAB
       &&!paced_renew_delay
#endif
      )qualified=complete&&!mid_silence&&!final.underruns&&final.primes==1;
    /* A bounded synthetic shifted-source input need not meet live latency,
     * but should recover within the imposed pause plus one mixer quantum. */
    if(recovery==1)qualified=complete&&mid_silence<=(stall_ms*44100u/1000u)+256u;
#endif

    const char *mode[]={"instant catch-up","shifted source","2x catch-up"};
    printf("paced %ums delivery pause %s (%s): %u exact played, %u startup silent, %u midstream silent, %u final silent, %u primes, %u underruns, %u 256-frame quanta (synthetic clock only)\n",
           stall_ms,mode[recovery],complete?"completed":"incomplete",read,startup_silence,mid_silence,final_silence,final.primes,final.underruns,quanta);
    printf("paced ingress: %u deferrals, %u rejected callbacks, %u route-renewal drops (ARP reply delay %ums)\n",paced_deferred,paced_rejected,paced_route_renewal,paced_renew_delay);
#ifdef MDMA_NATIVE_EARLY_ARP_LAB
    if(paced_renew_delay
#ifdef MDMA_TEST_RENEW_FAILURE_FIXTURE
       &&!renew_fault_mode
#endif
      )qualified=qualified&&!paced_route_renewal&&renewed&&
        arp_peer-original_probes==1&&refreshed_at-original_learned<RL_TTL_MS;
#endif
    if(paced_renew_delay){
        printf("renew witness: %u probe(s), reply %s at age %ums\n",arp_peer-original_probes,
               renewed?"validated":"not observed",renewed?refreshed_at-original_learned:0);
        assert(renewed&&arp_peer>original_probes);
#ifdef MDMA_TEST_RENEW_FAILURE_FIXTURE
        if(renew_fault_mode==1){
            assert(renew_early_attempts==RL_MAX_PROBES&&renew_hard_attempts==1&&renew_changed_replies==1&&
                arp_peer-original_probes==RL_MAX_PROBES+1&&refreshed_at-original_learned>=RL_TTL_MS&&paced_route_renewal);
            printf("early reply loss/changed peer: %u early attempts, %u changed reply, %u hard fallback, original TTL preserved\n",
                renew_early_attempts,renew_changed_replies,renew_hard_attempts);
        }
#endif
    }
    assert(!paced_rejected);paced_ingress_limit=0;
    peer_response_allow=0;
    fclose(ref);peer_abort();rpos=wpos;control_len=0;
    return qualified;
}
#endif
#ifdef MDMA_TEST_RENEW_FAILURE_FIXTURE
/* Real authenticated partial stream, then all renew replies lost. The
 * app remains incomplete intentionally so route expiry cannot be hidden
 * by clean EOF. Production TLS/PCM teardown and explicit retry are used. */
static void renewal_timeout_session(const char *refpath,uint32_t days,uint32_t seconds)
{
    FILE *ref=fopen(refpath,"rb");assert(ref&&test_pcm_clip_clear());
    peer_response_allow=response_n/3;
    start_session(49290,days,seconds);
    unsigned loops=0;
    while(test_pcm_fill()<8192){assert(++loops<10000&&poll_observed()!=NSS_FAILED);station_tick();}
    assert(requests==1&&session.tcp.pump.handshake&&hub_native_active());
    const uint32_t old=session.epoch,old_pcm=session.pcm;
    const unsigned old_reads=entropy_reads;
    StationRetry retry={0};nrr_begin(&retry,fixture_preset.choice,association,old);
    session.route.link.learned=now-RL_REFRESH_MS;
    const uint32_t old_learned=session.route.link.learned,started=now;
    renew_fault_mode=2;renew_early_attempts=renew_hard_attempts=renew_changed_replies=0;
    paced_ingress_limit=6;paced_deferred=paced_rejected=paced_route_renewal=0;
    unsigned due=0,played=0,mid_silent=0;
    while(session.state!=NSS_FAILED){
        assert(now-started<=RL_MAX_PROBES*RL_PROBE_MS*2+10);
        if(poll_observed()==NSS_FAILED)break;
        if(now-old_learned<RL_TTL_MS){
            assert(session.route.state==SR_READY&&session.route.link.learned==old_learned&&
                   !memcmp(session.route.link.peer,gw_mac,6));
        }else {
            const uint8_t zero_mac[6]={0};
            assert(session.route.state==SR_RENEW&&!memcmp(session.route.link.peer,zero_mac,6));
        }
        ensure_peer();peer_service(4);station_wire();++now;
        due+=441;
        while(due>=2560){
            NativePcmReport before,after;int32_t out[512]={0};int16_t want[512];
            assert(test_pcm_report(old_pcm,&before)&&before.active);
            test_pcm_mix(out,256);assert(test_pcm_report(old_pcm,&after)&&after.active);
            unsigned n=after.played-before.played;assert(n<=256&&fread(want,4,n,ref)==n);
            for(unsigned i=0;i<2*n;i++)assert(out[i]==want[i]);
            for(unsigned i=2*n;i<512;i++)assert(out[i]==0);
            played+=n;mid_silent+=256-n;due-=2560;
        }
    }
    StationStatus d;NativePcmReport pcm;
    assert(renew_early_attempts==RL_MAX_PROBES&&renew_hard_attempts==RL_MAX_PROBES&&!renew_changed_replies);
    assert(now-started==2*RL_MAX_PROBES*RL_PROBE_MS&&!paced_rejected&&
           nss_report(&session,old,&d)&&d.error==NSE_ROUTE&&d.route_error==SRE_ARP&&
           !strcmp(nsr_label(&d),"ARP TIMEOUT")&&nrr_transient(&d));
    assert(test_pcm_report(old_pcm,&pcm)&&!pcm.active&&!pcm.finished&&pcm.played==played&&played&&mid_silent&&
           pcm.accepted==pcm.played+pcm.discarded&&!test_pcm_fill()&&!test_pcm_capture_pending()&&
           !session.tcp.wire.pcb&&!session.tcp.wire.held&&!session.ingest.active&&!hub_native_active());
    assert(!nrr_fail(&retry,&d,association,now));
    nrr_enable(&retry,1);
    assert(nrr_fail(&retry,&d,association,now)&&!nrr_due(&retry,association,now+999,1));
    printf("renew timeout: %u early + %u hard probes; exact %u played, %u silent, %u discarded; ARP timeout at %ums, retired PCM/TLS/Hub\n",
           renew_early_attempts,renew_hard_attempts,played,mid_silent,pcm.discarded,now-started);
    fclose(ref);peer_abort();rpos=wpos;control_len=0;
    renew_fault_mode=0;peer_response_allow=0;paced_ingress_limit=0;
    now+=1000;assert(nrr_due(&retry,association,now,nsa_ready(&arm,&provision,association,now)));
    req_at=requests=server_sent=server_closing=server_fin=0;
    assert(nsa_start(&arm,&provision,&session,&lease,association,&ops,&fixture_preset,now)&&
           nrr_started(&retry,association,session.epoch));
    assert(session.epoch!=old&&session.pcm!=old_pcm&&entropy_reads==old_reads+RT_SEED_WORDS&&!nss_stop(&session,old));
    /* Stale old-generation frame cannot seed the new route or stop it. */
    assert(poll_observed()!=NSS_FAILED&&session.route.state==SR_DNS_ARP&&control_len);
    assert(!nss_receive(&session,old,association,now,control_reply,control_len));
    assert(!nss_receive(&session,session.epoch,association-1,now,control_reply,control_len));
    station_tick(); /* same genuine response under the fresh generation */
    for(loops=0;test_pcm_fill()<8192;){assert(++loops<10000&&poll_observed()!=NSS_FAILED);station_tick();}
    ref=fopen(refpath,"rb");assert(ref);int16_t want[512];int32_t out[512]={0};
    assert(fread(want,4,256,ref)==256);fclose(ref);test_pcm_mix(out,256);
    for(unsigned i=0;i<512;i++)assert(out[i]==want[i]);
    assert(nss_stop(&session,session.epoch));nrr_cancel(&retry);peer_abort();rpos=wpos;control_len=0;
    puts("renew timeout retry: disabled gate, explicit due retry creates fresh TLS/entropy/PCM generation, stale frame/association rejected and first 256 frames exact");
}
#endif
static void retry_session(const char *refpath,uint32_t days,uint32_t seconds)
{
    start_session(49164,days,seconds);
    StationRetry retry={0};nrr_enable(&retry,1);nrr_begin(&retry,fixture_preset.choice,association,session.epoch);
    unsigned loops=0;
    while(test_pcm_fill()<8192||session.pipeline.state!=RP_BLOCKED){
        assert(++loops<10000&&poll_observed()!=NSS_FAILED);station_tick();
    }
    uint32_t blocked_at=now;unsigned blocked_frames=session.pipeline.decoder.frames;
    while(now-blocked_at<NSS_MEDIA_STALL_MS+1000){
        assert(poll_observed()!=NSS_FAILED&&session.pipeline.state==RP_BLOCKED&&
               session.pipeline.decoder.frames==blocked_frames);
        station_tick();
    }
    puts("steady-state watchdog: >15s real full PCM backpressure does not fail");
    int32_t out[512]={0};test_pcm_mix(out,256);
    assert(test_pcm_capture()&&test_pcm_capture_pending());
    peer_abort();station_wire();
    for(loops=0;session.state!=NSS_FAILED;){assert(++loops<5000);poll_observed();station_tick();}
    StationStatus d;assert(nss_report(&session,session.epoch,&d)&&d.transport_error==TLE_TCP_RESET&&!test_pcm_fill()&&!test_pcm_capture_pending());
    assert(!strcmp(nsr_label(&d),"CONNECTION RESET"));
    uint32_t old=session.epoch;unsigned reads=entropy_reads;
    assert(nrr_fail(&retry,&d,association,now)&&!nrr_due(&retry,association,now+999,1));
    now+=1000;assert(nrr_due(&retry,association,now,nsa_ready(&arm,&provision,association,now)));
    peer_abort();rpos=wpos;control_len=0;req_at=requests=server_sent=server_closing=server_fin=0;
    assert(nsa_start(&arm,&provision,&session,&lease,association,&ops,&fixture_preset,now)&&nrr_started(&retry,association,session.epoch));
    assert(session.epoch!=old&&entropy_reads==reads+RT_SEED_WORDS&&!nss_stop(&session,old));
    for(loops=0;test_pcm_fill()<8192;){assert(++loops<10000&&poll_observed()!=NSS_FAILED);station_tick();}
    FILE *ref=fopen(refpath,"rb");assert(ref);int16_t want[512];assert(fread(want,4,256,ref)==256);fclose(ref);
    memset(out,0,sizeof out);test_pcm_mix(out,256);
    for(unsigned j=0;j<512;j++)assert(out[j]==want[j]);
    assert(nss_stop(&session,session.epoch));nrr_cancel(&retry);peer_abort();rpos=wpos;control_len=0;
    puts("real station peer reset: bounded due retry creates new TLS/seed/PCM owner, first resumed frames exact, stale capture retired");
}
int main(int argc,char **argv)
{
    assert(argc==7);retry_policy_tests();uint32_t days,seconds;
    StationStats timing;nst_reset(&timing,13);nst_timing(&timing,UINT32_MAX-1,1);
    nst_timing(&timing,8,12);assert(timing.report.polls==2&&timing.report.max_gap_ms==10&&timing.report.max_poll_ms==4);
    nst_ticks(&timing,1,1,UINT32_MAX-150,99);
    assert(timing.report.start_ticks==250);
    nst_ticks(&timing,0,4,UINT32_MAX-95999,0);
    assert(timing.report.max_poll_ticks==96000&&timing.report.polls_over_period==1&&timing.report.tick_samples==1);
    nst_ticks(&timing,0,1,100,230);assert(timing.report.max_poll_ticks==96000&&timing.report.tick_samples==2);
    nst_ticks(&timing,0,178000,0,1);assert(timing.report.tick_invalid==1&&timing.report.tick_samples==2);
    timing.report.polls=UINT32_MAX;nst_timing(&timing,20,22);assert(timing.report.polls==UINT32_MAX);
    assert(sscanf(argv[3],"%u",&days)==1&&sscanf(argv[4],"%u",&seconds)==1);
    FILE *f=fopen(argv[1],"rb");assert(f);static uint8_t bytes[TEST_AUDIO_BYTES];size_t n=fread(bytes,1,sizeof bytes,f);
    assert(n>20000&&n<sizeof bytes&&feof(f));fclose(f);
    prepare_response(bytes,n);
    wifi_ip_init(&lease,sta_mac,ap_mac,0);lease.ip=LOCAL;lease.netmask=route.mask;lease.gw=GATEWAY;
    lease.dns=DNS_LOCAL;lease.protect=1;lease.dhcp_state=WIFI_IP_DHCP_BOUND;
    wifi_ip_arp_learn(&lease,GATEWAY,ap_mac); /* poisoned generic cache must be ignored */
    const char url[]=FIXTURE_URL;
    assert(!nsp_begin(&provision,&session,&lease,association,1,&ops,url,sizeof url-1,TAs,TAs_NUM,boot,now)&&provision.error==NSP_CLOCK&&!entropy_reads);
    assert(nsp_clock(&provision,&session,1,boot,days,seconds,now));
    assert(!nsp_begin(&provision,&session,&lease,association,1,&ops,url,sizeof url-1,TAs,TAs_NUM,boot,now)&&provision.error==NSP_ENTROPY&&!entropy_reads);
    assert(nsp_source(&provision,&session,1,fixture_word,0));
    br_x509_trust_anchor bad=TAs[0];bad.flags=0;
    assert(!nsp_begin(&provision,&session,&lease,association,1,&ops,url,sizeof url-1,&bad,1,boot,now)&&
        provision.error==NSP_SESSION&&!entropy_reads&&!session.pcm_owned);
    for(unsigned i=0;i<NSC_COUNT;i++){
        const NativePreset *preset=nsc_by_index(i);StationEndpoint e;
        assert(nsu_parse(&e,preset->url,strlen(preset->url))==NSU_OK);
        assert(nt_request(&session.tcp.wire,e.host,e.path));
        /* Preset metadata alone cannot qualify the physical RX path.
         * Reject before any network/audio/source read. */
        assert(!nsp_begin(&provision,&session,&lease,association,0,&ops,preset->url,strlen(preset->url),TAs,TAs_NUM,boot,now)&&
            provision.error==NSP_SESSION&&!entropy_reads&&!hub_native_active()&&!session.pcm_owned);
    }
    assert(!nsp_begin(&provision,&session,&lease,association,0,&ops,url,sizeof url-1,TAs,TAs_NUM,boot,now)&&provision.error==NSP_SESSION&&!entropy_reads);
    assert(!nsp_begin(&provision,&session,&lease,association,1,&ops,"http://radio.fixture",19,TAs,TAs_NUM,boot,now)&&provision.error==NSP_URL&&!entropy_reads);
    entropy_mode=1;
    assert(!nsp_begin(&provision,&session,&lease,association,1,&ops,url,sizeof url-1,TAs,TAs_NUM,boot,now)&&provision.error==NSP_ENTROPY&&provision.health.fault);
    unsigned reads=entropy_reads;entropy_mode=0;
    assert(!nsp_begin(&provision,&session,&lease,association,1,&ops,url,sizeof url-1,TAs,TAs_NUM,boot,now)&&entropy_reads==reads);
    assert(nsp_source(&provision,&session,1,fixture_word,0));
    session_audio(argv[2],days,seconds);ui_retune(days,seconds);lease_loss(days,seconds);
    assert(!nsp_begin(&provision,&session,&lease,association,1,&ops,url,sizeof url-1,TAs,TAs_NUM,boot,now)&&provision.error==NSP_CLOCK);
    puts("explicit UTC/entropy provisioner: missing source, latched fault, invalid address, active reconfiguration, expiry retired owner; no fallback");
    assert(!hub_native_active());
    /* Real certificate rejection must survive cleanup in the UI-facing report. */
    assert(nsp_clock(&provision,&session,1,boot,days,seconds,now));
    const char wrong[]="https://wrong.fixture" FIXTURE_PATH;
    req_at=requests=server_sent=server_closing=server_fin=0;
    assert(nsp_begin(&provision,&session,&lease,association,1,&ops,wrong,sizeof wrong-1,TAs,TAs_NUM,boot,now));
    for(unsigned loops=0;session.state!=NSS_FAILED;){
        assert(++loops<5000);poll_observed();station_tick();
    }
    StationStatus report;
    assert(nss_report(&session,session.epoch,&report)&&report.phase==NSD_FAILED&&report.error==NSE_TLS&&
        report.transport_error==TLE_TLS&&report.tls_error!=0&&!requests&&!test_pcm_fill()&&!hub_native_active());
    assert(report.tls_error==BR_ERR_X509_BAD_SERVER_NAME&&!strcmp(nsr_label(&report),"CERT NAME MISMATCH"));
    printf("station report retained BearSSL certificate error %d after cleanup\n",report.tls_error);
    peer_abort();rpos=wpos;
    short_session(argv[5],argv[6],days,seconds);redirect_session(days,seconds);
    first_audio_deadline(days,seconds);
    prepare_response(bytes,n);prebuffer_deadline(bytes,days,seconds);media_stall(bytes,days,seconds);retry_session(argv[2],days,seconds);
    capture_session(argv[2],days,seconds);
    capture_bar_session(argv[2],days,seconds,240);
    capture_bar_session(argv[2],days,seconds,97);
#ifdef MDMA_TEST_PACED_FIXTURE
    int paced_ok=1;
    paced_ok &= paced_session(argv[2],days,seconds,0,0);
    paced_ok &= paced_session(argv[2],days,seconds,200,0);
    for(unsigned pause=100;pause<=500;pause+=100){
        if(pause!=200) paced_ok &= paced_session(argv[2],days,seconds,pause,0);
        paced_ok &= paced_session(argv[2],days,seconds,pause,1);
    }
    paced_ok &= paced_session(argv[2],days,seconds,1000,0);
    paced_ok &= paced_session(argv[2],days,seconds,1000,1);
    paced_ok &= paced_session(argv[2],days,seconds,1000,2);
#ifdef MDMA_TEST_RENEW_FIXTURE
    for(paced_renew_delay=100;paced_renew_delay<=500;paced_renew_delay+=200)
        paced_ok &= paced_session(argv[2],days,seconds,0,0);
    paced_renew_delay=0;
#endif
#ifdef MDMA_TEST_RENEW_FAILURE_FIXTURE
    paced_renew_delay=300;renew_fault_mode=1;
    renew_early_attempts=renew_hard_attempts=renew_changed_replies=0;
    paced_ok &= paced_session(argv[2],days,seconds,0,0);
    paced_renew_delay=renew_fault_mode=0;
    renewal_timeout_session(argv[2],days,seconds);
#endif
#endif
#ifdef MDMA_NATIVE_ISOLATED_BENCH
    isolated_route_reject(days,seconds);
#endif
    if(listener)tcp_close(listener);
    #ifdef MDMA_NATIVE_ONLY_LAB
    assert(hub_open(LOCAL)<0&&!hub_active());
#else
    assert(hub_open(LOCAL)==0);
#endif
    hub_close();
#ifdef MDMA_TEST_PACED_FIXTURE
    return paced_ok?0:1; /* incomplete transport or broken short-pause regression is not a pass */
#endif
}

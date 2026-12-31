/* SPDX-License-Identifier: GPL-3.0-only
 * Opt-in experimental actual station hookup. Included ONLY in the network
 * driver unity after wifi_own.c and shared PCM owner definitions. The lab
 * dependency headers and TLS library must be explicitly supplied by the
 * diagnostic target link. No shipping UI invokes the provisioned start.
 */
#ifndef MDMA_NATIVE_STATION_DRIVER_H
#define MDMA_NATIVE_STATION_DRIVER_H
#if !defined(MDMA_NATIVE_TCP_LAB) || !defined(MDMA_NATIVE_RADIO_LAB)
#error Native station requires exclusive TCP and PCM lab gates
#endif
#define MDMA_NATIVE_NO_REDIRECT_LOCATION 1
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_ONLY_MP3
#define MINIMP3_NO_SIMD
#ifndef MINIMP3_RADIO_SYNTH_CHUNK
#define MINIMP3_RADIO_SYNTH_CHUNK 6
#endif
#if MINIMP3_RADIO_SYNTH_CHUNK != 2 && MINIMP3_RADIO_SYNTH_CHUNK != 6
#error Native station only qualifies 2- or 6-band synthesis windows
#endif
#define MINIMP3_RADIO_FRAME_LIMIT 1441
#define MINIMP3_RADIO_EXACT_FRAME 1
#include "station_provision.h"
#include "station_catalog.h"
_Static_assert(NSC_COUNT==NUI_COUNT,"native station catalog and picker must agree");
#include "station_arm.h"
#include "station_retry.h"
#include "station_reason.h"
#if defined(MDMA_NATIVE_RX_BENCH) && defined(MDMA_NATIVE_RNG_BENCH)
#error Separate RX and RNG bench diagnostics
#endif
#ifdef MDMA_NATIVE_RX_BENCH
#include "rx_layout_screen.h"
static RxLayoutScreen native_rx_screen __attribute__((section(".pool"),aligned(4)));
#endif
#ifdef MDMA_NATIVE_RNG_BENCH
#include "rng_screen.h"
static RngScreen native_rng_screen __attribute__((section(".pool"),aligned(4)));
#endif

static NativeStationSession native_session __attribute__((section(".pool"),aligned(4)));
static StationProvision native_provision __attribute__((section(".pool"),aligned(4)));
static StationRetry native_retry;
static StationArm native_arm __attribute__((section(".pool"),aligned(4)));
static uint32_t native_association, native_poll_at,native_clock_at;
static uint8_t native_rx_wcid;
static unsigned native_poll_valid;

/* Called only from pinned driver hooks. No cleanup or crypto here, since
 * the caller may be inside driver RX. A new association, even with the
 * same MAC/lease, invalidates the previous foreground session. */
static void mdma_native_association_changed(void)
{
    if(++native_association==0)++native_association;
    nsa_revoke(&native_arm);nrr_cancel(&native_retry);
    native_provision.clock.valid=0; /* new association must explicitly re-anchor */
#ifdef MDMA_NATIVE_RX_BENCH
    rxb_service(&native_rx_screen,0,plat_ms());
#endif
#ifdef MDMA_NATIVE_RNG_BENCH
    rbs_abort(&native_rng_screen,plat_ms());
#endif
}
static void mdma_native_rx_metadata(uint8_t wcid){native_rx_wcid=wcid;}
static int mdma_native_running(void)
{return native_session.state==NSS_ROUTE||native_session.state==NSS_STREAM;}

static uint8_t *mdma_native_tx_buffer(void *ctx,size_t *cap)
{
    (void)ctx;
    if(!wl.on||wl.lost||!wl.ip.ip)return 0;
    *cap=sizeof wifi_txb-FM1_WIFI_TX_HDR-6u;
    return own_frame();
}
static int mdma_native_tx_frame(void *ctx,size_t n)
{
    (void)ctx;
    if(!wl.on||wl.lost||!wl.ip.ip||n>sizeof wifi_txb-FM1_WIFI_TX_HDR-6u)return -1;
    memset(own_frame()+n,0,6);
    uint32_t before=wl.n_tx_err;wl_send((uint32_t)n);
    return wl.n_tx_err==before?0:-1;
}
static uint32_t mdma_native_pcm_begin(void *ctx){(void)ctx;return native_radio_begin();}
static int mdma_native_pcm_write(void *ctx,uint32_t epoch,const uint8_t *p,uint32_t n)
{(void)ctx;return native_radio_write(epoch,p,n);}
static int mdma_native_pcm_finish(void *ctx,uint32_t epoch){(void)ctx;return native_radio_finish(epoch);}
static int mdma_native_pcm_stop(void *ctx,uint32_t epoch){(void)ctx;return native_radio_stop(epoch);}
static unsigned mdma_native_pcm_fill(void *ctx){(void)ctx;return write_at-read_at;}

/* Only a future qualified provisioner may call this. The currently shipped
 * firmware does not establish trustworthy UTC, proven hardware entropy
 * or verified CCMP integrity/replay behavior. No normal UI path calls it.
 * A protected bit and WCID are necessary checks, not proof of MIC validity. */
static int mdma_native_wifi_ready(void);
int mdma_native_lab_clock(int qualified,uint32_t boot,uint32_t days,uint32_t seconds)
{
    if(mdma_native_running())return 0;
    nsa_revoke(&native_arm);native_clock_at=plat_ms();
    if(!mdma_native_wifi_ready()){native_provision.clock.valid=0;return 0;}
    return nsp_clock(&native_provision,&native_session,qualified,boot,days,seconds,native_clock_at);
}
int mdma_native_lab_clock_utc(int qualified,uint32_t boot,unsigned year,unsigned month,unsigned date,
        unsigned hour,unsigned minute,unsigned second)
{
    if(mdma_native_running())return 0;
    nsa_revoke(&native_arm);native_clock_at=plat_ms();
    if(!mdma_native_wifi_ready()){native_provision.clock.valid=0;return 0;}
    return rt_clock_anchor_utc(&native_provision.clock,qualified,boot,year,month,date,hour,minute,second,native_clock_at);
}
int mdma_native_lab_entropy(int qualified,RadioWordSource source,void *ctx)
{
#ifdef MDMA_NATIVE_RX_BENCH
    if(native_rx_screen.report.state==RXB_RUNNING)return 0;
#endif
#ifdef MDMA_NATIVE_RNG_BENCH
    if(native_rng_screen.report.state==RBS_RUNNING)return 0;
#endif
    if(!mdma_native_running())nsa_revoke(&native_arm);
    return nsp_source(&native_provision,&native_session,qualified,source,ctx);
}
static const NativeStationOps native_ops={mdma_native_tx_buffer,mdma_native_tx_frame,
    mdma_native_pcm_begin,mdma_native_pcm_write,mdma_native_pcm_finish,mdma_native_pcm_stop,mdma_native_pcm_fill,0};
static int mdma_native_wifi_ready(void)
{return wl.on&&!wl.lost&&wl.ip.ip&&native_association&&plat_wifi_state()==WIFI_CONNECTED;}
int mdma_native_lab_begin(int qualified_rx,const char *url,size_t url_n,
        const br_x509_trust_anchor *anchors,size_t count,uint32_t boot)
{
#ifdef MDMA_NATIVE_RX_BENCH
    if(native_rx_screen.report.state==RXB_RUNNING)return 0;
#endif
#ifdef MDMA_NATIVE_RNG_BENCH
    if(native_rng_screen.report.state==RBS_RUNNING)return 0;
#endif
#ifdef MDMA_NATIVE_ISOLATED_BENCH
    if(!nsc_fixture_url(url,url_n))return 0;
#endif
    if(!mdma_native_wifi_ready())return 0;
    nrr_cancel(&native_retry);
    uint32_t ms=plat_ms(),ticks=plat_ticks24();
    if(!nsp_begin(&native_provision,&native_session,&wl.ip,native_association,qualified_rx,&native_ops,url,url_n,
        anchors,count,boot,ms))return 0;
    uint32_t ended=plat_ticks24();
    nst_ticks(&native_session.stats,1,plat_ms()-ms,ticks,ended);
    native_poll_valid=0;
    return 1;
}
/* Local-only future selector seam; not called by current shipping UI.
 * Browser, backup, search and stop are deliberately not station choices.
 * Explicit caller-provisioned trust still required for every start. */
const char *mdma_native_lab_label(unsigned choice)
{
    const NativePreset *p=nsc_by_choice(choice);return p?p->label:0;
}
int mdma_native_lab_select(unsigned choice,int qualified_rx,
        const br_x509_trust_anchor *anchors,size_t count,uint32_t boot)
{
    const NativePreset *p=nsc_by_choice(choice);
    if(!p||!mdma_native_lab_begin(qualified_rx,p->url,strlen(p->url),anchors,count,boot))return 0;
    native_session.stats.report.preset=choice;return 1;
}
int mdma_native_lab_stop(uint32_t epoch)
{
    if(epoch&&epoch==native_session.epoch)nrr_cancel(&native_retry);
    return mdma_native_running()&&nss_stop(&native_session,epoch);
}
/* The normal picker cannot set this arm. Only independently qualified
 * lab provisioning may grant it for the present Wi-Fi association. */
int mdma_native_lab_arm(int qualified_rx,const br_x509_trust_anchor *anchors,size_t count,uint32_t boot)
{
#ifdef MDMA_NATIVE_RX_BENCH
    if(native_rx_screen.report.state==RXB_RUNNING)return 0;
#endif
#ifdef MDMA_NATIVE_RNG_BENCH
    if(native_rng_screen.report.state==RBS_RUNNING)return 0;
#endif
    if(!mdma_native_wifi_ready())return 0;
    return nsa_arm(&native_arm,&native_provision,&native_session,native_association,qualified_rx,anchors,count,boot,plat_ms());
}
int mdma_native_ui_running(void){return mdma_native_running();}
int mdma_native_ui_capture_ready(void)
{
    return native_session.state==NSS_STREAM&&native_session.pcm_owned&&
           native_radio_capture_ready(native_session.pcm);
}
unsigned mdma_native_ui_phase(void){return native_session.stats.report.phase;}
const char *mdma_native_ui_reason(void){return nsr_label(&native_session.stats.report);}
unsigned mdma_native_ui_current(void){return native_session.stats.report.preset;}
unsigned mdma_native_ui_choice_at(unsigned index)
{
    const NativePreset *p=nsc_by_index(index);return p?p->choice:HUB_COUNT;
}
int mdma_native_ui_ready(void)
{return mdma_native_wifi_ready()&&nsa_ready(&native_arm,&native_provision,native_association,plat_ms());}
int mdma_native_ui_retry_on(void){return native_retry.enabled;}
int mdma_native_ui_retry_pending(void){return native_retry.pending;}
void mdma_native_ui_retry_toggle(void){nrr_enable(&native_retry,!native_retry.enabled);}
int mdma_native_ui_stop(void)
{
    nrr_cancel(&native_retry);return mdma_native_lab_stop(native_session.epoch);
}
int mdma_native_ui_select(unsigned choice)
{
    if(!mdma_native_wifi_ready()||!nsc_by_choice(choice))return 0;
    if(native_retry.pending)nrr_cancel(&native_retry);
    uint32_t ms=plat_ms(),ticks=plat_ticks24(),old=native_session.epoch;
    if(!nsa_start(&native_arm,&native_provision,&native_session,&wl.ip,native_association,&native_ops,nsc_by_choice(choice),ms))return 0;
    if(native_session.epoch!=old){
        uint32_t ended=plat_ticks24();nst_ticks(&native_session.stats,1,plat_ms()-ms,ticks,ended);
        native_poll_valid=0;nrr_begin(&native_retry,choice,native_association,native_session.epoch);
    }
    return 1;
}
#ifdef MDMA_NATIVE_RNG_BENCH
static int mdma_native_rng_sample(void *ctx,uint32_t *word)
{
    (void)ctx;uint8_t raw[4];mdma_radio_random(raw,4);
    *word=(uint32_t)raw[0]|((uint32_t)raw[1]<<8)|((uint32_t)raw[2]<<16)|((uint32_t)raw[3]<<24);
    rt_wipe(raw,sizeof raw);return 1; /* read availability, not qualified entropy */
}
int mdma_native_lab_rng_begin(unsigned words)
{
    if(!mdma_native_wifi_ready()||mdma_native_running()||hub_active()||listening||native_arm.association||native_provision.source)return 0;
    return rbs_begin(&native_rng_screen,native_association,words,plat_ms());
}
void mdma_native_lab_rng_cancel(void){rbs_abort(&native_rng_screen,plat_ms());}
int mdma_native_lab_rng_report(RngScreenReport *out)
{
    if(!out)return 0;
    *out=native_rng_screen.report;return 1; /* counters only */
}
#endif
#ifdef MDMA_NATIVE_RX_BENCH
static void mdma_native_rx_observe(const uint8_t *fr,uint32_t n,uint32_t mpdu)
{
    if(native_rx_screen.report.state!=RXB_RUNNING)return;
    uint32_t now=plat_ms();
    if(hub_active()||listening||native_arm.association||native_provision.source)
        rxb_service(&native_rx_screen,0,now);
    else rxb_observe(&native_rx_screen,native_association,now,fr,n,mpdu);
}
int mdma_native_lab_rx_begin(unsigned count)
{
    if(!mdma_native_wifi_ready()||mdma_native_running()||hub_active()||listening||native_arm.association||native_provision.source)return 0;
    return rxb_begin(&native_rx_screen,native_association,count,plat_ms());
}
void mdma_native_lab_rx_cancel(void){rxb_service(&native_rx_screen,0,plat_ms());}
int mdma_native_lab_rx_report(RxLayoutReport *out)
{
    if(!out)return 0;
    rxb_report(&native_rx_screen,out);return 1;
}
#endif
/* Existing mdma_hub_frame hook runs within the receive stack. Only admit
 * data frames from the current keyed station WCID; route layer additionally
 * checks addresses, FromDS and tuple. Unclaimed traffic follows legacy
 * DHCP/ARP/EAPOL/browser paths. No TLS, send or decoder here. */
static int mdma_native_frame(const uint8_t *f,uint32_t n)
{
    if(!mdma_native_running()||!wl.on||wl.lost||!nss_frame_eligible(native_rx_wcid,f,n))return 0;
    return nss_receive(&native_session,native_session.epoch,native_association,plat_ms(),f,n);
}
/* At most once per 4 ms across idle/service callers, except fail closed
 * promptly after owner/association loss. Budgets are action counts only,
 * not measured target execution deadlines. */
static void mdma_native_service(void)
{
    if(!mdma_native_running()){
#ifdef MDMA_NATIVE_RX_BENCH
        if(native_rx_screen.report.state==RXB_RUNNING){
            uint32_t assoc=mdma_native_wifi_ready()&&!hub_active()&&!listening&&!native_arm.association&&!native_provision.source?native_association:0;
            rxb_service(&native_rx_screen,assoc,plat_ms());
        }
#endif
#ifdef MDMA_NATIVE_RNG_BENCH
        if(native_rng_screen.report.state==RBS_RUNNING){
            if(!mdma_native_wifi_ready()||hub_active()||listening||native_arm.association||native_provision.source)
                rbs_abort(&native_rng_screen,plat_ms());
            else rbs_poll(&native_rng_screen,native_association,plat_ms(),mdma_native_rng_sample,0);
        }
#endif
        /* Keep boot-local UTC age/rollback observed on idle Wi-Fi; never
         * accept an anchor hidden by a complete 49-day counter wrap. */
        if(native_provision.clock.valid){
            uint32_t now=plat_ms();
            if(!mdma_native_wifi_ready()){native_provision.clock.valid=0;nsa_revoke(&native_arm);}
            else if(now-native_clock_at>=1000u){
                uint32_t days,seconds;native_clock_at=now;
                if(!rt_clock_get(&native_provision.clock,native_provision.clock.boot,now,&days,&seconds))nsa_revoke(&native_arm);
            }
        }
        if(native_retry.pending){
            uint32_t now=plat_ms();
            if(nrr_due(&native_retry,native_association,now,mdma_native_ui_ready())){
                uint32_t ticks=plat_ticks24();
                if(nsa_start(&native_arm,&native_provision,&native_session,&wl.ip,native_association,&native_ops,
                             nsc_by_choice(native_retry.choice),now)&&nrr_started(&native_retry,native_association,native_session.epoch)){
                    uint32_t ended=plat_ticks24();nst_ticks(&native_session.stats,1,plat_ms()-now,ticks,ended);native_poll_valid=0;
                }else nrr_cancel(&native_retry);
            }
        }
        return;
    }
    if(listening!=3){nrr_cancel(&native_retry);nss_stop(&native_session,native_session.epoch);return;}
    uint32_t now=plat_ms();
    int valid=wl.on&&!wl.lost&&wl.ip.ip&&native_association==native_session.association;
    if(valid&&native_poll_valid&&now-native_poll_at<4u)return;
    native_poll_valid=1;native_poll_at=now;
    /* Static boot identity was explicitly provisioned during this same run.
     * All state is zeroed on a device reboot, no persisted/stale anchor. */
    uint32_t ticks=plat_ticks24();
    nsp_poll(&native_provision,&native_session,valid?&wl.ip:0,native_association,
        native_provision.clock.boot,now,4,2);
    uint32_t ended=plat_ticks24(),end_ms=plat_ms();
    nss_observe(&native_session,now,end_ms);
    nst_ticks(&native_session.stats,0,end_ms-now,ticks,ended);
    if(native_session.state==NSS_FAILED)nrr_fail(&native_retry,&native_session.stats.report,native_association,end_ms);
    else if(native_session.state==NSS_DONE)nrr_cancel(&native_retry);
}
static void mdma_native_stop_current(void)
{
    nsa_revoke(&native_arm);nrr_cancel(&native_retry);native_provision.clock.valid=0;
#ifdef MDMA_NATIVE_RX_BENCH
    rxb_service(&native_rx_screen,0,plat_ms());
#endif
#ifdef MDMA_NATIVE_RNG_BENCH
    rbs_abort(&native_rng_screen,plat_ms());
#endif
    if(mdma_native_running())nss_stop(&native_session,native_session.epoch);
}
unsigned mdma_native_lab_status(void){return native_session.state;}
unsigned mdma_native_lab_error(void){return native_session.error;}
int mdma_native_lab_pcm_report(uint32_t station_epoch,NativePcmReport *out)
{
    if(!station_epoch||station_epoch!=native_session.stats.report.epoch)return 0;
    return native_radio_report(native_session.pcm,out);
}
unsigned mdma_native_lab_provision_error(void){return native_provision.error;}
uint32_t mdma_native_lab_epoch(void){return native_session.stats.report.epoch;}
int mdma_native_lab_report(uint32_t epoch,StationStatus *out)
{return nss_report(&native_session,epoch,out);}
#ifdef MDMA_NATIVE_STACK_LAB
#include "stack_watermark.h"
/* Explicit foreground diagnostic only, no scan inside scheduled poll/ISR.
 * Stack paint is inserted only by the exact diagnostic link script.
 * Read-only scan includes its own caller frames; IRQ writes may race
 * supervisor observations. Neither result is a measured stack peak. */
int mdma_native_lab_stack(StackWatermark *user,StackWatermark *supervisor)
{
    extern uint32_t _ustack_lo[],_ustack_top[],_sstack_lo[],_sstack_top[];
    if(!user||!supervisor||user==supervisor)return 0;
    return nsw_measure(_ustack_lo,((uintptr_t)_ustack_top-(uintptr_t)_ustack_lo)/4u,
        (uint32_t)(uintptr_t)_ustack_lo,user)&&
        nsw_measure(_sstack_lo,((uintptr_t)_sstack_top-(uintptr_t)_sstack_lo)/4u,
        (uint32_t)(uintptr_t)_sstack_lo,supervisor);
}
#endif
#endif

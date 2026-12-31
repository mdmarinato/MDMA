/* SPDX-License-Identifier: GPL-3.0-only
 * Real authenticated TLS -> HTTP -> decoder -> native mixer/capture owner.
 * Host loopback only. Generated nonmusical MP3 test signal. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <poll.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_ONLY_MP3
#define MINIMP3_NO_SIMD
#include "pcm_pipeline.h"
#include "tls_pump.h"
#include "anchors.h"
uint32_t test_pcm_begin(void);
unsigned test_pcm_fill(void);
int test_pcm_write(void *,uint32_t,const uint8_t *,uint32_t);
int test_pcm_stop(uint32_t);
void test_pcm_mix(int32_t *,unsigned);
int test_pcm_capture(void);
int test_pcm_capture_pending(void);

static br_ssl_client_context client;
static br_x509_minimal_context validator;
static uint8_t buffer[BR_SSL_BUFSIZE_MONO];
static RadioIngest ingest;
static RadioTlsPump pump;
static RadioPipeline pipeline;
static unsigned retired,retired_fill,retired_capture;
static void retire(void *ctx,uint32_t epoch)
{
    (void)ctx;++retired;retired_fill=test_pcm_fill();retired_capture=test_pcm_capture_pending();
    rp_stop_ingest(&pipeline);assert(test_pcm_stop(epoch));
}
static int writer(void *ctx,const uint8_t *data,size_t n)
{
    if(n>91)n=91;
    ssize_t got=write(*(int *)ctx,data,n);
    if(got<0&&(errno==EINTR||errno==EAGAIN||errno==EWOULDBLOCK))return 0;
    return got>0?(int)got:-1;
}
int main(int argc,char **argv)
{
    assert(argc==7);
    unsigned port=(unsigned)strtoul(argv[1],0,10),days=(unsigned)strtoul(argv[2],0,10);
    unsigned seconds=(unsigned)strtoul(argv[3],0,10);size_t cap=strtoul(argv[4],0,10);
    int expected=atoi(argv[5]);
    uint8_t seed[32];FILE *f=fopen("/dev/urandom","rb");assert(f&&fread(seed,1,32,f)==32);fclose(f);
    assert(radio_tls_begin(&client,&validator,TAs,TAs_NUM,buffer,cap,"radio.fixture",1,days,seconds,1,seed,sizeof seed));
    memset(seed,0,sizeof seed);
    FILE *ref=fopen(argv[6],"rb");assert(ref);
    signal(SIGPIPE,SIG_IGN);
    int fd=socket(AF_INET,SOCK_STREAM,0);assert(fd>=0&&port&&port<=65535);
    struct sockaddr_in addr={.sin_family=AF_INET,.sin_port=htons((uint16_t)port),.sin_addr={.s_addr=htonl(INADDR_LOOPBACK)}};
    assert(connect(fd,(struct sockaddr *)&addr,sizeof addr)==0);
    assert(fcntl(fd,F_SETFL,fcntl(fd,F_GETFL,0)|O_NONBLOCK)==0);
    const uint8_t request[]="GET /fixture HTTP/1.1\r\nHost: radio.fixture\r\nConnection: close\r\n\r\n";
    uint32_t epoch=ri_begin(&ingest),pcm=test_pcm_begin();assert(pcm);
    assert(rp_begin_ingest(&pipeline,&ingest,epoch,pcm,test_pcm_write,0));
    assert(tlp_begin(&pump,&client.eng,&ingest,epoch,pcm,request,sizeof request-1,retire,0));
    uint8_t wire[313];size_t at=0,have=0;unsigned steps=0,total=0,blocked=0,full=0,started=0,armed=0;
    for(steps=0;steps<250000;steps++){
        int state=tlp_service(&pump,epoch,writer,&fd);
        if(state==TLP_ERROR)break;
        int res=rp_service_ingest(&pipeline,&ingest,state==TLP_DONE,16);
        assert(res!=RP_ERROR);
        blocked+=(res==RP_BLOCKED);full+=(ingest.used==RI_CAP);
        unsigned fill=test_pcm_fill();
        if(expected&&fill>=8192&&!armed){
            /* Prime the actual mixer, then arm capture on its live owner. */
            int32_t out[512]={0};int16_t want[512];
            assert(fread(want,4,256,ref)==256);test_pcm_mix(out,256);
            for(unsigned i=0;i<512;i++)assert(out[i]==want[i]);
            total+=256;
            assert(test_pcm_capture());assert(test_pcm_capture_pending());armed=1;
        }
        /* Force the two buffers full before beginning normal playback.
         * Failure case deliberately holds the old real ring/capture. */
        if(!expected&&!started&&blocked&&full)started=1;
        if(!expected&&started&&(fill>=4096||res==RP_DONE)){
            unsigned n=fill>256?256:fill;
            if(n){
                int32_t out[512]={0};int16_t want[512];
                assert(fread(want,4,n,ref)==n);
                test_pcm_mix(out,n);
                for(unsigned i=0;i<2*n;i++)assert(out[i]==want[i]);
                total+=n;
            }
        }
        if(state==TLP_DONE&&res==RP_DONE&&!test_pcm_fill())break;
        if(at<have){
            at+=tlp_feed(&pump,epoch,wire+at,have-at);
        }else if(state!=TLP_DONE&&(br_ssl_engine_current_state(&client.eng)&BR_SSL_RECVREC)){
            ssize_t n=read(fd,wire,sizeof wire);
            if(n>0){have=(size_t)n;at=0;}
            else if(n==0){tlp_transport_eof(&pump,epoch);if(pump.state==TLP_ERROR)break;}
            else if(errno==EINTR||errno==EAGAIN||errno==EWOULDBLOCK){struct pollfd pf={fd,POLLIN,0};(void)poll(&pf,1,1);}
            else{tlp_transport_eof(&pump,epoch);break;}
        }
    }
    assert(steps<250000);
    if(expected){
        assert(pump.state==TLP_ERROR&&pump.error==TLE_RECORD_SIZE&&pump.handshake&&armed);
        assert(retired==1&&retired_fill>=4096&&retired_capture&&!test_pcm_capture_pending()&&!test_pcm_fill()&&!ingest.active);
        uint32_t next=ri_begin(&ingest),next_pcm=test_pcm_begin();assert(next!=epoch&&next_pcm&&next_pcm!=pcm);
        assert(!tlp_feed(&pump,epoch,wire,1)&&tlp_stop(&pump,epoch));
        assert(ingest.active&&ingest.epoch==next&&!test_pcm_fill()&&retired==1);
        uint8_t pair[4]={1,0,2,0};assert(test_pcm_write(0,next_pcm,pair,4)==1&&test_pcm_fill()==1);
        assert(test_pcm_stop(next_pcm));
        printf("late TLS incompatibility: retired real PCM %u frames + capture, replacement preserved\n",retired_fill);
    }else{
        assert(pump.state==TLP_DONE&&pipeline.state==RP_DONE&&total>100000&&blocked&&full&&fgetc(ref)==EOF&&!ferror(ref));
        assert(tlp_stop(&pump,epoch)&&retired==1);
        printf("authenticated TLS -> actual mixer: %u exact stereo frames; %u blocked steps, %u full ingest steps\n",total,blocked,full);
    }
    fclose(ref);close(fd);return 0;
}

/* SPDX-License-Identifier: GPL-3.0-only
 * Host socket only on loopback, deterministic nonmusic ciphertext/HTTP
 * fixture. Exercise real BearSSL nonblocking state and compressed ring. */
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
#include "tls_pump.h"
#include "anchors.h"

static br_ssl_client_context client;
static br_x509_minimal_context validator;
static uint8_t buffer[BR_SSL_BUFSIZE_MONO];
static RadioIngest ingest;
static RadioTlsPump pump;
static unsigned retires,old_pcm=55,pcm_owner=55,writes,blocked;
static void retire(void *ctx,uint32_t epoch)
{(void)ctx;++retires;if(pcm_owner==epoch)pcm_owner=0;}
static int writer(void *ctx,const uint8_t *data,size_t n)
{
    int fd=*(int *)ctx;
    if(++writes%5==0){++blocked;return 0;}
    if(n>73)n=73;
    ssize_t got=write(fd,data,n);
    if(got<0&&(errno==EINTR||errno==EAGAIN||errno==EWOULDBLOCK)){++blocked;return 0;}
    return got>0?(int)got:-1;
}
int main(int argc,char **argv)
{
    assert(argc==7);
    unsigned port=(unsigned)strtoul(argv[1],0,10),days=(unsigned)strtoul(argv[3],0,10);
    unsigned seconds=(unsigned)strtoul(argv[4],0,10);
    size_t cap=strtoul(argv[5],0,10);int expected=atoi(argv[6]);
    uint8_t seed[32];FILE *f=fopen("/dev/urandom","rb");assert(f&&fread(seed,1,32,f)==32);fclose(f);
    assert(radio_tls_begin(&client,&validator,TAs,TAs_NUM,buffer,cap,argv[2],1,days,seconds,1,seed,sizeof seed));
    memset(seed,0,sizeof seed);
    signal(SIGPIPE,SIG_IGN);
    int fd=socket(AF_INET,SOCK_STREAM,0);assert(fd>=0&&port&&port<=65535);
    struct sockaddr_in addr={.sin_family=AF_INET,.sin_port=htons((uint16_t)port),.sin_addr={.s_addr=htonl(INADDR_LOOPBACK)}};
    assert(connect(fd,(struct sockaddr *)&addr,sizeof addr)==0);
    assert(fcntl(fd,F_SETFL,fcntl(fd,F_GETFL,0)|O_NONBLOCK)==0);
    const uint8_t request[]="GET /fixture HTTP/1.1\r\nHost: radio.fixture\r\nConnection: close\r\n\r\n";
    uint32_t epoch=ri_begin(&ingest);
    assert(tlp_begin(&pump,&client.eng,&ingest,epoch,old_pcm,request,sizeof request-1,retire,0));
    uint8_t wire[173],output[97];size_t have=0,at=0,total=0;unsigned full=0,steps=0,received=0;
    for(steps=0;steps<200000;steps++){
        int state=tlp_service(&pump,epoch,writer,&fd);
        if(state==TLP_ERROR||state==TLP_DONE)break;
        if(ingest.used==RI_CAP)++full;
        /* Initially stop consuming until full; then slow reader. For the
         * failure cases, continue reading first small authenticated body. */
        if(total||full||expected){
            size_t n=ri_peek(&ingest,epoch,output,sizeof output);
            for(size_t i=0;i<n;i++)assert(output[i]==(uint8_t)((total+i)*29u));
            total+=n;assert(ri_consume(&ingest,epoch,n));
        }
        if(at<have){
            size_t got=tlp_feed(&pump,epoch,wire+at,have-at);at+=got;received+=(unsigned)got;
            if(!got&&state==TLP_WAIT){struct pollfd pf={fd,POLLIN,0};(void)poll(&pf,1,1);}
        }else if(br_ssl_engine_current_state(&client.eng)&BR_SSL_RECVREC){
            ssize_t n=read(fd,wire,sizeof wire);
            if(n>0){have=(size_t)n;at=0;}
            else if(n==0){tlp_transport_eof(&pump,epoch);break;}
            else {
                if(errno!=EINTR&&errno!=EAGAIN&&errno!=EWOULDBLOCK){tlp_transport_eof(&pump,epoch);break;}
                struct pollfd pf={fd,POLLIN,0};(void)poll(&pf,1,1);
            }
        }
    }
    assert(steps<200000&&received&&writes);
    if(!expected)assert(blocked);
    if(pump.state==TLP_DONE){
        while(ingest.used){
            size_t n=ri_peek(&ingest,epoch,output,sizeof output);assert(n);
            for(size_t i=0;i<n;i++)assert(output[i]==(uint8_t)((total+i)*29u));
            total+=n;assert(ri_consume(&ingest,epoch,n));
        }
        assert(expected==0&&total==16000&&full&&pump.handshake&&!retires&&pcm_owner==old_pcm);
        printf("TLS pump: %zu exact HTTP body bytes; FIFO full %u steps; ciphertext blocked %u writes\n",total,full,blocked);
        assert(tlp_stop(&pump,epoch)&&retires==1&&!pcm_owner);
    }else{
        printf("TLS pump failure: reason %u, BearSSL %d, handshake %u, drained %zu, retired %u\n",
               pump.error,pump.tls_error,pump.handshake,total,retires);
        assert(pump.state==TLP_ERROR&&pump.error==(unsigned)expected&&retires==1&&!pcm_owner&&!ingest.active&&!ingest.used);
        if(expected==TLE_RECORD_SIZE)assert(pump.handshake&&pump.request_at==pump.request_size);
    }
    /* A stale record, service turn, FIN or stop cannot clear new source. */
    uint32_t next=ri_begin(&ingest);pcm_owner=56;assert(next!=epoch);
    assert(!tlp_feed(&pump,next,wire,1)&&tlp_service(&pump,next,writer,&fd)==TLP_IDLE);
    assert(tlp_transport_eof(&pump,next)==TLP_IDLE&&!tlp_stop(&pump,next));
    assert(!tlp_feed(&pump,epoch,wire,1));
    assert(tlp_stop(&pump,epoch)); /* repeated old stop is idempotent */
    assert(ingest.active&&ingest.epoch==next&&pcm_owner==56&&retires==1);
    close(fd);return 0;
}

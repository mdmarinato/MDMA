/* SPDX-License-Identifier: GPL-3.0-only
 * Independent OpenSSL loopback fixture only. Never connect to public hosts. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <errno.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include "tls_profile.h"
#include "anchors.h"

static br_ssl_client_context client;
static br_x509_minimal_context validator;
static uint8_t buffer[BR_SSL_BUFSIZE_MONO];
static int read_record(void *ctx,unsigned char *p,size_t n)
{int fd=*(int *)ctx;ssize_t got;do{got=read(fd,p,n);}while(got<0&&errno==EINTR);return got>0?(int)got:-1;}
static int write_record(void *ctx,const unsigned char *p,size_t n)
{int fd=*(int *)ctx;ssize_t got;do{got=write(fd,p,n);}while(got<0&&errno==EINTR);return got>0?(int)got:-1;}
int main(int argc,char **argv)
{
    assert(argc==6);
    unsigned port=(unsigned)strtoul(argv[1],0,10);
    unsigned days=(unsigned)strtoul(argv[3],0,10),seconds=(unsigned)strtoul(argv[4],0,10);
    size_t cap=strtoul(argv[5],0,10);
    uint8_t entropy[32];FILE *f=fopen("/dev/urandom","rb");assert(f&&fread(entropy,1,32,f)==32);fclose(f);
    assert(!radio_tls_begin(&client,&validator,TAs,TAs_NUM,buffer,cap,argv[2],0,days,seconds,1,entropy,sizeof entropy));
    assert(!radio_tls_begin(&client,&validator,TAs,TAs_NUM,buffer,cap,argv[2],1,days,seconds,1,entropy,16));
    assert(!radio_tls_begin(&client,&validator,TAs,TAs_NUM,buffer,cap,argv[2],1,days,seconds,0,entropy,sizeof entropy));
    assert(!radio_tls_begin(&client,&validator,0,0,buffer,cap,argv[2],1,days,seconds,1,entropy,sizeof entropy));
    assert(!radio_tls_begin(&client,&validator,TAs,TAs_NUM,buffer,cap,"",1,days,seconds,1,entropy,sizeof entropy));
    br_x509_trust_anchor bad=TAs[0];bad.flags=0;
    assert(!radio_tls_anchors_valid(&bad,1));bad=TAs[0];bad.dn.data=0;
    assert(!radio_tls_anchors_valid(&bad,1));
#ifdef MDMA_TLS_P256_ONLY
    bad=TAs[0];bad.pkey.key.ec.curve=BR_EC_secp384r1;assert(!radio_tls_anchors_valid(&bad,1));
    bad=TAs[0];bad.pkey.key.ec.qlen=64;assert(!radio_tls_anchors_valid(&bad,1));
    assert(!radio_tls_anchors_valid(TAs,9));
#endif
    if(!radio_tls_begin(&client,&validator,TAs,TAs_NUM,buffer,cap,argv[2],1,days,seconds,1,entropy,sizeof entropy))return 2;
    memset(entropy,0,sizeof entropy);
    signal(SIGPIPE,SIG_IGN);
    int fd=socket(AF_INET,SOCK_STREAM,0);assert(fd>=0&&port>0&&port<=65535);
    struct sockaddr_in addr={.sin_family=AF_INET,.sin_port=htons((uint16_t)port),.sin_addr={.s_addr=htonl(INADDR_LOOPBACK)}};
    assert(connect(fd,(struct sockaddr *)&addr,sizeof addr)==0);
    br_sslio_context io;br_sslio_init(&io,&client.eng,read_record,&fd,write_record,&fd);
    const char request[]="GET /fixture HTTP/1.1\r\nHost: radio.fixture\r\nConnection: close\r\n\r\n";
    int rc=br_sslio_write_all(&io,request,sizeof request-1);
    if(!rc)rc=br_sslio_flush(&io);
    /* Fixture response is exactly 12,000 synthetic deterministic bytes.
     * The server deliberately varies TLS record length, not total content. */
    uint8_t payload[12000];
    if(!rc)rc=br_sslio_read_all(&io,payload,sizeof payload);
    if(!rc)for(unsigned i=0;i<sizeof payload;i++)if(payload[i]!=(uint8_t)(i*29u)){rc=-1;break;}
    if(rc)fprintf(stderr,"TLS rejected fixture, BearSSL error=%d\n",br_ssl_engine_last_error(&client.eng));
    else printf("validated TLS 1.2 fixture: %zu exact bytes (buffer=%zu)\n",sizeof payload,cap);
    close(fd);return rc?1:0;
}

/* SPDX-License-Identifier: GPL-3.0-only */
#include "station_url.h"
#include <assert.h>
#include <stdio.h>
static void expect(const char *url,const char *host,const char *target)
{
    StationEndpoint e;
    memset(&e,0xa5,sizeof e);
    assert(nsu_parse(&e,url,strlen(url))==NSU_OK);
    assert(!strcmp(e.host,host)&&!strcmp(e.path,target));
}
static void reject(const char *p,size_t n)
{
    StationEndpoint e,old;
    memset(&e,0xa5,sizeof e);old=e;
    if(nsu_parse(&e,p,n)==NSU_OK){fprintf(stderr,"unexpected success: %.*s (%zu)\n",(int)n,p,n);assert(0);}
    assert(!memcmp(&e,&old,sizeof e));
}
int main(void)
{
    expect("https://Radio.Fixture","radio.fixture","/");
    expect("https://Radio.Fixture:443?mode=1&x=%20","radio.fixture","/?mode=1&x=%20");
    expect("https://xn--fixture.example/stream%2Fhi?x=%E9","xn--fixture.example","/stream%2Fhi?x=%E9");
    expect("https://radio.fixture/","radio.fixture","/");
    const char *bad[]={"","http://radio.fixture/","https://","https://radio",
        "https://radio.fixture./","https://.fixture/","https://radio..fixture/",
        "https://-radio.fixture/","https://radio-.fixture/","https://radio_fixture/",
        "https://192.0.2.1/","https://[::1]/","https://user@radio.fixture/",
        "https://user:pass@radio.fixture/","https://radio.fixture:444/",
        "https://radio.fixture:0443/","https://radio.fixture:4430/",
        "https://radio.fixture:443@other.fixture/","https://radio.fixture/#fragment",
        "https://radio.fixture/\r\n","https://radio.fixture/space here",
        "https://radio.fixture/%00","https://radio.fixture/%0D%0a",
        "https://radio.fixture/%7f","https://radio.fixture/%5c",
        "https://radio.fixture/\\bad","https://radio.fixture/%","https://radio.fixture/%0",
        "https://radio.fixture/%GG","https://radio.fixture/\xff"};
    for(size_t i=0;i<sizeof bad/sizeof *bad;++i)reject(bad[i],strlen(bad[i]));
    const char embedded[]="https://radio.fixture/a\0b";reject(embedded,sizeof embedded-1);
    char url[NSU_MAX+1];memset(url,'a',sizeof url);
    const char base[]="https://radio.fixture/";
    memcpy(url,base,sizeof base-1);
    StationEndpoint e;size_t n=sizeof base-1+NSS_PATH_MAX-2;
    assert(nsu_parse(&e,url,n)==NSU_OK&&strlen(e.path)==NSS_PATH_MAX-1);
    reject(url,n+1);reject(url,sizeof url);
    memset(url,'a',sizeof url);memcpy(url,"https://",8);url[8+63]='.';url[8+64]='b';url[8+65]='a';
    assert(nsu_parse(&e,url,8+66)==NSU_OK);
    url[8+63]='a';url[8+64]='.';reject(url,8+66);
    /* Counted spans can contain no trailing NUL. Exercise all single-byte
     * substitutions and deterministic arbitrary byte/length corpus under sanitizers. */
    const char good[]="https://radio.fixture:443/path?q=%20";
    unsigned state=0x7132b9u,accepted=0;
    for(size_t i=0;i<sizeof good-1;i++)for(unsigned c=0;c<256;++c){
        char u[sizeof good-1];memcpy(u,good,sizeof u);u[i]=(char)c;
        if(nsu_parse(&e,u,sizeof u)==NSU_OK){
            assert(nsu_host(e.host,strlen(e.host))&&e.path[0]=='/'&&nsu_target(e.path,strlen(e.path)));
            ++accepted;
        }
    }
    for(unsigned j=0;j<50000;++j){
        state=state*1664525u+1013904223u;n=state%sizeof url;
        for(size_t i=0;i<n;++i){state=state*1664525u+1013904223u;url[i]=(char)(state>>24);}
        memset(&e,0xa5,sizeof e);StationEndpoint old=e;
        if(nsu_parse(&e,url,n)!=NSU_OK)assert(!memcmp(&e,&old,sizeof e));
    }
    printf("strict station URL: %u accepted single-byte mutations, 50000 counted-span mutations; bounded and transactional\n",accepted);
}

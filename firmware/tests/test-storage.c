// SPDX-License-Identifier: GPL-3.0-only
/* Exercise the real ownership and erase guards using the host flash array. */
#define main integration_main
#include "test-integration.c"
#undef main

static uint8_t image[sizeof flash], prior[GROOVE_RECORD], next_set[GROOVE_RECORD];
static unsigned reads, fail_read, writes, fail_write, prefix;

static bool read_fault(void *context,uint32_t address,void *data,uint32_t length)
{
    if(++reads==fail_read)return false;
    return groove_read(context,address,data,length);
}

static bool write_fault(void *context,uint32_t address,const void *data,uint32_t length)
{
    if(++writes!=fail_write)return groove_write(context,address,data,length);
    assert(prefix<length);
    if(prefix)assert(groove_write(context,address,data,prefix));
    return false;
}

static bool failed_erase(void *context,uint32_t address)
{
    (void)context;
    memset(flash+(address-GROOVE_BASE),255,127);
    return false;
}

static void store(unsigned kind,const uint8_t *record)
{
    assert(mdma_store_request(&groove_store,kind,record,GROOVE_RECORD));
    for(unsigned i=0;i<18;i++)
        assert(mdma_store_service(&groove_store,true)==(i<17?MDMA_STORE_BUSY:MDMA_STORE_DONE));
}

static void reload(unsigned kind,const uint8_t *expected)
{
    uint8_t result[GROOVE_RECORD];
    uint32_t size=0;
    boot();
    assert(mdma_store_load(&groove_store,kind,result,sizeof result,&size));
    assert(size==sizeof result && !memcmp(result,expected,size));
}

static void stage(unsigned kind)
{
    memcpy(flash,image,sizeof flash);
    boot();
    assert(request_city_write(kind,next_set,GROOVE_RECORD));
    assert(mdma_store_service(&groove_store,false)==MDMA_STORE_WAITING);
}

static void verify_faults(unsigned kind,unsigned generations)
{
    memset(flash,255,sizeof flash);
    boot();
    for(unsigned i=0;i<generations;i++)store(kind,i+1==generations?prior:next_set);
    memcpy(image,flash,sizeof image);
    /* Each valid copy needs a header, commit word and 16 data reads.
     * An erased copy needs one header read. */
    const unsigned probes=generations==1?19:36;
    for(unsigned i=1;i<=probes;++i){
        stage(kind);
        unsigned before=erases;
        reads=0;fail_read=i;groove_store.flash.read=read_fault;
        assert(mdma_store_service(&groove_store,true)==MDMA_STORE_FAILED);
        assert(groove_store.read_failed && erases==before && !memcmp(flash,image,sizeof flash));
        reload(kind,prior);
    }
    stage(kind);
    groove_store.flash.erase=failed_erase;
    assert(mdma_store_service(&groove_store,true)==MDMA_STORE_FAILED);
    reload(kind,prior);
    for(unsigned n=0;n<=18;n++){
        stage(kind);
        for(unsigned i=0;i<n;i++)
            assert(mdma_store_service(&groove_store,true)==(i<17?MDMA_STORE_BUSY:MDMA_STORE_DONE));
        reload(kind,n==18?next_set:prior);
    }
    for(unsigned n=1;n<=17;n++){
        const unsigned length=n==17?4:n==16?252:256;
        unsigned cuts[]={0,1,length/2,length-1};
        for(unsigned j=0;j<4;j++){
            stage(kind);
            writes=0;fail_write=n;prefix=cuts[j];groove_store.flash.write=write_fault;
            for(unsigned i=0;i<n;i++)assert(mdma_store_service(&groove_store,true)==MDMA_STORE_BUSY);
            assert(mdma_store_service(&groove_store,true)==MDMA_STORE_FAILED);
            reload(kind,prior);
        }
    }
}

static void legacy_recovery(void)
{
    memset(flash,255,sizeof flash);
    boot();store(0,prior);
    /* Model the 0.6.2 reset bug. A valid CRC covers a removed city's edit. */
    uint8_t orphan[GROOVE_RECORD],result[GROOVE_RECORD];
    memcpy(orphan,next_set,sizeof orphan);
    const unsigned key=step_key(3,0,0,0);
    orphan[SHAPE_START]=key&255; orphan[SHAPE_START+1]=key>>8;
    orphan[SHAPE_START+2]=3;
    assert(!request_city_write(0,orphan,sizeof orphan));
    store(0,orphan);
    memcpy(image,flash,sizeof flash);
    boot();assert(!groove_save_ready);
    backup_command(1,0,0,0);assert(!answer[7]);
    for(unsigned at=0;at<GROOVE_RECORD;at+=64){
        backup_command(2,at,0,0);assert(!answer[7]);
        for(unsigned j=10;j+1<out_len-1;j+=2)result[at+(j-10)/2]=answer[j]+128*answer[j+1];
    }
    assert(!memcmp(result,prior,sizeof result));
    save_probe_poll(true);service();
    assert(!memcmp(flash,image,sizeof image));
}

int main(void)
{
    assert(mdma_crc32("123456789",9)==0xcbf43926u);
    panel_defaults();
    groove_edits[0].bpm=120;groove_encode(prior);
    groove_edits[0].bpm=169;groove_encode(next_set);
    for(unsigned kind=0;kind<MDMA_STORE_KINDS;kind++)
        for(unsigned n=1;n<=3;n++)verify_faults(kind,n);
    legacy_recovery();
    puts("A/B recovery, five save kinds, transient reads, interrupted erase, page and commit writes, orphan export passed");
}

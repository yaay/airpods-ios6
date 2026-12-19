#include "../tweak-bt/stream.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    uint8_t packet[58]={0,0,0,54,0,0,0,100,0,0,0,0,1,0x3e,43,2,1};
    packet[19]=42; packet[25]=31;
    uint8_t ad[]={30,255,0x4c,0,7,25,1,0x24,0x20,0x20,0x9a,0x31};
    memcpy(packet+26,ad,sizeof ad); packet[57]=196;
    for(int cut=0;cut<=58;cut++){
        RPStream s={0};
        assert(feed(&s,packet,cut,100));
        assert(feed(&s,packet+cut,58-cut,100));
        assert(!s.state.valid);
        assert(feed(&s,packet,58,101));
        assert(s.state.valid && s.state.pods==0x9a && s.state.kase==0x31);
        packet[19]++;
        assert(feed(&s,packet,58,102) && s.state.valid);
        packet[36]=0x99;
        assert(feed(&s,packet,58,102) && (s.state.pods&15)==15 && (s.state.pods>>4)==9);
        packet[36]=0x9a;
        packet[19]--;
    }
    RPStream live={0};
    assert(feed(&live,packet,58,1797400800));
    assert(feed(&live,packet,58,1797400801));
    assert(live.state.valid && live.state.stamp==1797400800);
    assert(!fresh(1797400815,live.state.stamp));
    RPStream s={0};
    for(int i=0;i<2;i++)assert(feed(&s,packet,58,116));
    assert(!s.state.valid);
    for(int i=0;i<2;i++)assert(feed(&s,packet,58,99));
    assert(!s.state.valid);
    for(int i=0;i<2;i++){packet[33]=0x14;assert(feed(&s,packet,58,101));}
    assert(!s.state.valid);
    uint8_t bad[]={255,255,255,255,0,0,0,0,0,0,0,0,0};
    assert(!feed(&s,bad,sizeof bad,100));
    assert(fresh(114,100)&&!fresh(115,100)&&!fresh(99,100));
    for(size_t i=0;i<sizeof packet;i++)for(int j=0;j<256;j++){
        RPStream test={0}; uint8_t temp[58];memcpy(temp,packet,58);temp[i]=j;
        feed(&test,temp,58,100);
    }
    puts("stream checks passed");
}

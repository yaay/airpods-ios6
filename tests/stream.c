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
    // The four supported models are accepted and reported. Other AirPods are ignored.
    static const uint8_t yes[]={0x0e,0x14,0x24,0x27,0x1b,0x02,0x0f,0x13,0x19,0x36,0x30},no[]={0x03,0x05,0x06,0x09,0x0b,0x10,0x12};
    for(unsigned i=0;i<sizeof yes;i++){
        RPStream m={0}; packet[33]=yes[i];
        assert(feed(&m,packet,58,101) && feed(&m,packet,58,101) && m.state.valid && m.state.model==yes[i]);
    }
    for(unsigned i=0;i<sizeof no;i++){
        RPStream m={0}; packet[33]=no[i];
        assert(feed(&m,packet,58,101) && feed(&m,packet,58,101) && !m.state.valid && !m.matched);
    }
    // Headphones report one battery in the low nibble. It lands in the first slot only.
    static const uint8_t max[]={0x0a,0x1f,0x2d};
    for(unsigned i=0;i<sizeof max;i++){
        RPStream m={0}; packet[33]=max[i];
        assert(feed(&m,packet,58,101) && feed(&m,packet,58,101) && m.state.valid && m.state.model==max[i]);
        assert(m.state.pods==0xfa && (m.state.kase&15)==15);
    }
    assert(rp_caps(0x0e,0).modes==6 && !rp_caps(0x0e,0).hold && rp_caps(0x27,0).modes==14 && rp_caps(0x1b,0).art==RP_ART_PLAIN);
    assert(rp_caps(0,"Sam's AirPods Max").art==RP_ART_MAX && rp_caps(0,"Sam's AirPods").modes==0);
    assert(rp_caps(0,"Sam's AirPods Pro").modes==14 && rp_caps(0,0).hold && rp_caps(0x24,"AirPods Max").art==RP_ART_PRO);
    packet[34]=0x21; packet[33]=0x24;
    { RPStream m={0}; assert(feed(&m,packet,58,101) && feed(&m,packet,58,101) && !m.state.valid); }
    packet[34]=0x20;
    for(int i=0;i<2;i++){packet[33]=0x03;assert(feed(&s,packet,58,101));}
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

// Mac self-check for tweak-bt/aap.c battery decoding. Build: cc -I tweak-bt tests/aap.c -o /tmp/aap && /tmp/aap
#include "../tweak-bt/aap.c"
#include <assert.h>
#include "../tweak/readings.h"
#include <stdlib.h>
int main(void) {
    // Trial 8b: wait for the handshake reply, send Pro 2 capabilities, then
    // subscribe. Reconnection must never replay a listening mode or cycle.
    const uint8_t setupFlags[]={4,0,4,0,0x4d,0,0xd7,0,0,0,0,0,0,0};
    uint16_t length=0;
    assert(setupFrame(0,0,&length)==hello && length==16);
    assert(!setupFrame(1,0,&length) && !setupFrame(2,0,&length));
    const uint8_t *caps=setupFrame(1,1,&length);
    assert(caps && length==sizeof setupFlags && !memcmp(caps,setupFlags,length));
    assert(setupFrame(2,1,&length)==subscribe && length==10);
    assert(!setupFrame(3,1,&length) && !setupFrame(4,1,&length));
    RPPeer t={.session=42,.stamp=100};
    assert(!rp_parse_peer(NULL,t.addr));
    assert(!rp_parse_peer("00:00:00:00:00:00",t.addr));
    assert(!rp_parse_peer("01:02:03:04:05:6G",t.addr));
    assert(!rp_parse_peer("1234567890123",t.addr));
    assert(rp_parse_peer("01:02:03:04:05:aF",t.addr));
    uint8_t rev[]={175,5,4,3,2,1};
    assert(rp_matches(rev,&t,101) && rp_matches(t.addr,&t,111));
    assert(!rp_matches(rev,&t,112) && !rp_matches(rev,&t,99));
    rev[0]=12; assert(!rp_matches(rev,&t,101));
    t.session=0; assert(!rp_matches(t.addr,&t,101));
    char path[]="/tmp/rp-peer.XXXXXX";
    int fd=mkstemp(path); assert(fd>=0); close(fd);
    assert(rp_peer_pipe(path)<0);
    assert(!unlink(path) && !mkfifo(path,0600));
    fd=rp_peer_pipe(path); assert(fd>=0);
    int writer=rp_peer_pipe(path); assert(writer>=0);
    assert(write(writer,&t,sizeof t)==sizeof t); close(writer);
    RPPeer readback;
    assert(read(fd,&readback,sizeof t)==sizeof t && !memcmp(&t,&readback,sizeof t));
    close(fd); assert(!unlink(path));

    cid=7; active=1; current.session=42;
    // Values seen on device (trial 4): left 93 charging, right 95 charging, case 91.
    const uint8_t live[]={4,0,4,0,4,0,3, 4,1,93,1,1, 2,1,95,1,1, 8,1,91,2,1};
    received(7,live,sizeof live);
    uint8_t *pct=current.pct;
    assert(pct[0]==93 && pct[1]==95 && pct[2]==91 && current.charging==3 && current.stamp[2]);
    current.stamp[2]=100;
    const uint8_t left[]={4,0,4,0,4,0,1, 4,1,0,2,1};
    received(7,left,sizeof left);
    assert(current.stamp[2]==100 && current.pct[0]==0 && current.charging==2);
    RPSamples s={{112,0x20,0xA8,0x41,1,0x24},current};
    s.exact.stamp[0]=113; s.exact.stamp[1]=114;
    RPBattery b=rp_merge(s,114,0,42);
    assert(b.exact==7 && b.left==0 && !b.leftCharging && b.rightCharging && b.kase==91 && !b.caseCharging);
    b=rp_merge(s,115,0,42);
    assert(b.exact==3 && b.kase==10 && b.caseCharging);
    b=rp_merge(s,115,114,42);
    assert(b.exact==2 && b.left==-1 && b.kase==-1);
    b=rp_merge(s,115,0,41);
    assert(!b.exact && b.left==80 && b.kase==10);
    b=rp_merge(s,129,0,42);
    assert(!b.exact && b.left==-1 && b.right==-1 && b.kase==-1);
    b=rp_merge(s,99,0,42); assert(!b.exact && b.left==-1);
    received(7,live,sizeof live);
    // A bud reported as not connected becomes unknown; other channels and short packets are ignored.
    const uint8_t out[]={4,0,4,0,4,0,1, 2,1,95,4,1};
    received(7,out,sizeof out);
    assert(pct[1]==255 && pct[0]==93 && current.charging==1 && !current.stamp[1]);
    received(8,live,sizeof live);
    const uint8_t cut[]={4,0,4,0,4,0,3, 4,1,50,1,1};
    received(7,cut,sizeof cut);
    assert(pct[0]==93);
    const uint8_t unknown[]={4,0,4,0,4,0,1, 4,1,13,3,1};
    received(7,unknown,sizeof unknown);
    assert(pct[0]==255 && !current.stamp[0] && !current.charging);
    RPRequest r={42,777,200,2};
    current.ticket=777;
    assert(rp_mode_valid(r,current,203) && !rp_mode_valid(r,current,204));
    for(unsigned v=0;v<65536;v++) {
        r.mode=v;
        int cycle=v==0x1a06 || v==0x1a0a || v==0x1a0c || v==0x1a0e;
        int allowed=v==2 || v==3 || v==4 || cycle;
        const uint8_t *frame=frameForRequest(v);
        assert(!!frame==allowed && rp_mode_valid(r,current,200)==allowed);
        if(frame) {
            assert(frame[6]==(cycle?26:13) && frame[7]==(v&255));
            assert(!frame[8] && !frame[9] && !frame[10]);
        }
    }
    // Removing Adaptive from the three-mode list. This exact 11-byte frame
    // is a send request, never evidence of what the buds put in the rotation.
    const uint8_t ct[]={4,0,4,0,9,0,0x1a,6,0,0,0};
    assert(sizeof ct==sizeof anc && !memcmp(frameForRequest(RP_PAIR_CT),ct,sizeof ct));
    busy=1; sendingTicket=777; sendingMode=RP_PAIR_CT;
    sent(7,ct,sizeof ct,0);
    assert(!busy && current.receipt==777 && current.mode==RP_PAIR_CT);
    current.receipt=current.mode=0;
    r.mode=1; assert(!rp_mode_valid(r,current,200));
    r.mode=3; assert(rp_mode_valid(r,current,200));
    r.session=43; assert(!rp_mode_valid(r,current,200));
    r.session=42; r.ticket=776; assert(!rp_mode_valid(r,current,200));
    busy=1; sendingTicket=777; sendingMode=3; current.ticket=0;
    sent(7,transparent,11,0); assert(current.receipt==777 && current.mode==3 && !busy);
    assert(anc[7]==2 && transparent[7]==3 && adaptive[7]==4 && hello[12]==16);
    busy=1; sent(8,NULL,0,1); assert(busy && !failed);
    sent(7,NULL,0,1); assert(!busy && failed);
    closed(7,0);
    assert(!cid && closedFlag && pct[0]==255 && !current.stamp[0] && !current.session);
    // renew() keeps reported components fresh and never revives missing ones.
    current=(RPExact){.pct={93,255,91},.stamp={100,0,100}};
    renew(200);
    assert(current.stamp[0]==200 && !current.stamp[1] && current.stamp[2]==200 && current.pct[1]==255);
    current=(RPExact){.pct={255,255,255}};
    // rp_build() picks the file whose signatures all match and refuses anything else.
    static uint8_t image[0x100000];
    assert(!rp_build(image));
    for(unsigned b=0;b<sizeof rp_builds/sizeof rp_builds[0];b++) {
        const RPBuild *k=&rp_builds[b];
        memset(image,0,sizeof image);
        memcpy(image+k->start,k->startSig,sizeof k->startSig);
        for(int i=0;i<5;i++) memcpy(image+k->fn[i].addr,k->fn[i].code,sizeof k->fn[i].code);
        assert(rp_build(image)==k);
        image[k->fn[RP_CLOSE].addr+11]^=1;
        assert(!rp_build(image));
    }
    puts("aap battery decode ok");
    return 0;
}

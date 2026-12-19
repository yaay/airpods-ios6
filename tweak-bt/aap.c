// RetroPods: one-percent battery over the AirPods control channel (L2CAP PSM 0x1001, AAP).
// Part of btlog.dylib, inside BTServer (MobileBluetooth 85.10.1, iOS 6.1.3 10B329, files in builds.h).
// Trial 8b negotiated Pro 2 capabilities before subscribing and applying a two-mode list.
// A fresh Settings request selects one mode or a complete shared cycle. No side assignments.
// Off switch: create /var/RetroPods/exact-off. It is checked every second and closes the channel.
#include "stream.h"
#include "peer.h"
#include "builds.h"
#include <mach-o/dyld.h>
#include <mach-o/loader.h>
#include <pthread.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <errno.h>
#include <stdlib.h>

#define OFF_FLAG "/var/RetroPods/exact-off"
#define AAP_PSM 0x1001
#define AVDTP_PSM 0x19

typedef void (*Ready)(uint16_t,uint16_t,uint16_t,int);
typedef void (*Closed)(uint16_t,int);
typedef void (*Received)(uint16_t,const uint8_t *,uint16_t);
typedef void (*Sent)(uint16_t,const uint8_t *,uint16_t,int);
typedef int (*Connect)(Ready,Closed,Received,uint16_t,const uint8_t *,const void *,uint16_t *,const void *);
typedef int (*Write)(Sent,uint16_t,void *,const uint8_t *,uint16_t);
typedef int (*Close)(uint16_t);

static uintptr_t slide;
static const RPBuild *build;
static pthread_mutex_t *token;   // BTServer's stack mutex; callbacks run under it
// Shared with the stack callbacks. Touch only while holding token.
static uint16_t cid;
static int opening, active, busy, closedFlag;
static int failed;
static RPExact current;

static int helloAck;
static uint32_t sendingTicket,sendingMode;
static const uint8_t hello[16]={0,0,4,0,1,0,2,0,0,0,0,0,0x10,0,0,0};
static const uint8_t anc[]={4,0,4,0,9,0,13,2,0,0,0};
static const uint8_t transparent[]={4,0,4,0,9,0,13,3,0,0,0};
static const uint8_t adaptive[]={4,0,4,0,9,0,13,4,0,0,0};
static const uint8_t subscribe[]={4,0,4,0,15,0,255,255,255,255};

// The setup path contains no user commands. The socket must acknowledge
// the hello before we announce Pro 2 capabilities, as in trial 8b.
enum { RP_HELLO, RP_FEATURES, RP_SUBSCRIBE, RP_WAIT_SUBSCRIPTION, RP_CHANNEL_READY };
static const uint8_t *setupFrame(int stage,int ack,uint16_t *length) {
    static const uint8_t flags[]={4,0,4,0,0x4d,0,0xd7,0,0,0,0,0,0,0};
    if(stage==RP_HELLO) { *length=sizeof hello; return hello; }
    if(!ack) return NULL;
    if(stage==RP_FEATURES) { *length=sizeof flags; return flags; }
    if(stage==RP_SUBSCRIBE) { *length=sizeof subscribe; return subscribe; }
    return NULL;
}

// Fixed, immutable frames outlive the asynchronous write callback.
static const uint8_t *frameForRequest(uint32_t v) {
    static const uint8_t cycles[][11]={
        {4,0,4,0,9,0,26,6,0,0,0}, {4,0,4,0,9,0,26,10,0,0,0},
        {4,0,4,0,9,0,26,12,0,0,0}, {4,0,4,0,9,0,26,14,0,0,0}
    };
    switch(v) {
        case 2:return anc;
        case 3:return transparent;
        case 4:return adaptive;
        case RP_PAIR_CT:return cycles[0];
        case RP_PAIR_CA:return cycles[1];
        case RP_PAIR_TA:return cycles[2];
        case RP_ALL_THREE:return cycles[3];
        default:return NULL;
    }
}

static void trail(const char *what) { (void)what;
}
static uint16_t half(const uint8_t *p) { return p[0]|((uint16_t)p[1]<<8); }
static void forget(void) { helloAck=0; sendingTicket=sendingMode=0; current=(RPExact){.pct={255,255,255}}; }

static void ready(uint16_t channel,uint16_t in,uint16_t out,int status) {
    (void)in;(void)out;
    if(!cid || channel!=cid) return;
    opening=0; active=(status==0);
    if(status) { cid=0; failed=1; }
}
static void closed(uint16_t channel,int reason) {
    (void)reason;
    if(!cid || channel!=cid) return;
    active=opening=busy=0; cid=0; closedFlag=1; failed=1; forget();
}
static void sent(uint16_t channel,const uint8_t *b,uint16_t n,int status) {
    (void)b;(void)n;
    if(cid && channel==cid && busy) {
        busy=0;
        if(status) failed=1;
        else if(sendingTicket) {
            current.receipt=sendingTicket; current.mode=sendingMode;
        }
        sendingTicket=sendingMode=0;
    }
}
// Battery: 04 00 04 00 04 00 count, then per component: id, 01, level, status, 01.
// Ids verified on device: 04 left, 02 right, 08 case. Status 01 charging, 04 not connected.
// Id 01 is the single battery of headphones (from CAPod, unverified). It uses the first slot.
static void received(uint16_t channel,const uint8_t *b,uint16_t n) {
    if(!cid || !active || channel!=cid || !b || n<6) return;
    if(half(b)==1 && half(b+2)==4 && !half(b+4)) { helloAck=1; return; }
    if(n<7 || half(b)!=4 || half(b+2)!=4 || half(b+4)!=4) return;
    unsigned count=b[6];
    if(7+5*count!=n) return;
    uint32_t now=(uint32_t)time(0);
    for(unsigned i=0;i<count;i++) {
        const uint8_t *e=b+7+5*i;
        int k=e[0]==4 || e[0]==1?0:e[0]==2?1:e[0]==8?2:-1;
        if(k<0) continue;
        int valid=e[2]<=100 && (e[3]==1 || e[3]==2);
        current.pct[k]=valid?e[2]:255;
        current.stamp[k]=valid?now:0;
        if(valid && e[3]==1) current.charging|=1<<k; else current.charging&=~(1<<k);
    }
}

// The AirPods report battery only when a level changes, so in the ear a reading can be minutes
// old and still current. While the channel is open, keep reported components inside the
// readers' 15 s freshness window. A lost channel or an invalid report clears them as before.
static void renew(uint32_t now) {
    for(int i=0;i<3;i++) if(current.pct[i]<=100 && current.stamp[i]) current.stamp[i]=now;
}

// Same image checks as the trials: a BTServer listed in builds.h, else do nothing.
static int compatible(void) {
    const struct mach_header *mh=_dyld_get_image_header(0);
    slide=(uintptr_t)_dyld_get_image_vmaddr_slide(0);
    if((uintptr_t)mh!=slide+0x1000 || mh->magic!=MH_MAGIC) return 0;
    if(!(build=rp_build((const uint8_t *)slide))) return 0;
    token=(pthread_mutex_t *)(slide+build->mutex);
    return 1;
}

// Caller holds token. 1 = exactly one connected audio peer (copied to out), 0 = none,
// -1 = several, -2 = a control channel already exists (ours or the system's).
// Require both a unique audio peer and a recent address match from SpringBoard.
static int audioPeer(uint8_t out[6]) {
    const uint8_t *table=*(const uint8_t **)(slide+build->table);
    unsigned count=*(const uint16_t *)(slide+build->count);
    if(!table || !count || count>256) return 0;
    int found=0;
    for(unsigned i=0;i<count;i++) {
        const uint8_t *p=table+i*0x8c;
        if(!*(const uint32_t *)p) continue;
        if(half(p+6)==AAP_PSM) return -2;
        if(half(p+6)!=AVDTP_PSM || p[0x35] || (p[0x34]!=4 && p[0x34]!=5)) continue;
        if(found && memcmp(out,p+0x2e,6)) return -1;
        memcpy(out,p+0x2e,6);
        found=1;
    }
    return found;
}

static int publish(const RPExact *x) {
    const char *tmp=RP_EXACT ".new";
    unlink(tmp);
    int fd=open(tmp,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW,0600);
    if(fd<0) return 0;
    int ok=write(fd,x,sizeof *x)==sizeof *x;
    close(fd);
    if(ok && !rename(tmp,RP_EXACT)) return 1;
    unlink(tmp);
    return 0;
}

static void stopChannel(void) {
    uint16_t old=cid;
    cid=0; active=opening=busy=failed=0;
    if(old) ((Close)(slide+build->fn[RP_CLOSE].addr+1))(old);
    forget();
}
static void *loop(void *unused) {
    (void)unused;
    RPExact published={0};
    int initialized=publish(&published);
    if(mkfifo(RP_PEER,0600) && errno!=EEXIST) { trail("aap-no-pipe"); return 0; }
    int fd=rp_peer_pipe(RP_PEER);
    if(fd<0) { trail("aap-bad-pipe"); return 0; }
    int commands=-1;
    if(!mkfifo(RP_REQUEST,0600) || errno==EEXIST) commands=rp_peer_pipe(RP_REQUEST);
    if(commands<0) trail("aap-no-controls");
    sleep(15);
    trail("aap-armed");
    static uint32_t policy[12]={0x00040003,AAP_PSM};
    RPPeer target={0},msg;
    uint8_t peer[6]={0},found[6];
    uint32_t since=0,retryAt=0,pendingAt=0,session=0,renewed=0;
    int failures=0,stage=RP_HELLO;
    RPRequest request={0};
    // Setup runs at 5 Hz for at most 15 s after a new connection, so the first exact reading
    // reaches the card in about 2 s. Otherwise one tick per second, as before.
    uint32_t seen=0,quickUntil=0;
    int quick=0;
    for(;;usleep(quick?200000:1000000)) {
        uint32_t now=(uint32_t)time(0);
        int off=access(OFF_FLAG,F_OK)==0;
        for(int i=0;i<64;i++) {
            ssize_t n=read(fd,&msg,sizeof msg);
            if(n<0) break;
            target=n==sizeof msg?msg:(RPPeer){0};
        }
        if(commands>=0) {
            RPRequest r;
            for(int i=0;i<16;i++) {
                ssize_t n=read(commands,&r,sizeof r);
                if(n<0) break;
                request=n==sizeof r?r:(RPRequest){0};
            }
        }
        if(target.session!=seen) { seen=target.session; quickUntil=now+15; }
        if(pthread_mutex_trylock(token)) continue;
        const char *event=0;
        if(off || session!=target.session || !rp_matches(peer,&target,now)) {
            if(cid || active || opening) { stopChannel(); event=off?"aap-off":"aap-peer-lost"; }
            session=0; since=retryAt=0; failures=failed=0;
        }
        if(!off && !cid && !failed && target.session) {
            int match=audioPeer(found);
            if(match!=1 || !rp_matches(found,&target,now)) since=0;
            else {
                if(!since || memcmp(found,peer,6)) {
                    memcpy(peer,found,6); since=now; session=target.session;
                }
                if(now-since>=1 && now>=retryAt && failures<3) { // was 3 s; trials opened after 2 s
                    stage=RP_HELLO; busy=0; forget(); current.session=session;
                    opening=1; pendingAt=now;
                    if(((Connect)(slide+build->fn[RP_CONNECT].addr+1))(ready,closed,received,AAP_PSM,peer,NULL,&cid,policy) || !cid) {
                        cid=0; opening=0; failed=1;
                    } else event="aap-open";
                }
            }
        }
        if(active && !busy && !failed && stage<RP_WAIT_SUBSCRIPTION) {
            uint16_t len=0;
            const uint8_t *data=setupFrame(stage,helloAck,&len);
            if(data) {
                busy=1; pendingAt=now;
                if(((Write)(slide+build->fn[RP_WRITE].addr+1))(sent,cid,NULL,data,len)) failed=1;
                else ++stage;
            }
        }
        if(active && stage==RP_FEATURES && !helloAck && now-pendingAt>8) failed=1;
        if(active && stage==RP_CHANNEL_READY && !busy && !failed && commands>=0 && !off &&
           rp_matches(peer,&target,now) && frameForRequest(request.mode) && rp_mode_valid(request,current,now)) {
            const uint8_t *data=frameForRequest(request.mode);
            sendingTicket=current.ticket; sendingMode=request.mode;
            current.ticket=0; busy=1; pendingAt=now;
            if(((Write)(slide+build->fn[RP_WRITE].addr+1))(sent,cid,NULL,data,sizeof anc)) failed=1;
        }
        request=(RPRequest){0};
        if(failed || ((opening || busy) && now-pendingAt>20)) {
            event=failed?"aap-failed":"aap-timeout";
            stopChannel(); failures++; retryAt=now+30;
        } else if(active && !busy && stage==RP_WAIT_SUBSCRIPTION) { stage=RP_CHANNEL_READY; event="aap-ready"; }
        if(active && stage==RP_CHANNEL_READY && !busy && commands>=0 && !current.ticket && (current.stamp[0] || current.stamp[1])) { // one reporting bud is enough
            current.ticket=arc4random()|1u;
            if(current.ticket==current.receipt) current.ticket^=2u;
        }
        if(active && stage==RP_CHANNEL_READY && now-renewed>=5) { renewed=now; renew(now); } // one small write per 5 s
        int gone=closedFlag; closedFlag=0;
        RPExact x=active?current:(RPExact){0};
        int settled=active && stage==RP_CHANNEL_READY && (current.stamp[0] || current.stamp[1]);
        pthread_mutex_unlock(token);
        quick=!off && !settled && now<quickUntil;
        if(event) trail(event);
        if(gone) trail("aap-closed");
        // Timestamps advance on incoming reports and on renew() while the channel is open.
        if((!initialized || memcmp(&x,&published,sizeof x)) && publish(&x)) {
            published=x; initialized=1;
        }
    }
    return 0;
}

void rp_aap_start(void) {
    if(!compatible()) { trail("aap-nomatch"); return; }
    pthread_t t;
    if(!pthread_create(&t,0,loop,0)) pthread_detach(t);
}

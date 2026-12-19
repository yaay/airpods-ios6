// One bounded parser per FIFO. No retained packets, names or persistent identifiers.
#ifndef RP_STREAM_H
#define RP_STREAM_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#define RP_TTL 15
#define RP_STATE "/tmp/retropods.state"
#define RP_PIPE "/var/mobile/Library/Logs/BTServer_hci.pklg"
typedef struct { uint32_t stamp; uint8_t status,pods,kase,valid,model; } RPState;
// Models by the first byte of the broadcast model code (the second is always 0x20), from the
// LibrePods and CAPod model tables. `modes` uses the press-and-hold bits (2 Noise Cancellation,
// 4 Transparency, 8 Adaptive). `hold` means the stem list can be edited. Only 0x24 is tested.
enum { RP_ART_PRO, RP_ART_PLAIN, RP_ART_MAX };
typedef struct { uint8_t code,art,modes,hold; } RPModel;
static const RPModel rp_models[]={
    {0x24,RP_ART_PRO,14,1},{0x14,RP_ART_PRO,14,1},{0x27,RP_ART_PRO,14,1},     // Pro 2 USB-C, Pro 2, Pro 3
    {0x0e,RP_ART_PRO,6,0},                                                    // AirPods Pro
    {0x1b,RP_ART_PLAIN,14,1},                                                 // AirPods 4 with noise cancellation
    {0x02,RP_ART_PLAIN,0,0},{0x0f,RP_ART_PLAIN,0,0},{0x13,RP_ART_PLAIN,0,0},  // AirPods 1, 2, 3
    {0x19,RP_ART_PLAIN,0,0},{0x36,RP_ART_PLAIN,0,0},{0x30,RP_ART_PLAIN,0,0},  // AirPods 4 and two newer codes
    {0x0a,RP_ART_MAX,6,0},{0x1f,RP_ART_MAX,6,0},{0x2d,RP_ART_MAX,6,0}};       // AirPods Max, Max USB-C, Max 2
static inline const RPModel *rp_lookup(unsigned code) {
    for(unsigned i=0;i<sizeof rp_models/sizeof rp_models[0];i++) if(rp_models[i].code==code) return &rp_models[i];
    return NULL;
}
static inline int rp_model(unsigned lo,unsigned hi) { return hi==0x20 && rp_lookup(lo); }
// What a set can do: by model code, or guessed from the Bluetooth name until a broadcast arrives.
static inline RPModel rp_caps(unsigned code,const char *name) {
    const RPModel *m=rp_lookup(code);
    if(m) return *m;
    if(name && strstr(name,"Max")) return (RPModel){0,RP_ART_MAX,6,0};
    if(name && !strstr(name,"Pro")) return (RPModel){0,RP_ART_PLAIN,0,0};
    return (RPModel){0,RP_ART_PRO,14,1};
}
// v3 is deliberately incompatible with the original single-timestamp snapshot.
// Only an anonymous, per-connection number crosses into either snapshot.
#define RP_EXACT "/tmp/retropods.exact3"
#define RP_REQUEST "/tmp/retropods.mode"
#define RP_SESSION "/tmp/retropods.session"
typedef struct { uint32_t session,stamp[3]; uint8_t pct[3],charging;
    uint32_t ticket,receipt,mode;
} RPExact;
typedef struct { uint32_t session,ticket,stamp,mode; } RPRequest;
// Explicit replacement lists. Local request tags are distinct from live
// listening modes. The firmware uses one mask for both Noise Control stems.
enum { RP_PAIR_CT=0x1a06, RP_PAIR_CA=0x1a0a, RP_PAIR_TA=0x1a0c, RP_ALL_THREE=0x1a0e };
static inline int rp_cycle(uint32_t v) {
    return v==RP_PAIR_CT || v==RP_PAIR_CA || v==RP_PAIR_TA || v==RP_ALL_THREE;
}
// Consume each ticket once and only on the channel that issued it.
static inline int rp_mode_valid(RPRequest r,RPExact x,uint32_t now) {
    return r.session && r.session==x.session && r.ticket && r.ticket==x.ticket &&
        r.stamp && now>=r.stamp && now-r.stamp<=3 && (r.mode==2 || r.mode==3 || r.mode==4 || rp_cycle(r.mode));
}
typedef struct {
    uint32_t stamp;
    uint8_t value,charging,conflict;
    unsigned hits;
} RPReading;
typedef struct {
    RPReading levels[3];
    uint8_t header[13],event[257];
    uint32_t used,remain,eventSize,last,blocked,observed;
    uint32_t offset;
    unsigned records,events,ads,apple,proximity,matched,near,stale;
    RPState state;
} RPStream;
static inline uint32_t be32(const uint8_t *b) {
    return ((uint32_t)b[0]<<24)|((uint32_t)b[1]<<16)|((uint32_t)b[2]<<8)|b[3];
}
static inline int fresh(uint32_t now,uint32_t then) {
    return then && now>=then && now-then<RP_TTL;
}
// Collapse reports by normalized level, never by address. One physical set can
// advertise from both sides. A contradictory close reading suppresses that field.
static inline int level(RPReading *r,unsigned value,unsigned charging,uint32_t stamp) {
    if(value>10) return 0;
    if(!r->hits || stamp-r->stamp>=3) *r=(RPReading){stamp,value,charging,0,1};
    else if(value!=r->value) {
        *r=(RPReading){stamp,value,charging,1,1};
        return 1;
    } else {
        r->hits++;
        if(stamp-r->stamp>=2) r->conflict=0;
        if(!r->conflict) r->stamp=stamp;
        r->charging=charging;
    }
    return 0;
}
static inline void observe(RPStream *s,const uint8_t *m,int rssi,uint32_t stamp,uint32_t now) {
    s->matched++;
    s->observed=stamp;
    if(!fresh(now,stamp)) s->stale++;
    if(!fresh(now,stamp) || stamp<s->last || rssi>=0 || rssi < -67) return;
    s->near++;
    s->last=stamp;
    unsigned a=m[8]&15,b=m[8]>>4,c=m[9]>>4;
    int normal=m[7]&0x20;
    const RPModel *model=rp_lookup(m[5]);
    if(model && model->art==RP_ART_MAX) {
        // Headphones: one battery in the low nibble, shown in the first slot. Charging bit unverified.
        if(level(&s->levels[0],a,c&1,stamp)) s->blocked=stamp;
        s->levels[1]=s->levels[2]=(RPReading){0};
    } else {
        if(level(&s->levels[0],normal?a:b,!!(c&(normal?1:2)),stamp)) s->blocked=stamp;
        if(level(&s->levels[1],normal?b:a,!!(c&(normal?2:1)),stamp)) s->blocked=stamp;
        if(level(&s->levels[2],m[9]&15,!!(c&4),stamp)) s->blocked=stamp;
    }
    unsigned v[3]={15,15,15},bits=0;
    RPState out={stamp,0x20,0,0,0,m[5]};
    for(int i=0;i<3;i++) {
        RPReading *r=&s->levels[i];
        if(r->conflict || r->hits<2 || !fresh(now,r->stamp)) continue;
        v[i]=r->value;
        if(r->charging) bits|=1u<<i;
        if(r->stamp<out.stamp) out.stamp=r->stamp;
        out.valid=1;
    }
    out.pods=(v[1]<<4)|v[0];
    out.kase=(bits<<4)|v[2];
    s->state=out.valid?out:(RPState){0};
}
// iOS 6 PacketLogger measures seconds since boot. Estimate the origin from
// the least-delayed complete record in this live FIFO, never from a saved file.
// Unix timestamps already in the same clock domain require no adjustment.
static inline uint32_t eventTime(RPStream *s,uint32_t now) {
    uint32_t stamp=be32(s->header+4);
    if(!stamp || stamp>=1000000000U || now<1000000000U) return stamp;
    uint32_t offset=now-stamp;
    if(!s->offset || offset<s->offset) s->offset=offset;
    return s->offset+stamp;
}
static inline void parseEvent(RPStream *s,uint32_t now) {
    const uint8_t *e=s->event;
    size_t n=s->eventSize;
    s->events++;
    if(n<4 || e[0]!=0x3e || e[1]>n-2 || e[2]!=2 || !e[3]) return;
    n=(size_t)e[1]+2;
    s->ads++;
    size_t pos=4;
    // Validate the complete event before accepting any report.
    for(unsigned r=0;r<e[3];r++) {
        if(n-pos<10 || e[pos+8]>31 || e[pos+8]>n-pos-10) return;
        pos+=10+e[pos+8];
    }
    if(pos!=n) return;
    pos=4;
    for(unsigned r=0;r<e[3];r++) {
        size_t size=e[pos+8];
        const uint8_t *ad=e+pos+9;
        pos+=10+size;
        for(size_t j=0;j<size;) {
            size_t len=ad[j++];
            if(!len || len>size-j) break;
            if(len>=12 && ad[j]==0xff) {
                const uint8_t *m=ad+j+1;
                if(m[0]==0x4c && !m[1]) {
                    s->apple++;
                    if(m[2]==7) s->proximity++;
                }
                // Require the model and the entire declared payload. Vendors use multiple lengths.
                if(m[0]==0x4c && !m[1] && m[2]==7 && m[3]>=7 && m[3]<=len-5 && m[4]==1 &&
                   rp_model(m[5],m[6]))
                    observe(s,m,(int8_t)ad[size],eventTime(s,now),now);
            }
            j+=len;
        }
    }
}
// Unknown framing fails closed. No forward search through unrelated ACL payload.
static inline int feed(RPStream *s,const uint8_t *p,size_t n,uint32_t now) {
    while(n) {
        if(s->used<13) {
            size_t k=13-s->used;
            if(k>n) k=n;
            memcpy(s->header+s->used,p,k); s->used+=k; p+=k; n-=k;
            if(s->used<13) return 1;
            uint32_t length=be32(s->header);
            if(length<9 || length>65549) return 0;
            s->remain=length-9;
            s->eventSize=(s->header[12]==1 && s->remain<=sizeof s->event)?s->remain:0;
        }
        size_t k=s->remain<n?s->remain:n;
        if(s->eventSize && k) memcpy(s->event+s->eventSize-s->remain,p,k);
        p+=k; n-=k; s->remain-=k;
        if(!s->remain) {
            eventTime(s,now);
            s->records++;
            if(s->eventSize) parseEvent(s,now);
            s->used=0;
        }
    }
    return 1;
}
#endif

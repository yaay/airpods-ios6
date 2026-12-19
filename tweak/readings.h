#pragma once
#include "../tweak-bt/stream.h"
#include "charge.h"
#include <fcntl.h>
#include <unistd.h>

typedef struct { RPState near; RPExact exact; } RPSamples;
static inline int rp_read(const char *path,void *out,size_t size) {
    int fd=open(path,O_RDONLY|O_NOFOLLOW|O_NONBLOCK);
    if(fd<0) return 0;
    int ok=read(fd,out,size)==(ssize_t)size;
    close(fd);
    return ok;
}
static inline int rp_samples(RPSamples *s) {
    int ok=rp_read(RP_STATE,&s->near,sizeof s->near);
    if(!ok) s->near=(RPState){0};
    if(!rp_read(RP_EXACT,&s->exact,sizeof s->exact)) s->exact=(RPExact){0};
    return ok;
}
static inline RPBattery rp_merge(RPSamples s,uint32_t now,uint32_t since,uint32_t session) {
    RPState n=s.near;
    RPBattery b={-1,-1,-1,0,0,0,0};
    if(n.valid==1 && n.stamp>=since && fresh(now,n.stamp)) b=rp_decode(n.status,n.pods,n.kase);
    if(!session || session!=s.exact.session) return b;
    int *value[]={&b.left,&b.right,&b.kase};
    int *charging[]={&b.leftCharging,&b.rightCharging,&b.caseCharging};
    for(int i=0;i<3;i++) {
        uint32_t t=s.exact.stamp[i];
        if(s.exact.pct[i]>100 || t<since || !fresh(now,t)) continue;
        *value[i]=s.exact.pct[i];
        *charging[i]=!!(s.exact.charging & (1u<<i));
        b.exact|=1u<<i;
    }
    return b;
}

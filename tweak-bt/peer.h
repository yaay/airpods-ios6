#pragma once
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

// Kernel pipe only. Neither the address nor a persistent derivative goes to disk.
#define RP_PEER "/tmp/retropods.peer"
typedef struct { uint32_t session,stamp; uint8_t addr[6],pad[2]; } RPPeer;
static inline int rp_parse_peer(const char *s,uint8_t out[6]) {
    if(!s) return 0;
    unsigned n=0,any=0;
    for(;*s;s++) {
        if(*s=='-' || *s==':' || *s==' ') continue;
        int c=*s|32;
        int d=*s>='0' && *s<='9'?*s-'0':c>='a' && c<='f'?c-'a'+10:-1;
        if(d<0 || n>=12) return 0;
        any|=d;
        out[n/2]=(n&1)?(out[n/2]<<4)|d:d;
        ++n;
    }
    return n==12 && any;
}
static inline int rp_matches(const uint8_t *a,const RPPeer *target,uint32_t now) {
    if(!target->session || !target->stamp || now<target->stamp || now-target->stamp>=12) return 0;
    unsigned reverse=1,any=0;
    for(int i=0;i<6;i++) {
        any|=a[i];
        if(a[i]!=target->addr[5-i]) reverse=0;
    }
    return any && (reverse || !memcmp(a,target->addr,6));
}
static inline int rp_peer_pipe(const char *path) {
    // O_RDWR keeps the reader alive during a write, including BTServer restarts.
    int fd=open(path,O_RDWR|O_NONBLOCK|O_NOFOLLOW);
    if(fd<0) return -1;
    struct stat st;
    if(fstat(fd,&st) || !S_ISFIFO(st.st_mode) || st.st_uid!=geteuid() || (st.st_mode&077)) {
        close(fd);
        return -1;
    }
    return fd;
}

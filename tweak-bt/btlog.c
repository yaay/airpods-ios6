// RetroPods 6. BTServer-only, on the 10B329 builds listed in builds.h.
// Consume a private pipe rather than polling/truncating a packet file.
#include "stream.h"
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/stat.h>
#include <mach-o/dyld.h>
#include <dlfcn.h>
#include <notify.h>
#include <stdlib.h>
#include <sys/sysctl.h>
#include <dispatch/dispatch.h>
#include <CoreFoundation/CoreFoundation.h>

void rp_aap_start(void);

#include "builds.h"

typedef int (*voidfn)(void *);

static void trail(const char *what) { (void)what;
}

// Slide of the BTServer main executable, or 1 if not found (an invalid slide we never use).
static long btserverSlide(const unsigned char **textBase) {
    uint32_t n = _dyld_image_count();
    for (uint32_t i = 0; i < n; i++) {
        const char *name = _dyld_get_image_name(i);
        if (name && strstr(name, "/BTServer")) {
            *textBase = (const unsigned char *)_dyld_get_image_header(i);
            return _dyld_get_image_vmaddr_slide(i);
        }
    }
    return 1;
}

static void publish(RPState state) {
    const char *tmp=RP_STATE ".new";
    int fd=open(tmp,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW,0600);
    if(fd<0) { trail("state-open-failed"); return; }
    int ok=write(fd,&state,sizeof state)==sizeof state;
    close(fd);
    if(!ok || rename(tmp,RP_STATE)) { trail("state-write-failed"); unlink(tmp); }
}


// Route E (BTSERVER-NOTES.md, confirmed 16 Dec). BTServer files SpringBoard's CoreBluetooth
// session as "unknown", so the card's scan never runs. While the card is open it posts
// com.retropods.scan.on/off; we then post SBApplicationNotificationStateChanged on BTServer's
// LOCAL center saying SpringBoard is foreground (8) / background (4). BTServer's own handler
// does the rest. No code patch. Other processes never see the local post.
#define FOREGROUND_LIMIT 20 // seconds; the card closes itself after 13
static dispatch_queue_t fgQueue;
static unsigned fgEpoch;
static pid_t fgPid;

static pid_t springboardPid(void) {
    int mib[4]={CTL_KERN,KERN_PROC,KERN_PROC_ALL,0};
    size_t size=0;
    if(sysctl(mib,4,0,&size,0,0)) return 0;
    struct kinfo_proc *list=malloc(size);
    if(!list) return 0;
    pid_t found=0;
    if(!sysctl(mib,4,list,&size,0,0))
        for(size_t i=0;i<size/sizeof *list;i++)
            if(!strcmp(list[i].kp_proc.p_comm,"SpringBoard")) { found=list[i].kp_proc.p_pid; break; }
    free(list);
    return found;
}

static CFStringRef sbName(const char *name) {
    CFStringRef *p=dlsym(RTLD_DEFAULT,name);
    return p?*p:0;
}

static void appState(pid_t pid,int state) {
    CFStringRef name=sbName("SBApplicationNotificationStateChanged"),stateKey=sbName("SBApplicationStateKey"),
        pidKey=sbName("SBApplicationStateProcessIDKey"),idKey=sbName("SBApplicationStateDisplayIDKey");
    if(!name || !stateKey || !pidKey || !idKey || !pid) { trail("fg-unavailable"); return; }
    int p=pid;
    CFNumberRef s=CFNumberCreate(0,kCFNumberSInt32Type,&state),n=CFNumberCreate(0,kCFNumberSInt32Type,&p);
    const void *keys[]={stateKey,pidKey,idKey};
    const void *vals[]={s,n,CFSTR("com.apple.springboard")};
    CFDictionaryRef info=CFDictionaryCreate(0,keys,vals,3,&kCFTypeDictionaryKeyCallBacks,&kCFTypeDictionaryValueCallBacks);
    CFNotificationCenterPostNotification(CFNotificationCenterGetLocalCenter(),name,0,info,true);
    CFRelease(info); CFRelease(n); CFRelease(s);
}

// All on fgQueue. Off is idempotent; any newer on/off retires older ticks via fgEpoch.
static void foregroundOff(void) {
    if(!fgPid) return;
    appState(fgPid,4);
    fgPid=0;
    trail("fg-off");
}

// Re-post every 2 s while the card is open: the card's CoreBluetooth session may register
// with BTServer just after "on" arrives, and BTServer ignores a state for an unknown pid.
static long fgStart;
static void fgTick(void *ctx) {
    if((unsigned)(uintptr_t)ctx!=fgEpoch || !fgPid) return;
    if(time(0)-fgStart>=FOREGROUND_LIMIT) { foregroundOff(); return; }
    appState(fgPid,8);
    dispatch_after_f(dispatch_time(DISPATCH_TIME_NOW,2000000000LL),fgQueue,ctx,fgTick);
}

static void foregroundOn(void) {
    ++fgEpoch;
    fgStart=time(0);
    if(!fgPid) { fgPid=springboardPid(); trail("fg-on"); }
    fgTick((void *)(uintptr_t)fgEpoch);
}

static void listenForCard(void) {
    int token;
    fgQueue=dispatch_queue_create("retropods.fg",0);
    if(notify_register_dispatch("com.retropods.scan.on",&token,fgQueue,^(int t){ (void)t; foregroundOn(); })
     || notify_register_dispatch("com.retropods.scan.off",&token,fgQueue,^(int t){ (void)t; ++fgEpoch; foregroundOff(); }))
        trail("fg-listen-failed");
}

static void *consume(void *arg) {
    int fd=(int)(intptr_t)arg;
    RPStream parser={0};
    RPState old={0};
    unsigned char buffer[8192];
    int valid=1, first=1;
    for(;;) {
        ssize_t n=read(fd,buffer,sizeof buffer);
        if(n<0 && errno==EINTR) continue;
        if(n<=0) { sleep(1); continue; }
        if(first) { trail("stream"); first=0; }
        uint32_t now=(uint32_t)time(0);
        if(!valid) continue; // keep draining even if framing failed
        if(!feed(&parser,buffer,(size_t)n,now)) {
            valid=0; trail("framing");
            publish((RPState){0});
            continue;
        }
        static int seen=0;
        if(parser.observed && !seen) {
            trail(fresh(now,parser.observed)?"match":"clock");
            seen=1;
        }
        if(!fresh(now,parser.state.stamp)) parser.state=(RPState){0};
        if(memcmp(&old,&parser.state,sizeof old)) {
            if(!old.valid && parser.state.valid) trail("battery");
            publish(parser.state);
            old=parser.state;
        }
    }
    return 0;
}

static void *run(void *arg) {
    (void)arg;
    const unsigned char *header = 0;
    long slide = btserverSlide(&header);
    if (!header) { trail("no image"); return 0; }
    // Link-time vmaddr of a function = its offset here; runtime = offset + slide.
    const RPBuild *build = rp_build((const uint8_t *)slide);
    if (!build) {
        trail("nomatch"); // unknown build: call nothing
        return 0;
    }
    const unsigned char *start = (const unsigned char *)(build->start + slide);
    listenForCard();
    rp_aap_start(); // one-percent battery over the AirPods control channel (aap.c)
    sleep(10);
    unlink(RP_STATE ".new");
    trail("opening");
    // The installer supplies a private pipe. Never create a capture file here.
    int fd=open(RP_PIPE,O_RDWR|O_NOFOLLOW);
    if(fd<0) { trail("no-pipe"); return 0; }
    struct stat st;
    if(fstat(fd,&st) || !S_ISFIFO(st.st_mode) || st.st_uid!=geteuid() || (st.st_mode&077)) { trail("occupied"); close(fd); return 0; }
    trail("opened");
    pthread_t reader;
    if(fd<0 || pthread_create(&reader,0,consume,(void *)(intptr_t)fd)) {
        if(fd>=0) close(fd);
        trail("reader-failed"); return 0;
    }
    pthread_detach(reader);
    trail("start");
    ((voidfn)(start+1))(0);
    publish((RPState){0}); trail("started");
    return 0;
}

__attribute__((constructor)) static void init(void) {
    trail("load");
    pthread_t t;
    if (pthread_create(&t, 0, run, 0) == 0) pthread_detach(t);
}

// RetroPods v7. SpringBoard card and foreground Settings scanner (RetroPods.plist). No method hooks.
// 1. Watches BluetoothManager notifications and shows the popup when AirPods connect.
// 2. Scans Bluetooth LE for the AirPods' proximity broadcasts to read left, right and case battery.
// 3. Draws the popup with tweak/art.c (CoreGraphics) and animates it with Core Animation.
// Built without SDK Objective-C headers, using only the declarations used are below.
#include <notify.h>
#include "art.h"
#include "../settings/CardOptions.h"
#include <objc/runtime.h>
#include <dispatch/dispatch.h>
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "readings.h"
#include "../tweak-bt/peer.h"
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
extern double CACurrentMediaTime(void); // QuartzCore
typedef struct { CGFloat m11, m12, m13, m14, m21, m22, m23, m24, m31, m32, m33, m34, m41, m42, m43, m44; } CATransform3D;

@interface RPObject
+ (id)alloc;
+ (id)layer;
+ (id)mainRunLoop;
- (void)addToRunLoop:(id)loop forMode:(id)mode;
- (void)invalidate;
+ (id)sharedInstance;
+ (id)sharedApplication;
+ (id)mainScreen;
+ (id)defaultCenter;
+ (id)stringWithUTF8String:(const char *)text;
+ (id)UUIDWithString:(id)text;
+ (id)colorWithWhite:(CGFloat)white alpha:(CGFloat)alpha;
+ (id)clearColor;
+ (id)animationWithKeyPath:(id)path;
+ (id)functionWithName:(id)name;
+ (id)functionWithControlPoints:(float)x1 :(float)y1 :(float)x2 :(float)y2;
+ (id)numberWithFloat:(float)value;
+ (id)numberWithBool:(BOOL)value;
+ (id)valueWithCGPoint:(CGPoint)point;
+ (id)arrayWithObjects:(const id *)objects count:(NSUInteger)count;
+ (id)dictionaryWithObject:(id)object forKey:(id)key;
- (id)init;
- (id)initWithFrame:(CGRect)frame;
- (id)initWithDelegate:(id)delegate queue:(id)queue;
- (CGRect)bounds;
- (CGFloat)scale;
- (BOOL)respondsToSelector:(SEL)sel;
- (NSInteger)applicationState;
- (BOOL)isLocked;
- (BOOL)isDimmed;
- (id)connectedDevices;
- (NSUInteger)count;
- (id)objectAtIndex:(NSUInteger)index;
- (id)objectForKey:(id)key;
- (id)name;
- (id)address;
- (const char *)UTF8String;
- (const void *)bytes;
- (NSUInteger)length;
- (int)intValue;
- (long)state;
- (void)scanForPeripheralsWithServices:(id)services options:(id)options;
- (void)stopScan;
- (id)addObserverForName:(id)name object:(id)object queue:(id)queue usingBlock:(void (^)(id note))block;
- (NSInteger)statusBarOrientation;
- (NSInteger)activeInterfaceOrientation;
- (void)setWindowLevel:(CGFloat)level;
- (void)setUserInteractionEnabled:(BOOL)enabled;
- (void)setHidden:(BOOL)hidden;
- (void)addSubview:(id)view;
- (void)setBackgroundColor:(id)color;
- (id)layer;
- (void)setTransform:(CGAffineTransform)transform;   // UIView
- (void)setAffineTransform:(CGAffineTransform)transform;   // CALayer
- (void)setCenter:(CGPoint)center;
- (void)setBounds:(CGRect)bounds;
- (void)setFrame:(CGRect)frame;
- (void)addSublayer:(id)layer;
- (void)setContents:(id)contents;
- (void)setContentsScale:(CGFloat)scale;
- (void)setPosition:(CGPoint)position;
- (void)setOpacity:(float)opacity;
- (void)setShadowPath:(CGPathRef)path;
- (void)setShadowOpacity:(float)opacity;
- (void)setShadowRadius:(CGFloat)radius;
- (void)setShadowOffset:(CGSize)offset;
- (void)setMasksToBounds:(BOOL)masks;
- (void)setCornerRadius:(CGFloat)radius;
- (void)setColors:(id)colors;
- (void)setStartPoint:(CGPoint)point;
- (void)setEndPoint:(CGPoint)point;
- (void)setValues:(id)values;
- (void)setKeyTimes:(id)times;
- (void)setTimingFunctions:(id)functions;
- (void)setFromValue:(id)value;
- (void)setToValue:(id)value;
- (void)setDuration:(double)seconds;
- (void)setBeginTime:(double)time;
- (void)setFillMode:(id)mode;
- (void)setRepeatCount:(float)count;
- (void)setAutoreverses:(BOOL)autoreverses;
- (void)setTimingFunction:(id)function;
- (void)addAnimation:(id)animation forKey:(id)key;
- (void)removeAllAnimations;
- (void)setAnchorPoint:(CGPoint)point;
- (void)setSublayerTransform:(CATransform3D)transform;
- (void)setMask:(id)mask;
- (void)setValue:(id)value forKeyPath:(id)path;
+ (id)mainBundle;
+ (void)begin;
+ (void)commit;
+ (void)setDisableActions:(BOOL)disable;
- (id)bundleIdentifier;
- (id)allValues;
@end

#define CLS(name) ((Class)objc_getClass(name))
typedef RPObject *Obj;

static void trail(const char *what, long value) { (void)what; (void)value; }

static id string(const char *text) { return [CLS("NSString") stringWithUTF8String:text]; }
static id number(float value) { return [CLS("NSNumber") numberWithFloat:value]; }
static id point(CGFloat x, CGFloat y) { return [CLS("NSValue") valueWithCGPoint:CGPointMake(x, y)]; }
static dispatch_time_t after(double seconds) { return dispatch_time(DISPATCH_TIME_NOW, (int64_t)(int)(seconds * 1000) * 1000000); } // int step avoids __fixdfdi

// ---------------------------------------------------------------- battery (BLE)
static RPBattery battery = {-1,-1,-1,0,0,0,0};
static RPSamples samples;
static uint32_t session;
static uint32_t openedAt;
static double openedClock;
static int timedFirst, timedFull;
static long elapsedMs(void) { return (long)((CACurrentMediaTime()-openedClock)*1000.0); }
static int scanning, enabled, pending;
static unsigned cardEpoch;
static id central;
static int waiting;

// Resolve notify dynamically because this SDK has no armv7 notify stubs.
typedef uint32_t (*RPRegister)(const char *,int *);
typedef uint32_t (*RPGet)(int,uint64_t *);
static int unlocked(void) {
    static int tried, screen=-1, lock=-1;
    static RPGet get;
    if(!tried) {
        tried=1;
        RPRegister reg=(RPRegister)dlsym(RTLD_DEFAULT,"notify_register_check");
        get=(RPGet)dlsym(RTLD_DEFAULT,"notify_get_state");
        if(reg && get) {
            if(reg("com.apple.springboard.hasBlankedScreen",&screen)) screen=-1;
            if(reg("com.apple.springboard.lockstate",&lock)) lock=-1;
        }
        trail("screenAPI",screen>=0); trail("lockAPI",lock>=0);
    }
    uint64_t hidden=0,locked=0;
    int screenOK=screen>=0 && !get(screen,&hidden);
    int lockOK=lock>=0 && !get(lock,&locked);
    if((screenOK && hidden) || (lockOK && locked)) return 0;
    if(screenOK && lockOK) return 1;
    Obj app=[CLS("UIApplication") sharedApplication];
    if ([app respondsToSelector:@selector(isDimmed)] && [app isDimmed]) return 0;
    if ([app respondsToSelector:@selector(isLocked)]) return ![app isLocked];
    return lockOK;
}

static void signalScan(int want);
static void bleState(id self, SEL cmd, id manager) {
    (void)self; (void)cmd;
    trail("ble state", [manager state]);
    if ([manager state] == 5 && scanning) { // powered on
        // 18 Dec crash reports: CoreBluetooth raised an exception on the main queue while handling
        // a message from BTServer in Settings (and SpringBoard went to safe mode), with no RetroPods
        // frame involved. Nothing here uses discoveries: the add-on reads the packet stream inside
        // BTServer. So ask only for a service nobody advertises. The radio still scans, and
        // BTServer has no discovery to send to this process. No filter, no scan.
        id filter=[CLS("CBUUID") UUIDWithString:string("8E7F1A2C-5B3D-4C6E-9F01-2A3B4C5D6E7F")];
        if (!filter) { trail("no filter",0); return; }
        [manager scanForPeripheralsWithServices:[CLS("NSArray") arrayWithObjects:&filter count:1] options:[CLS("NSDictionary")
            dictionaryWithObject:[CLS("NSNumber") numberWithBool:1] forKey:string("kCBScanOptionAllowDuplicates")]];
        // The add-on's first signal only works once BTServer knows this session.
        signalScan(1);
        if (openedClock) trail("scan ms",elapsedMs());
    }
}

static void bleFound(id self, SEL cmd, id manager, id peripheral, id advert, id strength) {
    (void)self; (void)cmd; (void)manager; (void)peripheral;
    (void)advert; (void)strength;
    // This firmware filters manufacturer data. Never pick a second RSSI-only source.
}

// SpringBoard only: tell the BTServer add-on (btlog) the card wants a scan, so BTServer treats
// SpringBoard as foreground while the card is open (Route E). The add-on times out by itself.
static int board;
static void signalScan(int want) {
    static uint32_t (*post)(const char *);
    if (!post) post=(uint32_t (*)(const char *))dlsym(RTLD_DEFAULT,"notify_post");
    if (board && post) post(want ? "com.retropods.scan.on" : "com.retropods.scan.off");
}

static void setScan(int want) {
    if (scanning==want) return;
    scanning=want;
    if (!want) { signalScan(0); [central stopScan]; return; }
    if (central) { bleState(0,0,central); return; }
    if (!dlopen("/System/Library/Frameworks/CoreBluetooth.framework/CoreBluetooth",2)) return;
    Class cls=objc_allocateClassPair(CLS("NSObject"),"RPBLEDelegate",0);
    if (!cls) return;
    class_addMethod(cls,sel_registerName("centralManagerDidUpdateState:"),(IMP)bleState,"v@:@");
    class_addMethod(cls,sel_registerName("centralManager:didDiscoverPeripheral:advertisementData:RSSI:"),(IMP)bleFound,"v@:@@@@");
    objc_registerClassPair(cls);
    central=[[CLS("CBCentralManager") alloc] initWithDelegate:[[cls alloc] init] queue:0];
}

// ---------------------------------------------------------------- drawing
static CGFloat scale = 2;
typedef void (^Painter)(CGContextRef c);

// Renders a painter into a bitmap of the given point size. Caller owns the image.
static CGImageRef render(CGSize size, Painter paint) {
    CGColorSpaceRef space = CGColorSpaceCreateDeviceRGB();
    CGContextRef c = CGBitmapContextCreate(0, (size_t)(size.width * scale), (size_t)(size.height * scale), 8, 0, space,
                                           (CGBitmapInfo)kCGImageAlphaPremultipliedLast);
    CGColorSpaceRelease(space);
    if (!c) return 0;
    CGContextScaleCTM(c, scale, scale);
    rp_flip(c, size.height);
    paint(c);
    CGImageRef image = CGBitmapContextCreateImage(c);
    CGContextRelease(c);
    return image;
}

static void setImage(Obj layer, CGImageRef image) {
    [layer setContents:(id)image];
    if (image) CGImageRelease(image);
}

static void quietly(void (^change)(void));

static Obj sprite(Obj parent, CGRect frame, CGImageRef image) {
    Obj layer = [CLS("CALayer") layer];
    [layer setFrame:frame];
    [layer setContentsScale:scale];
    setImage(layer, image);
    [parent addSublayer:layer];
    return layer;
}

// ---------------------------------------------------------------- popup
static Obj window, host, dim, panel, products, row, spinner, root;
// The card is laid out in iPad points. On a screen whose short side is narrower than the card,
// `stage` shrinks everything by `fit` and bitmaps are rendered at the shrunken pixel size.
static Obj stage;
static CGFloat fit = 1;
static CGPoint rest;          // panel centre when shown, in host coordinates
static BOOL visible;
static char title[64] = "AirPods";
// Which drawing and gauge layout to use (RP_ART_*). A nearby broadcast gives the model. Until one
// arrives the Bluetooth name decides. The model is remembered while the same name reconnects.
static int kind = RP_ART_PRO;
static void barState(const char *name);
static unsigned knownModel;
static char knownName[64];

static void dismiss(void);

// Fail closed on expired and future observations.
// Exact first: connected readings arrive under a second after the card opens (owner check,
// 17 Dec), so hold back the nearby estimates for a short grace period. After it, each gauge
// that still has no exact reading falls back to its estimate.
#define RP_EXACT_GRACE_MS 2000
static RPBattery currentBattery(void) {
    RPBattery b=rp_merge(samples,(uint32_t)time(0),openedAt,session);
    if(openedClock && elapsedMs()<RP_EXACT_GRACE_MS) {
        if(!(b.exact&1)) { b.left=-1; b.leftCharging=0; }
        if(!(b.exact&2)) { b.right=-1; b.rightCharging=0; }
        if(!(b.exact&4)) { b.kase=-1; b.caseCharging=0; }
    }
    return b;
}
static void drawRow(void);
static void drawProducts(void) {
    int k=kind;
    CGImageRef image=render(CGSizeMake(RP_MOV_W,RP_MOV_H),^(CGContextRef c){ rp_products(c,k); });
    quietly(^{ setImage(products,image); });
}
// Called when a new sample arrives. Switches the artwork if the broadcast names another model.
static void modelSeen(unsigned model) {
    if(model) knownModel=model;
    int next=rp_caps(knownModel,title).art;
    if(next==kind) return;
    kind=next;
    if(visible) { drawProducts(); drawRow(); barState(title); }
}
static void batteryChanged(void) {
    if(!timedFirst && (battery.left>=0 || battery.right>=0 || battery.kase>=0)) {
        trail("first ms",elapsedMs());
        timedFirst=1;
    }
    if(!timedFull && battery.left>=0 && battery.right>=0 && battery.kase>=0) {
        trail("full ms",elapsedMs());
        timedFull=1;
    }
    trail("battery left", battery.left);
    trail("battery right", battery.right);
    trail("battery case", battery.kase);
    if (visible) drawRow();
}

static NSInteger interfaceOrientation(void) {
    Obj app = [CLS("UIApplication") sharedApplication];
    NSInteger active = [app respondsToSelector:@selector(activeInterfaceOrientation)] ? [app activeInterfaceOrientation] : -1;
    return active >= 1 && active <= 4 ? active : [app statusBarOrientation];
}

// Turn the host view to match SpringBoard, since a bare UIWindow does not rotate.
// Interface orientation 3 is LandscapeRight (+90°) and 4 is LandscapeLeft (-90°): verified in v2.2.
static CGSize orient(void) {
    NSInteger o = interfaceOrientation();
    static const CGAffineTransform turns[] = {{1, 0, 0, 1, 0, 0}, {-1, 0, 0, -1, 0, 0}, {0, 1, -1, 0, 0, 0}, {0, -1, 1, 0, 0, 0}};
    if (o < 1 || o > 4) o = 1;
    CGRect screen = [[CLS("UIScreen") mainScreen] bounds];
    CGSize size = o > 2 ? CGSizeMake(screen.size.height, screen.size.width) : screen.size;
    [host setTransform:turns[0]];
    [host setBounds:CGRectMake(0, 0, size.width, size.height)];
    [host setCenter:CGPointMake(screen.size.width / 2, screen.size.height / 2)];
    [host setTransform:turns[o - 1]];
    quietly(^{
        [stage setBounds:CGRectMake(0, 0, size.width / fit, size.height / fit)];
        [stage setPosition:CGPointMake(size.width / 2, size.height / 2)];
    });
    return CGSizeMake(size.width / fit, size.height / fit);
}

static void touched(id self, SEL cmd, id touches, id event) { (void)self; (void)cmd; (void)touches; (void)event; dismiss(); }

static void build(void) {
    Obj screen = [CLS("UIScreen") mainScreen];
    CGRect bounds = [screen bounds];
    CGFloat side = bounds.size.width < bounds.size.height ? bounds.size.width : bounds.size.height;
    fit = side - 16 < RP_PANEL_W ? (side - 16) / RP_PANEL_W : 1;   // 304 of 320 points on a phone
    scale = [screen scale] * fit;
    // Root view that dismisses on any tap: Done, or anywhere outside the panel, like the modern popup.
    Class touchView = objc_allocateClassPair(CLS("UIView"), "RPTouchView", 0);
    class_addMethod(touchView, sel_registerName("touchesBegan:withEvent:"), (IMP)touched, "v@:@@");
    objc_registerClassPair(touchView);
    window = [[CLS("UIWindow") alloc] initWithFrame:bounds];
    [window setWindowLevel:2100]; // above alerts (2000)
    [window setBackgroundColor:[CLS("UIColor") clearColor]];
    root = [[touchView alloc] initWithFrame:bounds];
    [window addSubview:root];
    dim = [[CLS("UIView") alloc] initWithFrame:bounds];
    [dim setBackgroundColor:[CLS("UIColor") colorWithWhite:0 alpha:0.38]];
    [dim setUserInteractionEnabled:0];
    [root addSubview:dim];
    host = [[CLS("UIView") alloc] initWithFrame:bounds];
    [host setUserInteractionEnabled:0];
    [root addSubview:host];

    panel = [CLS("CALayer") layer];
    [panel setBounds:CGRectMake(0, 0, RP_PANEL_W, RP_PANEL_H)];
    [panel setContentsScale:scale];
    CGPathRef outline = rp_round_path(CGRectMake(0, 0, RP_PANEL_W, RP_PANEL_H), 16);
    [panel setShadowPath:outline]; // explicit path keeps the shadow cheap while animating
    CGPathRelease(outline);
    [panel setShadowOpacity:0.54];
    [panel setShadowRadius:24];
    [panel setShadowOffset:CGSizeMake(0, 12)];
    stage = [CLS("CALayer") layer];
    [stage setAffineTransform:(CGAffineTransform){fit, 0, 0, fit, 0, 0}];
    [[host layer] addSublayer:stage];
    [stage addSublayer:panel];
    products=sprite(panel,CGRectMake(4,RP_HEADER_H,RP_MOV_W,RP_MOV_H),
        NULL);   // drawn in show(), once the model is known
    row=sprite(panel,CGRectMake(0,RP_ROW_Y,RP_PANEL_W,RP_ROW_H),NULL);
    CGRect box=CGRectMake(RP_SPINNER_X,RP_SPINNER_Y,RP_SPINNER_SIZE,RP_SPINNER_SIZE);
    spinner=sprite(row,box,render(box.size,^(CGContextRef c){ rp_spinner(c); }));
}

// ---- animation helpers
static id ease(float x1, float y1, float x2, float y2) { return [CLS("CAMediaTimingFunction") functionWithControlPoints:x1 :y1 :x2 :y2]; }
static id smooth(void) { return ease(0.25f, 0.1f, 0.25f, 1.0f); }

// Model changes on plain CALayers otherwise start Core Animation's implicit 0.25 s animations,
// which can override the staged ones (same "position" key) or flash the lid open (key "transform").
static void quietly(void (^change)(void)) {
    [CLS("CATransaction") begin];
    [CLS("CATransaction") setDisableActions:1];
    change();
    [CLS("CATransaction") commit];
}

static void animate(Obj layer, const char *key, id anim, double delay, double duration) {
    [anim setDuration:duration];
    [anim setBeginTime:CACurrentMediaTime() + delay];
    [anim setFillMode:string("backwards")]; // entrance steps hold their first frame during the delay
    [layer addAnimation:anim forKey:string(key)];
}

static void basic(Obj layer, const char *path, const char *key, id from, id to, id curve, double delay, double duration) {
    Obj anim = [CLS("CABasicAnimation") animationWithKeyPath:string(path)];
    [anim setFromValue:from];
    [anim setToValue:to];
    [anim setTimingFunction:curve ? curve : smooth()];
    animate(layer, key, anim, delay, duration);
}

static void fade(Obj layer, float from, float to, double delay, double duration) {
    basic(layer, "opacity", "opacity", number(from), number(to), 0, delay, duration);
}

static void drawRow(void) {
    RPBattery b=currentBattery();
    int checking=rp_checking(b,waiting) && elapsedMs()>=RP_SPINNER_DELAY_MS;
    CGImageRef image=render(CGSizeMake(RP_PANEL_W,RP_ROW_H),^(CGContextRef c){
        rp_row(c,b,waiting,kind);
    });
    quietly(^{
        setImage(row,image);
        [spinner removeAllAnimations];
        [spinner setHidden:!checking];
        if(checking) {
            Obj spin=[CLS("CABasicAnimation") animationWithKeyPath:string("transform.rotation.z")];
            [spin setFromValue:number(0)];
            [spin setToValue:number(6.2831853f)];
            [spin setTimingFunction:[CLS("CAMediaTimingFunction") functionWithName:string("linear")]];
            [spin setRepeatCount:8];
            animate(spinner,"spin",spin,0,.8);
        }
        fade(row,.15,1,0,.2);
    });
}

static void reset(void) {
    [panel removeAllAnimations];
    [products removeAllAnimations];
    [[dim layer] removeAllAnimations];
    [row removeAllAnimations];
    [spinner removeAllAnimations];
}

static void entrance(CGSize size) {
    quietly(^{
        rest=CGPointMake(size.width/2,size.height-28-RP_PANEL_H/2);
        [panel setPosition:rest];
        [[dim layer] setOpacity:1];
        fade([dim layer],0,1,0,.27);
        basic(panel,"position","position",point(rest.x,size.height+RP_PANEL_H/2+16),
              [CLS("NSValue") valueWithCGPoint:rest],ease(.16,.82,.23,1.045),0,.48);
        basic(panel,"transform.scale","scale",number(.975),number(1),ease(.2,.62,.23,1),0,.4);
        fade(products,0,1,.075,.22);
        basic(products,"transform.scale","reveal",number(.92),number(1),ease(.17,.76,.28,1),.06,.42);
    });
    // Let the product animate in while the first reports arrive. Clear the last session.
    quietly(^{ [row setContents:0]; [spinner setHidden:1]; });
}

static void scheduleTick(double delay);
static void show(const char *name) {
    if (visible) return;
    RPCardOptions options=rp_options();
    if(!options.show) return;
    trail("show",visible);
    openedClock=CACurrentMediaTime();
    openedAt=(uint32_t)time(0);
    timedFirst=timedFull=0;
    visible = 1;
    waiting=1;
    samples=(RPSamples){0};
    battery=(RPBattery){-1,-1,-1,0,0,0,0};
    // Drop suffixes such as " - Find My" from the Bluetooth name.
    int n = 0;
    for (; name[n] && n < 63 && !(name[n] == ' ' && name[n + 1] == '-' && name[n + 2] == ' '); n++) title[n] = name[n];
    if(n==63) while(n && (name[n]&0xc0)==0x80) --n;
    title[n] = 0;
    // Start the same bounded scan at open instead of waiting for the next one-second tick.
    if(enabled) setScan(1);
    if (!window) build();
    reset();
    CGImageRef face = render(CGSizeMake(RP_PANEL_W, RP_PANEL_H), ^(CGContextRef c) { rp_panel(c, title); });
    quietly(^{ setImage(panel, face); });
    int same=1;
    for(int i=0;i<64 && same;i++) { same=title[i]==knownName[i]; if(!title[i]) break; }
    if(!same) { knownModel=0; memcpy(knownName,title,sizeof knownName); }
    kind=rp_caps(knownModel,title).art;
    drawProducts();
    CGSize size = orient();
    [window setHidden:0];
    entrance(size);
    unsigned mine=++cardEpoch;
    scheduleTick(.05);
    dispatch_after(after(RP_SPINNER_DELAY_MS/1000.0),dispatch_get_main_queue(),^{
        if(mine==cardEpoch && visible && rp_checking(currentBattery(),waiting)) drawRow();
    });
    dispatch_after(after(RP_CHECK_SECONDS),dispatch_get_main_queue(),^{
        if(mine!=cardEpoch || !visible) return;
        waiting=0;
        RPBattery b=currentBattery();
        if(b.left<0 || b.right<0 || b.kase<0) drawRow();
    });
    dispatch_after(after(options.seconds), dispatch_get_main_queue(), ^{ if (mine==cardEpoch) dismiss(); });
}

static void dismiss(void) {
    if (!visible) return;
    visible = 0;
    setScan(0);
    cardEpoch++;
    quietly(^{
    CGFloat below = [stage bounds].size.height + RP_PANEL_H / 2 + 30;
    basic(panel, "position", "drop", [CLS("NSValue") valueWithCGPoint:rest], point(rest.x, below), ease(0.5f, 0, 0.9f, 0.6f), 0, 0.34);
    basic(panel, "transform.scale", "shrink", number(1), number(0.92f), ease(0.5f, 0, 0.9f, 0.6f), 0, 0.34);
    [panel setPosition:CGPointMake(rest.x, below)];
    fade([dim layer], 1, 0, 0.05, 0.3);
    [[dim layer] setOpacity:0];
    });
    dispatch_after(after(0.4), dispatch_get_main_queue(), ^{
        if (visible) return; // shown again meanwhile
        [window setHidden:1];
        reset();
    });
}

// ---------------------------------------------------------------- connection
static NSInteger lastCount = -1; // -1 until the baseline is read, so a respring shows nothing. Main thread only.

static RPPeer announced;
static void announce(RPPeer peer) {
    // One serial writer, off SpringBoard's main thread. Settings can compare a
    // random connection number without receiving the device address.
    static dispatch_queue_t queue;
    if(!queue) queue=dispatch_queue_create("com.retropods.peer",NULL);
    dispatch_async(queue,^{
        static uint32_t published;
        static int initialized;
        if(!initialized || peer.session!=published) {
            const char *tmp=RP_SESSION ".new";
            unlink(tmp);
            int fd=open(tmp,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW,0600);
            if(fd>=0) {
                int ok=write(fd,&peer.session,sizeof peer.session)==sizeof peer.session;
                close(fd);
                if(ok && !rename(tmp,RP_SESSION)) { initialized=1; published=peer.session; }
                else unlink(tmp);
            }
        }
        int fd=rp_peer_pipe(RP_PEER);
        if(fd>=0) { (void)write(fd,&peer,sizeof peer); close(fd); }
    });
}
static NSInteger airPods(const char **name,RPPeer *target) {
    Obj manager = [CLS("BluetoothManager") sharedInstance];
    if (![manager respondsToSelector:@selector(connectedDevices)]) return 0;
    Obj list = [manager connectedDevices];
    NSInteger found = 0;
    for (NSUInteger i = 0; i < [list count]; i++) {
        Obj device=[list objectAtIndex:i];
        const char *text = [[device name] UTF8String];
        if(text && strstr(text,"AirPods") && [device respondsToSelector:@selector(address)])
            target->session=rp_parse_peer([[device address] UTF8String],target->addr);
        if (text && strstr(text, "AirPods")) { if (!found && name) *name = text; found++; }
    }
    return found;
}

// Tell every app which AirPods glyph to draw in the status bar (tweak/bar.m). No name turns it off.
// The option is read only when the connection changes, so a new setting applies on the next connect.
static void barState(const char *name) {
    static int token=-1,registered;
    if(!registered) { registered=1; if(notify_register_check("com.retropods.bar",&token)) token=-1; }
    if(token<0) return;
    uint64_t want=name && rp_options().bar ? (uint64_t)rp_caps(knownModel,name).art+1 : 0, have=0;
    notify_get_state(token,&have);
    if(have==want) return;
    notify_set_state(token,want);
    notify_post("com.retropods.bar");
}

static void check(void) {
    const char *name = "AirPods";
    RPPeer next={0};
    NSInteger count = airPods(&name,&next);
    if(count!=1 || !next.session) next=(RPPeer){0};
    else if(session && !memcmp(announced.addr,next.addr,6)) next.session=session;
    else next.session=arc4random()|1u;
    if(session!=next.session && lastCount==1) dismiss();
    session=next.session;
    next.stamp=(uint32_t)time(0);
    announced=next;
    announce(next);
    if (count != lastCount) trail("count", count);
    if (lastCount == 0 && count == 1 && unlocked()) show(name);
    if (count != 1) dismiss();
    if (count != lastCount) barState(count == 1 ? name : NULL);
    lastCount = count;
}

// One timer for lock checks, scan windows and coalesced background state reads.
// No raw packets cross into SpringBoard. Only the add-on publishes this snapshot.
static void scanTick(void);
static void scheduleTick(double delay) {
    // Opening a card supersedes the idle tick without starting a second timer chain.
    static unsigned ticket;
    unsigned mine=++ticket;
    dispatch_after(after(delay),dispatch_get_main_queue(),^{ if(ticket==mine) scanTick(); });
}
static void scanTick(void) {
    static int phase=0,previous=-1;
    int awake=unlocked();
    // Renew from BluetoothManager even with the card disabled. Losing the
    // SpringBoard observer stops the channel within a bounded interval.
    if(session && (uint32_t)time(0)-announced.stamp>=4) check();
    if(awake!=previous) { trail("awake",awake); previous=awake; }
    if(!awake) { dismiss(); phase=0; }
    int observing=awake && (lastCount==0 || visible);
    setScan(enabled && awake && visible);
    if(observing) { phase++; if(phase==10) phase=0; } else phase=0;
    if(observing && !pending && (!enabled || visible || phase==1)) {
        pending=1;
        unsigned epoch=cardEpoch;
        dispatch_async(dispatch_get_global_queue(0,0), ^{
            RPSamples snapshot={0};
            int ok=rp_samples(&snapshot);
            dispatch_async(dispatch_get_main_queue(), ^{
                pending=0;
                enabled=ok;
                if(!visible || epoch!=cardEpoch || lastCount!=1) return;
                samples=snapshot;
                modelSeen(snapshot.near.valid==1?snapshot.near.model:0);
                RPBattery next=currentBattery();
                if(memcmp(&battery,&next,sizeof next)) { battery=next; batteryChanged(); }
            });
        });
    }
    // Only poll faster during the initial wait. Keep the idle cadence unchanged.
    int collecting=visible && waiting && (battery.left<0 || battery.right<0 || battery.kase<0);
    scheduleTick(collecting ? (elapsedMs()<1000 ? .08 : .25) : 1);
}

// No preference changes or hooks. A fresh foreground session gets a single scan.
static unsigned scanSession;
static void foregroundScan(void) {
    unsigned session=++scanSession;
    if([[CLS("UIApplication") sharedApplication] applicationState]!=0) return;
    dispatch_async(dispatch_get_global_queue(0,0),^{
        int ready=access(RP_STATE,R_OK)==0;
        dispatch_async(dispatch_get_main_queue(),^{
            if(!ready || session!=scanSession || [[CLS("UIApplication") sharedApplication] applicationState]!=0) return;
            setScan(1);
            dispatch_after(after(45),dispatch_get_main_queue(),^{ if(session==scanSession) setScan(0); });
        });
    });
}

__attribute__((constructor)) static void start(void) {
    const char *bundle = [[[CLS("NSBundle") mainBundle] bundleIdentifier] UTF8String];
    if(bundle && !strcmp(bundle,"com.apple.Preferences")) {
        dispatch_after(after(1),dispatch_get_main_queue(),^{
            trail("settings",6);
            [[CLS("NSNotificationCenter") defaultCenter] addObserverForName:string("RetroPodsRefreshSettings") object:0 queue:0
                usingBlock:^(id note) { (void)note; dispatch_async(dispatch_get_main_queue(),^{ foregroundScan(); }); }];
            [[CLS("NSNotificationCenter") defaultCenter] addObserverForName:string("UIApplicationDidBecomeActiveNotification") object:0 queue:0
                usingBlock:^(id note) { (void)note; dispatch_async(dispatch_get_main_queue(),^{ foregroundScan(); }); }];
            [[CLS("NSNotificationCenter") defaultCenter] addObserverForName:string("UIApplicationWillResignActiveNotification") object:0 queue:0
                usingBlock:^(id note) { (void)note; dispatch_async(dispatch_get_main_queue(),^{ ++scanSession; setScan(0); }); }];
            foregroundScan();
        });
        return;
    }
    if (!bundle || strcmp(bundle,"com.apple.springboard")) return;
    board = 1;
    trail("start", 7);
    if (!dlopen("/System/Library/PrivateFrameworks/BluetoothManager.framework/BluetoothManager", 2)) return trail("no framework", 0);
    // Nothing runs until SpringBoard has finished launching.
    dispatch_after(after(10), dispatch_get_main_queue(), ^{
        trail("baseline", 0);
        check();
        // Names confirmed by the v2.1 trail. queue:nil runs on the posting thread without making it
        // wait (v1's main-queue observer hung SpringBoard at boot).
        const char *names[] = {"BluetoothDeviceConnectSuccessNotification",
                               "BluetoothDeviceDisconnectSuccessNotification",
                               "BluetoothConnectionStatusChangedNotification"};
        for (int i = 0; i < 3; i++)
            [[CLS("NSNotificationCenter") defaultCenter] addObserverForName:string(names[i]) object:0 queue:0
                usingBlock:^(id note) { (void)note; dispatch_async(dispatch_get_main_queue(), ^{ check(); }); }];

        scanTick(); // start the burst loop so case-opens are captured
    });
}

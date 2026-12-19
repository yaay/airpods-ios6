// PreferenceLoader bundle. Mode requests cross a private FIFO to the paired add-on.
#import <Foundation/Foundation.h>
#import <objc/runtime.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>
#include "CardOptions.h"
#include "../tweak-bt/stream.h"
#include "../tweak/readings.h"
#include "../tweak-bt/peer.h"
#ifndef RP_PANEL_TEST
#import <UIKit/UIKit.h>
#include "Hero.h"
#endif

@interface PSSpecifier : NSObject
#ifdef RP_PANEL_TEST
{ @public SEL action; }
#endif
+ (id)groupSpecifierWithName:(NSString *)title;
+ (id)preferenceSpecifierNamed:(NSString *)name target:(id)target set:(SEL)set
                          get:(SEL)get detail:(Class)detail cell:(int)cell edit:(Class)edit;
- (void)setProperty:(id)value forKey:(NSString *)key;
- (void)setValues:(NSArray *)values titles:(NSArray *)titles;
- (NSString *)name;
@end
@interface PSListController : NSObject
#ifdef RP_PANEL_TEST
{ id _specifiers; }
#endif
- (void)viewWillAppear:(BOOL)animated;
- (void)viewWillDisappear:(BOOL)animated;
- (void)reloadSpecifier:(id)specifier animated:(BOOL)animated;
- (void)reloadSpecifiers;
- (void)setTitle:(NSString *)name;
- (id)specifier;
- (id)table;
- (id)tableView:(id)table cellForRowAtIndexPath:(id)path;
- (void)tableView:(id)table didSelectRowAtIndexPath:(id)path;
- (id)tableView:(id)table willSelectRowAtIndexPath:(id)path;
- (BOOL)tableView:(id)table shouldHighlightRowAtIndexPath:(id)path;
@end
@interface RPManager : NSObject
+ (id)sharedInstance;
- (NSArray *)connectedDevices;
- (NSString *)name;
@end
enum { RPLink=1, RPList=2, RPValue=4, RPSwitch=6 };
static id row(NSString *name,id owner,SEL set,SEL get,Class detail,int type) {
    return [PSSpecifier preferenceSpecifierNamed:name target:owner set:set get:get detail:detail cell:type edit:Nil];
}

// PSListController owns its mutable cache. Resolve the iOS 6 ivar by name at runtime.
@interface RPBasePage : PSListController
- (NSArray *)rows;
@end
@implementation RPBasePage
- (NSArray *)rows { return @[]; }
- (NSArray *)specifiers {
    Ivar slot=class_getInstanceVariable([PSListController class],"_specifiers");
    if(!slot) return @[];
    id items=object_getIvar(self,slot);
    if(!items) {
        items=[[self rows] mutableCopy];
        object_setIvar(self,slot,items);
    }
    return items;
}
@end

@interface RPCardPage : RPBasePage
@end
@implementation RPCardPage
- (id)showCard:(id)s { (void)s; return @(rp_options().show!=0); }
- (id)duration:(id)s { (void)s; return @(rp_options().seconds); }
- (id)statusIcon:(id)s { (void)s; return @(rp_options().bar!=0); }
- (void)setStatusIcon:(NSNumber *)value specifier:(id)s {
    (void)s;
    CFPreferencesSetAppValue(RP_BAR,[value boolValue]?kCFBooleanTrue:kCFBooleanFalse,RP_PREFS);
    CFPreferencesAppSynchronize(RP_PREFS);
}
- (void)setShowCard:(NSNumber *)value specifier:(id)s {
    (void)s;
    CFPreferencesSetAppValue(RP_SHOW,[value boolValue]?kCFBooleanTrue:kCFBooleanFalse,RP_PREFS);
    CFPreferencesAppSynchronize(RP_PREFS);
}
- (void)setDuration:(NSNumber *)value specifier:(id)s {
    (void)s;
    int seconds=[value intValue];
    if(seconds!=6 && seconds!=10 && seconds!=13) return;
    CFPreferencesSetAppValue(RP_SECONDS,(CFNumberRef)@(seconds),RP_PREFS);
    CFPreferencesAppSynchronize(RP_PREFS);
}
- (NSArray *)rows {
    PSSpecifier *group=[PSSpecifier groupSpecifierWithName:@"Connection Card"];
    [group setProperty:@"Show the battery card when your AirPods connect to this iPad. Tap anywhere to dismiss it early." forKey:@"footerText"];
    PSSpecifier *duration=row(@"Display Time",self,@selector(setDuration:specifier:),@selector(duration:),NSClassFromString(@"PSListItemsController"),RPList);
    [duration setValues:@[@6,@10,@13] titles:@[@"6 seconds",@"10 seconds",@"13 seconds"]];
    PSSpecifier *bar=[PSSpecifier groupSpecifierWithName:@"Status Bar"];
    [bar setProperty:@"Shows an AirPods shape in place of the headset battery icon while your AirPods are connected. This part loads into every app. Changes apply the next time your AirPods connect." forKey:@"footerText"];
    return @[group,row(@"Show on Connect",self,@selector(setShowCard:specifier:),@selector(showCard:),Nil,RPSwitch),duration,
        bar,row(@"AirPods Icon",self,@selector(setStatusIcon:specifier:),@selector(statusIcon:),Nil,RPSwitch)];
}
@end

// What this iPad last set. The AirPods don't report either value on this channel.
#define RP_MODE_KEY CFSTR("ListeningMode")
#define RP_HOLD_KEY CFSTR("HoldModes")
static int stored(CFStringRef key) {
    Boolean valid=0;
    int value=(int)CFPreferencesGetAppIntegerValue(key,RP_PREFS,&valid);
    return valid?value:0;
}
static void store(CFStringRef key,int value) {
    CFPreferencesSetAppValue(key,(CFNumberRef)@(value),RP_PREFS);
    CFPreferencesAppSynchronize(RP_PREFS);
}
// Segment and row order, as on Apple's page: Transparency, Adaptive, Noise Cancellation.
static const int rpModes[3]={3,4,2};
static const int rpBits[3]={4,8,2};      // the same modes in the shared press-and-hold mask
static NSString *const rpTitles[3]={@"Transparency",@"Adaptive",@"Noise Cancellation"};
// Model code from the last nearby broadcast (tweak-bt/stream.h). Until one arrives, the
// connected name decides what the set can do: which artwork, which modes, an editable stem list.
#define RP_MODEL_KEY CFSTR("Model")
static NSString *connectedName(void);
static RPModel caps(void) { return rp_caps((unsigned)stored(RP_MODEL_KEY),[connectedName() UTF8String]); }
static BOOL hasAdaptive(void) { return (caps().modes&8)!=0; }
// Fills `out` with the positions in rpModes that this model offers, in display order.
static int shownModes(int out[3]) {
    int n=0,modes=caps().modes;
    for(int i=0;i<3;i++) if(modes&rpBits[i]) out[n++]=i;
    return n;
}

#ifndef RP_PANEL_TEST
// Draw into our own bitmap, like the card does, so shadows match the Mac preview.
static UIImage *render(CGSize size,void (^paint)(CGContextRef c)) {
    CGFloat scale=[[UIScreen mainScreen] scale];
    CGColorSpaceRef space=CGColorSpaceCreateDeviceRGB();
    CGContextRef c=CGBitmapContextCreate(NULL,(size_t)(size.width*scale),(size_t)(size.height*scale),8,0,space,(CGBitmapInfo)kCGImageAlphaPremultipliedLast);
    CGColorSpaceRelease(space);
    if(!c) return nil;
    CGContextScaleCTM(c,scale,scale);
    CGContextTranslateCTM(c,0,size.height);
    CGContextScaleCTM(c,1,-1);
    paint(c);
    CGImageRef image=CGBitmapContextCreateImage(c);
    CGContextRelease(c);
    if(!image) return nil;
    UIImage *out=[UIImage imageWithCGImage:image scale:scale orientation:UIImageOrientationUp];
    CGImageRelease(image);
    return out;
}
static UIImage *modeIcon(int mode,CGFloat r,CGFloat g,CGFloat b) {
    return render(CGSizeMake(34,30),^(CGContextRef c) {
        CGContextSetRGBFillColor(c,r,g,b,1);
        CGContextSetRGBStrokeColor(c,r,g,b,1);
        rp_mode_icon(c,mode,17,15);
    });
}
static UILabel *caption(NSString *text,CGFloat size,NSInteger alignment) {
    UILabel *label=[[[UILabel alloc] initWithFrame:CGRectZero] autorelease];
    [label setText:text];
    [label setFont:[UIFont boldSystemFontOfSize:size]];
    [label setTextColor:[UIColor colorWithRed:.298f green:.337f blue:.424f alpha:1]];   // iOS 6 group header ink
    [label setShadowColor:[UIColor whiteColor]];
    [label setShadowOffset:CGSizeMake(0,1)];
    [label setBackgroundColor:[UIColor clearColor]];
    [label setTextAlignment:alignment];
    [label setAdjustsFontSizeToFitWidth:YES];
    return label;
}

// Table header: AirPods and case with battery gauges, then the Listening Mode control.
enum { RP_ART_W=420 };
// The art is drawn for a 420-point strip. A phone's short side is narrower, so shrink it there.
// Using the short side keeps the header height the same in both orientations.
static CGFloat heroFit(void) {
    CGSize s=[[UIScreen mainScreen] bounds].size;
    CGFloat side=MIN(s.width,s.height);
    return side<RP_ART_W?side/RP_ART_W:1;
}
static CGFloat heroHeight(void) { return floorf(RP_HERO_H*heroFit()); }
@interface RPHeroView : UIView {
    UIImageView *art;
    UILabel *title,*names[3],*note;
    UISegmentedControl *control;
    RPBattery drawn;
    int drawnConnected,drawnKind,painted;
    int shown[3],count;      // rpModes positions behind each segment
}
- (id)initWithFrame:(CGRect)frame target:(id)target;
- (void)show:(RPBattery)battery connected:(BOOL)connected mode:(int)mode enabled:(BOOL)enabled note:(NSString *)text;
- (int)pickedMode;
- (CGFloat)wanted;
- (void)detach;
@end
@implementation RPHeroView
- (void)paint:(int)mode {
    if(painted==mode+1) return;
    painted=mode+1;
    for(int i=0;i<count;i++) {
        int m=rpModes[shown[i]];
        UIImage *icon=m==mode?modeIcon(m,1,1,1):modeIcon(m,.30f,.34f,.42f);
        if(icon) [control setImage:icon forSegmentAtIndex:i];
    }
}
// Rebuild the segments when the set of modes for this model changes.
- (void)arrange {
    int next[3],n=shownModes(next);
    if(n==count) return;
    count=n; painted=0;
    [control removeAllSegments];
    [title setHidden:!n]; [control setHidden:!n]; [note setHidden:!n];   // battery-only models
    for(int i=0;i<3;i++) {
        if(i<n) {
            shown[i]=next[i];
            [control insertSegmentWithTitle:rpTitles[next[i]] atIndex:i animated:NO];
            [names[i] setText:rpTitles[next[i]]];
        }
        [names[i] setHidden:i>=n];
    }
    [self setNeedsLayout];
}
- (id)initWithFrame:(CGRect)frame target:(id)target {
    if(!(self=[super initWithFrame:frame])) return nil;
    [self setBackgroundColor:[UIColor clearColor]];
    [self setAutoresizingMask:UIViewAutoresizingFlexibleWidth];
    art=[[[UIImageView alloc] initWithFrame:CGRectZero] autorelease];
    [self addSubview:art];
    title=caption(@"Listening Mode",17,NSTextAlignmentLeft);
    [self addSubview:title];
    control=[[[UISegmentedControl alloc] initWithItems:@[]] autorelease];
    [control addTarget:target action:@selector(modePicked:) forControlEvents:UIControlEventValueChanged];
    [self addSubview:control];
    for(int i=0;i<3;i++) {
        names[i]=caption(rpTitles[i],13,NSTextAlignmentCenter);
        [self addSubview:names[i]];
    }
    note=caption(@"",14,NSTextAlignmentCenter);
    [note setFont:[UIFont systemFontOfSize:14]];
    [self addSubview:note];
    drawnConnected=-1; count=-1;
    [self arrange];
    [self paint:0];
    return self;
}
- (void)layoutSubviews {
    [super layoutSubviews];
    CGFloat w=[self bounds].size.width;
    CGFloat m=w<=400?10:MAX(31,MIN(45,w*.06f));     // iOS 6 grouped table margin
    CGFloat each=(w-2*m)/(count?count:3);
    CGFloat h=heroHeight(),aw=floorf(RP_ART_W*heroFit());
    [art setFrame:CGRectMake(floorf((w-aw)/2),0,aw,h)];
    [title setFrame:CGRectMake(m+9,h+4,w-2*m-18,22)];
    [control setFrame:CGRectMake(m,h+32,w-2*m,44)];
    for(int i=0;i<3;i++) [names[i] setFrame:CGRectMake(m+i*each+2,h+81,each-4,18)];
    [note setFrame:CGRectMake(m,h+103,w-2*m,18)];
}
- (void)show:(RPBattery)battery connected:(BOOL)connected mode:(int)mode enabled:(BOOL)enabled note:(NSString *)text {
    int kind=caps().art;
    if(drawnConnected!=(int)connected || drawnKind!=kind || memcmp(&drawn,&battery,sizeof battery)) {
        drawn=battery; drawnConnected=connected; drawnKind=kind;
        CGFloat f=heroFit();
        UIImage *picture=render(CGSizeMake(floorf(RP_ART_W*f),heroHeight()),^(CGContextRef c) { CGContextScaleCTM(c,f,f); rp_hero(c,RP_ART_W,battery,connected,kind); });
        if(picture) [art setImage:picture];
    }
    [self arrange];
    NSInteger index=-1;     // UISegmentedControlNoSegment
    for(int i=0;i<count;i++) if(rpModes[shown[i]]==mode) index=i;
    if([control selectedSegmentIndex]!=index) [control setSelectedSegmentIndex:index];
    [self paint:mode];
    [control setEnabled:enabled];
    [control setAlpha:enabled?1:.55f];
    [note setText:text];
}
- (int)pickedMode {
    NSInteger index=[control selectedSegmentIndex];
    return index>=0 && index<count?rpModes[shown[index]]:0;
}
- (CGFloat)wanted { return heroHeight()+(count>0?126:14); }
- (void)detach { [control removeTarget:nil action:NULL forControlEvents:UIControlEventAllEvents]; }
@end
#endif

// Match the popup's single-connection guard. Names and readings stay in memory.
static NSString *connectedName(void) {
    Class manager=NSClassFromString(@"BluetoothManager");
    if(![manager respondsToSelector:@selector(sharedInstance)]) return nil;
    id instance=[manager sharedInstance];
    if(![instance respondsToSelector:@selector(connectedDevices)]) return nil;
    NSString *one=nil;
    for(id device in [instance connectedDevices]) {
        if(![device respondsToSelector:@selector(name)]) continue;
        NSString *name=[device name];
        if(!name || [name rangeOfString:@"AirPods"].location==NSNotFound) continue;
        if(one) return nil;
        one=[[name componentsSeparatedByString:@" - "] objectAtIndex:0];
    }
    return one;
}

static NSString *charge(int value,int charging,int exact) {
    if(value<0) return @"Unavailable";
    NSString *band=value==0 && !exact ? @"<10%" : [NSString stringWithFormat:@"%d%%",value];
    if(!exact && value>0) band=[@"≈" stringByAppendingString:band];
    return charging ? [band stringByAppendingString:@"  ·  Charging"] : band;
}

// All three pages share the same one-use ticket. Keep a pending request
// across navigation so an acknowledgement can reach the next visible page.
// Reads, writes and UI updates are serialized on the main thread.
static RPRequest pending;
@interface RPAirPodsPage : RPBasePage {
    BOOL holdShown;     // the Press and Hold rows are in the list
    NSTimer *timer;
    NSArray *values;
    unsigned generation;
    BOOL reading,refreshAgain;
    BOOL queueFailed;
#ifndef RP_PANEL_TEST
    RPHeroView *hero;
#endif
}
- (void)refresh:(NSTimer *)sender;
- (BOOL)sendMode:(uint32_t)mode;
- (void)updateHoldStatus:(NSString *)status;
@end
// Left and Right open the same list: the AirPods keep one shared set of modes for both stems.
@interface RPHoldPage : RPAirPodsPage { @public int mask; }
- (void)toggle:(int)bit;
@end
static NSString *sentStatus(uint32_t value) {
    switch(value) {
        case 2:return @"Noise Cancellation Sent";
        case 3:return @"Transparency Sent";
        case 4:return @"Adaptive Sent";
        case RP_PAIR_CT:return @"Cancellation + Transparency Sent";
        case RP_PAIR_CA:return @"Cancellation + Adaptive Sent";
        case RP_PAIR_TA:return @"Transparency + Adaptive Sent";
        case RP_ALL_THREE:return @"All Three Sent";
        default:return @"Ready";
    }
}
@implementation RPAirPodsPage
- (BOOL)cyclePage { return NO; }
- (void)updateHoldStatus:(NSString *)status { (void)status; }
- (id)modeStatus:(id)s { (void)s; return values?[values objectAtIndex:5]:@"Waiting"; }
- (BOOL)sendMode:(uint32_t)mode {
    if(!timer || pending.ticket) return NO;
    if(!connectedName()) { [self refresh:nil]; return NO; }
    RPExact x={0};
    uint32_t session=0;
    if(!rp_read(RP_SESSION,&session,sizeof session) || !rp_read(RP_EXACT,&x,sizeof x) ||
       !session || x.session!=session || !x.ticket || x.ticket==x.receipt) { [self refresh:nil]; return NO; }
    RPRequest request={session,x.ticket,(uint32_t)time(0),mode};
    int fd=rp_peer_pipe(RP_REQUEST);
    queueFailed=fd<0 || write(fd,&request,sizeof request)!=sizeof request;
    if(fd>=0) close(fd);
    if(!queueFailed) pending=request;
    [self refresh:nil];
    return !queueFailed;
}
- (void)cancelNoise:(id)s { (void)s; [self sendMode:2]; }
- (void)hearRoom:(id)s { (void)s; [self sendMode:3]; }
- (void)adapt:(id)s { (void)s; [self sendMode:4]; }
- (id)holdValue:(id)s { (void)s; return @"Listening Mode"; }
#ifndef RP_PANEL_TEST
- (void)modePicked:(id)sender {
    (void)sender;
    int mode=[hero pickedMode];
    if(mode && ![self sendMode:mode]) [self refresh:nil];   // refused: the refresh puts the selection back
}
#endif
- (id)left:(id)s { (void)s; return [values objectAtIndex:2]; }
- (id)right:(id)s { (void)s; return [values objectAtIndex:3]; }
- (id)chargingCase:(id)s { (void)s; return [values objectAtIndex:4]; }
- (id)nameValue:(id)s { (void)s; return [values objectAtIndex:0]; }
- (id)status:(id)s { (void)s; return [values objectAtIndex:1]; }
- (NSArray *)rows {
    PSSpecifier *about=[PSSpecifier groupSpecifierWithName:nil];
    [about setProperty:@"≈ marks a nearby estimate in 10% steps. Listening Mode highlights the last mode set from this iPad. Changes made with a stem don’t appear here." forKey:@"footerText"];
    PSSpecifier *hold=[PSSpecifier groupSpecifierWithName:@"Press and Hold AirPods"];
    [hold setProperty:@"Press and hold the stem to cycle between listening modes." forKey:@"footerText"];
    RPModel model=caps();
    if(!model.modes) [about setProperty:@"≈ marks a nearby estimate in 10% steps." forKey:@"footerText"];
    holdShown=model.hold;
    id items[7]; NSUInteger n=0;
    items[n++]=about;
    items[n++]=row(@"Name",self,NULL,@selector(nameValue:),Nil,RPValue);
    if(holdShown) {
        items[n++]=hold;
        items[n++]=row(@"Left",self,NULL,@selector(holdValue:),[RPHoldPage class],RPLink);
        items[n++]=row(@"Right",self,NULL,@selector(holdValue:),[RPHoldPage class],RPLink);
    }
    items[n++]=[PSSpecifier groupSpecifierWithName:nil];
    items[n++]=row(@"Connection Card",self,NULL,NULL,[RPCardPage class],RPLink);
    return [NSArray arrayWithObjects:items count:n];
}
// Rebuild the list when the connected model gains or loses the Press and Hold rows.
- (void)syncRows {
    if([self cyclePage] || caps().hold==holdShown) return;
    Ivar slot=class_getInstanceVariable([PSListController class],"_specifiers");
    if(!slot) return;
    if([self respondsToSelector:@selector(reloadSpecifiers)]) [(id)self reloadSpecifiers];
    else { [(id)object_getIvar(self,slot) release]; object_setIvar(self,slot,nil); }
}
- (void)refresh:(NSTimer *)sender {
    (void)sender;
    if(!timer) return;
    if(reading) { refreshAgain=YES; return; }
    reading=YES;
    unsigned epoch=generation;
    dispatch_async(dispatch_get_global_queue(0,0),^{
        RPSamples snapshot={0};
        rp_samples(&snapshot);
        uint32_t token=0;
        if(!rp_read(RP_SESSION,&token,sizeof token)) token=0;
        dispatch_async(dispatch_get_main_queue(),^{
            if(generation!=epoch || !timer) return;
            reading=NO;
            if(refreshAgain) { refreshAgain=NO; [self refresh:nil]; return; }
            NSString *name=connectedName();
            RPState near=snapshot.near;
            if(name && near.valid==1 && near.model && fresh((uint32_t)time(0),near.stamp) && stored(RP_MODEL_KEY)!=near.model)
                store(RP_MODEL_KEY,near.model);
            [self syncRows];
            RPBattery b=name?rp_merge(snapshot,(uint32_t)time(0),0,token):(RPBattery){-1,-1,-1,0,0,0,0};
            RPExact x=snapshot.exact;
            BOOL linked=name && token && token==x.session;
            if(!name || (pending.ticket && token!=pending.session)) {
                pending=(RPRequest){0}; queueFailed=NO;
            } else if(pending.ticket) {
                uint32_t now=(uint32_t)time(0);
                if(now<pending.stamp || now-pending.stamp>=5) {
                    pending=(RPRequest){0}; queueFailed=YES;
                } else if(linked && x.receipt==pending.ticket) {
                    // Only transport completion for this exact command commits a selection.
                    queueFailed=x.mode!=pending.mode;
                    if(!queueFailed) {
                        if(rp_cycle(x.mode)) store(RP_HOLD_KEY,(int)(x.mode&14));
                        else if(x.mode>=2 && x.mode<=4) store(RP_MODE_KEY,(int)x.mode);
                    }
                    pending=(RPRequest){0};
                }
            }
            NSString *status=!name?@"Not Connected":pending.ticket?@"Sending…":
                queueFailed?@"Try Again":!linked || !x.ticket?@"Waiting for AirPods":
                x.receipt?sentStatus(x.mode):@"Ready";
            NSArray *next=@[name?:@"AirPods",name?@"Connected":@"Not Connected",
                charge(b.left,b.leftCharging,b.exact&1),charge(b.right,b.rightCharging,b.exact&2),charge(b.kase,b.caseCharging,b.exact&4),status];
#ifndef RP_PANEL_TEST
            if(hero) {
                BOOL quiet=!name || [status isEqual:@"Ready"] || [status hasSuffix:@"Sent"];
                [hero show:b connected:name!=nil mode:name && !pending.ticket?stored(RP_MODE_KEY):(pending.ticket?[hero pickedMode]:0)
                   enabled:linked && x.ticket && !pending.ticket note:quiet?@"":status];
                CGRect frame=[hero frame];
                if(frame.size.height!=[hero wanted] && [self respondsToSelector:@selector(table)]) {
                    frame.size.height=[hero wanted];
                    [hero setFrame:frame];
                    [[self table] setTableHeaderView:hero];     // assigning again applies the new height
                }
            }
#endif
            if([self cyclePage]) [self updateHoldStatus:status];
            if([values isEqualToArray:next]) return;
            NSArray *old=values;
            values=[next copy];
            NSArray *items=[self specifiers];
            if([self cyclePage]) { [old release]; return; }    // no list values on that page
            // Battery and mode live in the header. Only the Name row is a list value.
            if(![[old objectAtIndex:0] isEqual:[next objectAtIndex:0]] && [items count]>1)
                [self reloadSpecifier:[items objectAtIndex:1] animated:NO];
            [old release];
        });
    });
}
- (void)viewWillAppear:(BOOL)animated {
    [super viewWillAppear:animated];
    NSString *side=[self cyclePage]?[[self specifier] name]:nil;
    [self setTitle:[self cyclePage]?(side?:@"Press and Hold"):@"AirPods"];
#ifndef RP_PANEL_TEST
    if(![self cyclePage] && !hero && [self respondsToSelector:@selector(table)]) {
        UITableView *table=[self table];
        if([table isKindOfClass:[UITableView class]]) {
            hero=[[RPHeroView alloc] initWithFrame:CGRectMake(0,0,[table bounds].size.width,heroHeight()+126) target:self];
            [table setTableHeaderView:hero];
        }
    }
#endif
#ifndef RP_PANEL_TEST
    static void *framework;
    if(!framework) framework=dlopen("/System/Library/PrivateFrameworks/BluetoothManager.framework/BluetoothManager",RTLD_LAZY);
#endif
    [[NSNotificationCenter defaultCenter] postNotificationName:@"RetroPodsRefreshSettings" object:nil];
    if(!timer) timer=[NSTimer scheduledTimerWithTimeInterval:1 target:self selector:@selector(refresh:) userInfo:nil repeats:YES];
    [self refresh:nil];
}
- (void)viewWillDisappear:(BOOL)animated {
    ++generation; queueFailed=NO;
    [timer invalidate]; timer=nil; reading=refreshAgain=NO;
    [values release]; values=nil;
    [super viewWillDisappear:animated];
}
- (void)dealloc {
#ifndef RP_PANEL_TEST
    [hero detach];
    [hero release];
#endif
    [values release];
    [super dealloc];
}
@end

@implementation RPHoldPage
- (BOOL)cyclePage { return YES; }
// Display the last completed cycle, or a local default until one is sent.
static int modeCount(int m) { return !!(m&2)+!!(m&4)+!!(m&8); }
static int savedMask(void) {
    if(!hasAdaptive()) return 6;     // only Noise Cancellation and Transparency exist
    int saved=stored(RP_HOLD_KEY)&14;
    return modeCount(saved)>=2?saved:6;
}
- (void)toggle:(int)bit {
    if(bit!=2 && bit!=4 && bit!=8) return;
    if(bit==8 && !hasAdaptive()) return;
    int next=(mask^bit)&14;
    if(modeCount(next)<2) return;
    [self sendMode:0x1a00|(uint32_t)next];
}
- (NSArray *)rows {
    PSSpecifier *list=[PSSpecifier groupSpecifierWithName:@"Listening Mode"];
    int order[3],n=shownModes(order);
    [list setProperty:n==3?@"Select at least two modes. Both AirPods share this list. Checkmarks update after the iPad sends a change."
                          :@"These AirPods switch between these two modes. Both AirPods share this list." forKey:@"footerText"];
    // Placeholders keep the row count. The cells themselves are plain table cells (below),
    // because link cells without a detail page did not respond to taps on iOS 6.
    id items[4]={list};
    for(int i=0;i<n;i++) items[i+1]=row(rpTitles[order[i]],self,NULL,NULL,Nil,RPLink);
    return [NSArray arrayWithObjects:items count:(NSUInteger)n+1];
}
- (void)viewWillAppear:(BOOL)animated {
    mask=savedMask();
    [super viewWillAppear:animated];
#ifndef RP_PANEL_TEST
    UITableView *table=[self respondsToSelector:@selector(table)]?[self table]:nil;
    if([table isKindOfClass:[UITableView class]]) {
        UILabel *note=[[[UILabel alloc] initWithFrame:CGRectMake(0,0,[table bounds].size.width,32)] autorelease];
        [note setTextAlignment:NSTextAlignmentCenter];
        [note setBackgroundColor:[UIColor clearColor]];
        [note setFont:[UIFont systemFontOfSize:14]];
        [note setTextColor:[UIColor colorWithRed:.22f green:.33f blue:.53f alpha:1]];
        [table setTableFooterView:note];
        [table reloadData];
    }
#endif
}
#ifndef RP_PANEL_TEST
- (void)mark:(UITableViewCell *)cell row:(NSInteger)row {
    int order[3],n=shownModes(order);
    if(row<0 || row>=n) return;
    int index=order[row];
    static UIImage *icons[3];
    if(!icons[index]) icons[index]=[modeIcon(rpModes[index],.22f,.33f,.53f) retain];
    BOOL on=(mask&rpBits[index])!=0;
    [[cell imageView] setImage:icons[index]];
    [cell setAccessoryType:on?UITableViewCellAccessoryCheckmark:UITableViewCellAccessoryNone];
    [[cell textLabel] setTextColor:on?[UIColor colorWithRed:.22f green:.33f blue:.53f alpha:1]:[UIColor blackColor]];
}
static BOOL modeRow(NSIndexPath *path) { int order[3]; return [path section]==0 && [path row]>=0 && [path row]<shownModes(order); }
- (id)tableView:(UITableView *)table cellForRowAtIndexPath:(NSIndexPath *)path {
    if(!modeRow(path)) return [super tableView:table cellForRowAtIndexPath:path];
    static NSString *const kind=@"RPModeRow";
    UITableViewCell *cell=[table dequeueReusableCellWithIdentifier:kind];
    if(!cell) cell=[[[UITableViewCell alloc] initWithStyle:UITableViewCellStyleDefault reuseIdentifier:kind] autorelease];
    int order[3]; shownModes(order);
    [[cell textLabel] setText:rpTitles[order[[path row]]]];
    [cell setSelectionStyle:UITableViewCellSelectionStyleBlue];
    [self mark:cell row:[path row]];
    return cell;
}
// Make sure nothing upstream blocks selection of the three mode rows.
- (id)tableView:(UITableView *)table willSelectRowAtIndexPath:(NSIndexPath *)path {
    if(modeRow(path)) return path;
    return [PSListController instancesRespondToSelector:_cmd]?[super tableView:table willSelectRowAtIndexPath:path]:path;
}
- (BOOL)tableView:(UITableView *)table shouldHighlightRowAtIndexPath:(NSIndexPath *)path {
    if(modeRow(path)) return YES;
    return [PSListController instancesRespondToSelector:_cmd]?[super tableView:table shouldHighlightRowAtIndexPath:path]:YES;
}
- (void)tableView:(UITableView *)table didSelectRowAtIndexPath:(NSIndexPath *)path {
    if(!modeRow(path)) { [super tableView:table didSelectRowAtIndexPath:path]; return; }
    [table deselectRowAtIndexPath:path animated:YES];
    int order[3]; shownModes(order);
    [self toggle:rpBits[order[[path row]]]];
}
#endif
- (void)updateHoldStatus:(NSString *)status {
    int confirmed=savedMask();
#ifdef RP_PANEL_TEST
    (void)status;
    mask=confirmed;
#else
    UITableView *table=[self respondsToSelector:@selector(table)]?[self table]:nil;
    if(![table isKindOfClass:[UITableView class]]) return;
    UILabel *note=(UILabel *)[table tableFooterView];
    if([note isKindOfClass:[UILabel class]]) {
        NSString *message=[status isEqual:@"Try Again"]?@"Send unconfirmed. Try again.":status;
        if([status isEqual:@"Ready"] || [status hasSuffix:@"Sent"]) message=@"";
        [note setText:message];
    }
    if(mask==confirmed) return;
    mask=confirmed;
    for(NSInteger i=0;i<3;i++) {
        UITableViewCell *cell=[table cellForRowAtIndexPath:[NSIndexPath indexPathForRow:i inSection:0]];
        if(cell) [self mark:cell row:i];
    }
#endif
}
@end

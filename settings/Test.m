// Exercise the real controller logic with fake framework classes and preferences.
#import <Foundation/Foundation.h>
#include "../tweak-bt/stream.h"
#include <assert.h>
static const char *fixture;
#undef RP_STATE
#define RP_STATE fixture
#undef RP_EXACT
#undef RP_REQUEST
#define RP_REQUEST "build/fixture.mode"
#undef RP_SESSION
#define RP_EXACT "build/fixture.exact"
#define RP_SESSION "build/fixture.session"
static NSMutableDictionary *prefs;
static void setTest(CFStringRef key,CFTypeRef value,CFStringRef domain){
    assert([(NSString *)domain isEqual:@"com.retropods.card"]);
    [prefs setObject:(id)value forKey:(NSString *)key];
}
static int getTest(CFStringRef key,CFStringRef domain,Boolean *valid){
    (void)domain;
    id o=[prefs objectForKey:(NSString *)key]; *valid=o!=nil; return [o intValue];
}
#define CFPreferencesSetAppValue setTest
#define CFPreferencesGetAppIntegerValue getTest
#define CFPreferencesGetAppBooleanValue getTest
#define CFPreferencesAppSynchronize(d) ((void)0)
#define RP_PANEL_TEST
#include "Panel.m"
@implementation PSListController
- (void)viewWillAppear:(BOOL)animated {}
- (void)viewWillDisappear:(BOOL)animated {}
- (void)reloadSpecifier:(id)specifier animated:(BOOL)animated { assert(specifier); }
- (void)reloadSpecifiers { [_specifiers release]; _specifiers=nil; }    // the real one also reloads the table
- (void)setTitle:(NSString *)name {}
- (id)specifier { return nil; }
- (id)table { return nil; }
- (id)tableView:(id)table cellForRowAtIndexPath:(id)path { return nil; }
- (void)tableView:(id)table didSelectRowAtIndexPath:(id)path {}
- (id)tableView:(id)table willSelectRowAtIndexPath:(id)path { return path; }
- (BOOL)tableView:(id)table shouldHighlightRowAtIndexPath:(id)path { return YES; }
- (void)dealloc { [_specifiers release]; [super dealloc]; }
@end
@implementation PSSpecifier
- (NSString *)name { return nil; }
+ (id)groupSpecifierWithName:(NSString *)title { return [[[self alloc] init] autorelease]; }
+ (id)preferenceSpecifierNamed:(NSString *)name target:(id)target set:(SEL)set get:(SEL)get detail:(Class)detail cell:(int)cell edit:(Class)edit {
    if(set) assert([target respondsToSelector:set]);
    if(get) assert([target respondsToSelector:get]);
    if(cell==RPList) assert(detail);
    return [[[self alloc] init] autorelease];
}
- (void)setProperty:(id)value forKey:(NSString *)key {}
- (void)setValues:(NSArray *)values titles:(NSArray *)titles { assert(values.count==3 && titles.count==3); }
@end
@interface PSListItemsController : NSObject @end
@implementation PSListItemsController @end
static int count=1;
@interface BluetoothManager : NSObject @end
@implementation BluetoothManager
+ (id)sharedInstance { return self; }
+ (NSArray *)connectedDevices { return count==0 ? @[] : count==1 ? @[self] : @[self,self]; }
+ (NSString *)name { return @"Test AirPods Pro - Find My"; }
@end
static void settle(void) {
    [[NSRunLoop mainRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:.12]];
}
static void publish(RPState s){
    assert([[NSData dataWithBytes:&s length:sizeof s] writeToFile:[NSString stringWithUTF8String:fixture] atomically:YES]);
}
int main(int argc,char **argv) {
    @autoreleasepool {
        assert(argc==2); fixture=argv[1];
        unlink(RP_EXACT); unlink(RP_SESSION);
        prefs=[NSMutableDictionary dictionary];
        RPCardPage *card=[RPCardPage new];
        assert([[card specifiers] count]==5 && [card specifiers]==[card specifiers]);
        assert(![[card statusIcon:nil] boolValue]);          // the status bar glyph is off until asked for
        [card setStatusIcon:@YES specifier:nil]; assert([[card statusIcon:nil] boolValue] && rp_options().bar);
        [card setStatusIcon:@NO specifier:nil]; assert(!rp_options().bar);
        assert([[card showCard:nil] boolValue] && [[card duration:nil] intValue]==13);
        [card setShowCard:@NO specifier:nil]; assert(!rp_options().show);
        [card setShowCard:@YES specifier:nil]; assert(rp_options().show);
        for(NSNumber *n in @[@6,@10,@13]) {
            [card setDuration:n specifier:nil]; assert([[card duration:nil] isEqual:n]);
        }
        [card setDuration:@99 specifier:nil]; assert(rp_options().seconds==13);
        prefs[@"CardSeconds"]=@123; assert(rp_options().seconds==13);
        [card release];
        RPAirPodsPage *page=[RPAirPodsPage new];
        assert([[page specifiers] count]==7);
        assert([[page holdValue:nil] isEqual:@"Listening Mode"]);
        RPState state={(uint32_t)time(0),0x20,0xA8,0x10,1,0};
        publish(state); [page viewWillAppear:NO]; settle();
        assert([[page nameValue:nil] isEqual:@"Test AirPods Pro"]);
        assert([[page left:nil] isEqual:@"≈80%  ·  Charging"]);
        assert([[page right:nil] isEqual:@"≈100%"]);
        assert([[page chargingCase:nil] isEqual:@"<10%"]);
        uint32_t token=42, now=state.stamp;
        RPExact x={token,{now,now-16,now},{93,95,0},1,123,0,0};
        assert([[NSData dataWithBytes:&x length:sizeof x] writeToFile:@RP_EXACT atomically:YES]);
        assert([[NSData dataWithBytes:&token length:sizeof token] writeToFile:@RP_SESSION atomically:YES]);
        [page refresh:nil]; settle();
        assert([[page left:nil] isEqual:@"93%  ·  Charging"]);
        assert([[page right:nil] isEqual:@"≈100%"]);
        assert([[page chargingCase:nil] isEqual:@"0%"]);
        unlink(RP_REQUEST); assert(!mkfifo(RP_REQUEST,0600));
        int fd=rp_peer_pipe(RP_REQUEST); assert(fd>=0);
        assert([[page modeStatus:nil] isEqual:@"Ready"]);
        [page hearRoom:nil]; [page cancelNoise:nil]; settle();
        RPRequest req;
        assert(read(fd,&req,sizeof req)==sizeof req && req.mode==3 && req.ticket==123);
        assert(read(fd,&req,sizeof req)<0 && [[page modeStatus:nil] isEqual:@"Sending…"]);
        x.receipt=123; x.mode=3; x.ticket=456;
        assert([[NSData dataWithBytes:&x length:sizeof x] writeToFile:@RP_EXACT atomically:YES]);
        [page refresh:nil]; settle();
        assert([[page modeStatus:nil] isEqual:@"Transparency Sent"] && [prefs[@"ListeningMode"] intValue]==3);
        [page cancelNoise:nil]; settle();
        assert(read(fd,&req,sizeof req)==sizeof req && req.mode==2 && req.ticket==456);
        x.receipt=456; x.mode=2; x.ticket=789;
        assert([[NSData dataWithBytes:&x length:sizeof x] writeToFile:@RP_EXACT atomically:YES]);
        [page refresh:nil]; settle();
        assert([[page modeStatus:nil] isEqual:@"Noise Cancellation Sent"] && [prefs[@"ListeningMode"] intValue]==2);
        [page adapt:nil]; settle();
        assert(read(fd,&req,sizeof req)==sizeof req && req.mode==4 && req.ticket==789);
        x.receipt=789; x.mode=4; x.ticket=790;
        assert([[NSData dataWithBytes:&x length:sizeof x] writeToFile:@RP_EXACT atomically:YES]);
        [page refresh:nil]; settle();
        assert([[page modeStatus:nil] isEqual:@"Adaptive Sent"] && [prefs[@"ListeningMode"] intValue]==4);
        [page viewWillDisappear:NO];
        // Refused deselection must leave the FIFO and preference store untouched.
        RPHoldPage *hold=[RPHoldPage new];
        assert([[hold specifiers] count]==4);
        [hold viewWillAppear:NO]; settle();
        assert(read(fd,&req,sizeof req)<0 && hold->mask==6 && !prefs[@"HoldModes"]);
        [hold toggle:4]; [hold toggle:2]; [hold toggle:99];
        assert(read(fd,&req,sizeof req)<0 && !pending.ticket && !prefs[@"HoldModes"]);
        struct { int bit; unsigned sent; int mask; } steps[]={
            {8,0x1a0e,14},{8,0x1a06,6}, // deselect Adaptive from all three
            {8,0x1a0e,14},{4,0x1a0a,10},{2,0,10},{4,0x1a0e,14},{8,0x1a06,6},{2,0,6}};
        for(unsigned i=0;i<sizeof steps/sizeof steps[0];i++) {
            int oldMask=hold->mask,oldSaved=[prefs[@"HoldModes"] intValue];
            [hold toggle:steps[i].bit]; settle();
            assert(hold->mask==oldMask && [prefs[@"HoldModes"] intValue]==oldSaved);
            if(!steps[i].sent) { assert(read(fd,&req,sizeof req)<0 && !pending.ticket); continue; }
            assert(read(fd,&req,sizeof req)==sizeof req && req.ticket==x.ticket && req.mode==steps[i].sent);
            [hold toggle:8]; assert(read(fd,&req,sizeof req)<0);
            x.receipt=req.ticket; x.mode=req.mode; x.ticket++;
            assert([[NSData dataWithBytes:&x length:sizeof x] writeToFile:@RP_EXACT atomically:YES]);
            [hold refresh:nil]; settle();
            assert(hold->mask==steps[i].mask && [prefs[@"HoldModes"] intValue]==steps[i].mask);
            assert([[hold modeStatus:nil] isEqual:sentStatus(x.mode)]);
        }
        // Neither a timeout, a late receipt, nor a mismatched command may change the list.
        [hold toggle:8]; settle(); assert(read(fd,&req,sizeof req)==sizeof req);
        pending.stamp-=5;
        [hold refresh:nil]; settle();
        assert([[hold modeStatus:nil] isEqual:@"Try Again"] && !pending.ticket);
        x.receipt=req.ticket; x.mode=req.mode; x.ticket++;
        assert([[NSData dataWithBytes:&x length:sizeof x] writeToFile:@RP_EXACT atomically:YES]);
        [hold refresh:nil]; settle();
        assert(hold->mask==6 && [prefs[@"HoldModes"] intValue]==6);
        [hold toggle:8]; settle(); assert(read(fd,&req,sizeof req)==sizeof req);
        x.receipt=req.ticket; x.mode=RP_PAIR_CA; x.ticket++;
        assert([[NSData dataWithBytes:&x length:sizeof x] writeToFile:@RP_EXACT atomically:YES]);
        [hold refresh:nil]; settle();
        assert(!pending.ticket && hold->mask==6 && [prefs[@"HoldModes"] intValue]==6);
        [hold toggle:8]; settle(); assert(read(fd,&req,sizeof req)==sizeof req);
        unlink(RP_SESSION); [hold refresh:nil]; settle();
        assert(!pending.ticket && hold->mask==6 && [prefs[@"HoldModes"] intValue]==6);
        assert([[NSData dataWithBytes:&token length:sizeof token] writeToFile:@RP_SESSION atomically:YES]);
        assert([prefs[@"ListeningMode"] intValue]==4);      // a list request never changes the stored mode
        [hold viewWillDisappear:NO]; [hold release];
        RPHoldPage *again=[RPHoldPage new];
        [again viewWillAppear:NO]; settle(); assert(again->mask==6);
        unlink(RP_SESSION);
        [again toggle:8]; settle(); assert(again->mask==6 && read(fd,&req,sizeof req)<0);   // not linked: unchanged
        assert([[NSData dataWithBytes:&token length:sizeof token] writeToFile:@RP_SESSION atomically:YES]);
        // Leave the hold page before the transport completes. The parent can settle it once.
        [again toggle:8]; assert(read(fd,&req,sizeof req)==sizeof req && pending.ticket==req.ticket);
        [again viewWillDisappear:NO]; [again release];
        x.receipt=req.ticket; x.mode=req.mode; x.ticket++;
        assert([[NSData dataWithBytes:&x length:sizeof x] writeToFile:@RP_EXACT atomically:YES]);
        [page viewWillAppear:NO]; settle();
        assert(!pending.ticket && [prefs[@"HoldModes"] intValue]==14);
        unlink(RP_SESSION);
        [page hearRoom:nil]; settle(); assert(read(fd,&req,sizeof req)<0);
        close(fd); unlink(RP_REQUEST);
        [page refresh:nil]; settle();
        assert([[page chargingCase:nil] isEqual:@"<10%"]);
        unlink(RP_EXACT);
        state.stamp-=16;publish(state);[page refresh:nil]; settle();
        assert([[page left:nil] isEqual:@"Unavailable"]);
        state.stamp=(uint32_t)time(0);publish(state);
        for(count=0;count<=2;count+=2) {
            [page refresh:nil]; settle();
            assert([[page status:nil] isEqual:@"Not Connected"]);
            assert([[page chargingCase:nil] isEqual:@"Unavailable"]);
        }
        // A nearby broadcast records the model. The first AirPods Pro then offers two modes
        // and never sends Adaptive.
        count=1; state.model=0x0e; state.stamp=(uint32_t)time(0); publish(state);
        [page refresh:nil]; settle();
        assert([prefs[@"Model"] intValue]==0x0e && [[page specifiers] count]==4);     // no Press and Hold rows
        RPHoldPage *first=[RPHoldPage new];
        assert([[first specifiers] count]==3);
        [first viewWillAppear:NO]; settle();
        assert(first->mask==6);
        [first toggle:8]; [first toggle:4]; [first toggle:2]; settle();
        assert(!pending.ticket && first->mask==6);
        [first viewWillDisappear:NO]; [first release];
        // Plain AirPods: battery only. Headphones: two modes, no stem list.
        prefs[@"Model"]=@(0x0f); { int o[3]; assert(shownModes(o)==0 && !caps().hold && caps().art==RP_ART_PLAIN); }
        prefs[@"Model"]=@(0x0a); { int o[3]; assert(shownModes(o)==2 && !caps().hold && caps().art==RP_ART_MAX); }
        prefs[@"Model"]=@(0x27); { int o[3]; assert(shownModes(o)==3 && caps().hold); }
        [prefs removeObjectForKey:@"Model"];
        state.model=0; publish(state);
        [page refresh:nil]; settle();
        assert([[page specifiers] count]==7);
        count=1;[page refresh:nil];[page viewWillDisappear:NO];settle();
        assert([page right:nil]==nil);
        [page release];
        puts("Settings controller, switch, durations, charge, modes, press and hold, refused taps, receipt and timeout checks, expiry, disconnect, multiple sets and dismissal passed");
    }
}

#include "art.h"
#include <CoreText/CoreText.h>

static CGColorRef rgba(CGFloat r, CGFloat g, CGFloat b, CGFloat a) {
    CGColorSpaceRef space = CGColorSpaceCreateDeviceRGB();
    CGFloat parts[] = {r, g, b, a};
    CGColorRef color = CGColorCreate(space, parts);
    CGColorSpaceRelease(space);
    return color;
}

static void fill(CGContextRef c, CGFloat r, CGFloat g, CGFloat b, CGFloat a) { CGContextSetRGBFillColor(c, r, g, b, a); }

// Vertical gradient through up to 4 stops, each {position, r, g, b, a}.
static void vgradient(CGContextRef c, CGRect r, int count, const CGFloat stops[][5]) {
    CGFloat comps[20], locs[4];
    for (int i = 0; i < count; i++) {
        locs[i] = stops[i][0];
        for (int k = 0; k < 4; k++) comps[i * 4 + k] = stops[i][k + 1];
    }
    CGColorSpaceRef space = CGColorSpaceCreateDeviceRGB();
    CGGradientRef g = CGGradientCreateWithColorComponents(space, comps, locs, count);
    CGContextDrawLinearGradient(c, g, CGPointMake(0, CGRectGetMinY(r)), CGPointMake(0, CGRectGetMaxY(r)), 0);
    CGGradientRelease(g);
    CGColorSpaceRelease(space);
}

static CGPathRef rounded(CGRect r, CGFloat radius) {
    CGMutablePathRef p = CGPathCreateMutable();
    CGFloat x0 = CGRectGetMinX(r), y0 = CGRectGetMinY(r), x1 = CGRectGetMaxX(r), y1 = CGRectGetMaxY(r);
    CGPathMoveToPoint(p, 0, x0 + radius, y0);
    CGPathAddArcToPoint(p, 0, x1, y0, x1, y1, radius);
    CGPathAddArcToPoint(p, 0, x1, y1, x0, y1, radius);
    CGPathAddArcToPoint(p, 0, x0, y1, x0, y0, radius);
    CGPathAddArcToPoint(p, 0, x0, y0, x1, y0, radius);
    CGPathCloseSubpath(p);
    return p;
}

CGPathRef rp_round_path(CGRect r, CGFloat radius) { return rounded(r, radius); }



void rp_flip(CGContextRef c, CGFloat height) {
    CGContextTranslateCTM(c, 0, height);
    CGContextScaleCTM(c, 1, -1);
}

void rp_text(CGContextRef c, const char *text, CGFloat size, int bold, CGFloat x, CGFloat y,
             CGFloat align, CGFloat white, CGFloat alpha) {
    CTFontRef font = CTFontCreateWithName(bold ? CFSTR("HelveticaNeue-Bold") : CFSTR("HelveticaNeue"), size, 0);
    CGColorRef color = rgba(white, white, white, alpha);
    CFStringRef string = CFStringCreateWithCString(0, text, kCFStringEncodingUTF8);
    if (!string) string=CFStringCreateWithCString(0,"AirPods Pro",kCFStringEncodingUTF8);
    const void *keys[] = {kCTFontAttributeName, kCTForegroundColorAttributeName};
    const void *values[] = {font, color};
    CFDictionaryRef attrs = CFDictionaryCreate(0, keys, values, 2, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFAttributedStringRef attributed = CFAttributedStringCreate(0, string, attrs);
    CTLineRef line = CTLineCreateWithAttributedString(attributed);
    double width = CTLineGetTypographicBounds(line, 0, 0, 0);
    CGContextSaveGState(c);
    CGContextSetTextMatrix(c, CGAffineTransformMakeScale(1, -1)); // undo the flip for glyphs
    // iOS 6 engraving: light text gets a dark shadow above, dark text a light shadow below.
    CGColorRef shade = white > 0.5 ? rgba(0, 0, 0, 0.75) : rgba(1, 1, 1, 0.6);
    CGContextSetShadowWithColor(c, CGSizeMake(0, white > 0.5 ? 1 : -1), 0, shade);
    CGFloat shrink = width > 424 ? 424 / width : 1;
    CGContextTranslateCTM(c,x,y);
    CGContextScaleCTM(c,shrink,shrink);
    CGContextSetTextPosition(c,-width * align,0);
    CTLineDraw(line, c);
    CGContextRestoreGState(c);
    CGColorRelease(shade);
    CFRelease(line); CFRelease(attributed); CFRelease(attrs); CFRelease(string);
    CGColorRelease(color); CFRelease(font);
}

static void clipTo(CGContextRef c, CGPathRef p) { CGContextAddPath(c,p); CGContextClip(c); }
static void plate(CGContextRef c,CGRect r,CGFloat radius,int n,const CGFloat stops[][5]) {
    CGPathRef path=rounded(r,radius);
    CGContextSaveGState(c); clipTo(c,path); vgradient(c,r,n,stops);
    CGContextRestoreGState(c); CGPathRelease(path);
}
static void rule(CGContextRef c,CGFloat x,CGFloat y,CGFloat w,CGFloat h){
    fill(c,.08,.13,.2,.24); CGContextFillRect(c,CGRectMake(x,y,w,h));
    fill(c,1,1,1,.74); CGContextFillRect(c,CGRectMake(x+(w==.5?.5:0),y+(h==.5?.5:0),w,h));
}
static void grain(CGContextRef c,int top,int bottom){
    unsigned state=7869;
    for(int y=2*top;y<2*bottom;y++){
        for(int x=0;x<RP_PANEL_W;){
            state=1664525*state+1013904223;
            int w=9+((state>>16)&127);
            CGFloat tint=(state&0x100)?1:0;
            fill(c,tint,tint,tint,(tint?.055:.026)*((state>>24)/255.f));
            CGContextFillRect(c,CGRectMake(x,y*.5,w,.5));x+=w;
        }
    }
}
void rp_panel(CGContextRef c,const char *title) {
    CGRect all=CGRectMake(0,0,RP_PANEL_W,RP_PANEL_H);
    const CGFloat rim[][5]={{0,.96,.97,1,1},{.18,.51,.54,.59,1},{.86,.61,.64,.69,1},{1,.19,.22,.26,1}};
    const CGFloat silver[][5]={{0,.68,.71,.76,1},{.60,.87,.89,.91,1},{.76,.84,.86,.88,1},{1,.71,.74,.78,1}};
    const CGFloat nav[][5]={{0,.63,.69,.76,1},{.49,.43,.51,.61,1},{.505,.35,.43,.54,1},{1,.26,.34,.46,1}};
    plate(c,all,16,4,rim);
    CGRect inner=CGRectInset(all,1.5,1.5);
    CGPathRef mask=rounded(inner,14.5);CGContextSaveGState(c);clipTo(c,mask);CGPathRelease(mask);
    vgradient(c,all,4,silver);
    grain(c,249,412);
    vgradient(c,CGRectMake(0,1.5,472,52),4,nav);
    grain(c,2,52);
    fill(c,1,1,1,.47); CGContextFillRect(c,CGRectMake(0,1.5,472,1));
    fill(c,.06,.1,.17,.9); CGContextFillRect(c,CGRectMake(0,52.5,472,1.5));
    rp_text(c,title,22,1,236,35,.5,1,1);
    // Interior reveal tucked under the toolbar and the raised metal controls.
    fill(c,.25,.28,.33,1); CGContextFillRect(c,CGRectMake(3,54,466,197));
    fill(c,1,1,1,.84); CGContextFillRect(c,CGRectMake(2,251,468,1));
    rule(c,23,329,115,.5);rule(c,334,329,115,.5);
    const CGFloat bevel[][5]={{0,.10,.21,.39,1},{1,.04,.11,.25,1}};
    const CGFloat glass[][5]={{0,.43,.69,1,1},{.48,.18,.49,.93,1},{.51,.035,.35,.86,1},{1,.04,.24,.67,1}};
    CGRect button=CGRectMake(21,349,430,46);
    const CGFloat glint[][5]={{0,.99,1,1,.8},{1,.99,1,1,.22}};
    plate(c,CGRectOffset(button,0,1),9,2,glint);
    plate(c,button,9,2,bevel);
    plate(c,CGRectInset(button,1,1),8,2,glint);
    plate(c,CGRectInset(button,1.5,1.5),7.5,4,glass);
    rp_text(c,"Done",19,1,236,379,.5,1,1);
    CGContextRestoreGState(c);
}

static void gauge(CGContextRef c,CGFloat mid,const char *label,int percent,int charging,int waiting,int exact){
    CGFloat y=0;
    rp_text(c,label,14,1,mid,y+24,.5,.24,1);
    if(percent<0){
        if(!waiting) rp_text(c,"Unavailable",13,0,mid,y+48,.5,.30,1);
        return;
    }
    CGRect cell=CGRectMake(mid-43,y+35,37,17);
    const CGFloat metal[][5]={{0,.18,.21,.24,1},{.36,.42,.45,.47,1},{1,.21,.26,.31,1}};
    const CGFloat well[][5]={{0,.12,.14,.16,1},{1,.33,.37,.42,1}};
    const CGFloat white[][5]={{0,1,1,1,.6},{1,1,1,1,.95}};
    plate(c,CGRectOffset(cell,0,1),4,2,white);
    plate(c,CGRectMake(mid-7,y+40,3.5,7),1.5,3,metal);
    plate(c,cell,4,3,metal);plate(c,CGRectInset(cell,1,1),3,2,well);
    if(percent>0 || !exact){
        CGRect bar=CGRectInset(cell,1.5,1.5);bar.size.width*=percent<10?.09f:(percent*.01f);
        const CGFloat green[][5]={{0,.67,.95,.42,1},{.47,.43,.84,.19,1},{.51,.22,.72,.065,1},{1,.27,.68,.05,1}};
        const CGFloat red[][5]={{0,1,.65,.52,1},{.47,1,.35,.24,1},{.51,.9,.12,.07,1},{1,.8,.06,.04,1}};
        plate(c,bar,bar.size.width<5?1:2.5,4,percent<=20?red:green);
    }
    const CGFloat gleam[][5]={{0,1,1,1,.41},{.5,1,1,1,.05},{1,1,1,1,.15}};
    plate(c,CGRectInset(cell,.75,.75),3,3,gleam);
    if(charging && percent>=0){
        CGFloat x=mid-24.5,cy=y+43.5;
        fill(c,.07,.14,.05,.92);
        CGContextMoveToPoint(c,x+2,cy-6); CGContextAddLineToPoint(c,x-4,cy+1);
        CGContextAddLineToPoint(c,x-.5,cy+1);CGContextAddLineToPoint(c,x-2,cy+6);
        CGContextAddLineToPoint(c,x+4,cy-1);CGContextAddLineToPoint(c,x+.5,cy-1);
        CGContextClosePath(c); CGContextFillPath(c);
    }
    char text[8]={0};
    if(percent==0 && !exact) {text[0]='<';text[1]='1';text[2]='0';text[3]='%';text[4]=0;}
    if(percent>0 || exact){
        int n=0;
        if(percent==100)text[n++]='1';
        if(percent>=10)text[n++]='0'+(percent/10)%10;
        text[n++]='0'+percent%10;text[n++]='%';text[n]=0;
    }
    rp_text(c,text,16,1,mid+2,y+49,0,.14,1);
}

int rp_checking(RPBattery b,int waiting){
    return waiting && b.left<0 && b.right<0 && b.kase<0;
}

void rp_row(CGContextRef c,RPBattery b,int waiting,int kind){
    unsigned known=(b.left>=0) | ((b.right>=0)<<1) | ((b.kase>=0)<<2);
    const char *caption=!known?"Battery levels":!b.exact?"Nearby charge estimates":
        (known&~b.exact)?"Includes estimates":"Connected battery levels";
    rp_text(c,caption,13,1,236,334-RP_ROW_Y,.5,.33,1);
    if(rp_checking(b,waiting)) return;
    if(kind==RP_ART_MAX){     // headphones: one battery, kept in the first slot
        gauge(c,236,"Battery",b.left,b.leftCharging,waiting,b.exact&1);
        return;
    }
    rule(c,110,10,.5,46);rule(c,221,10,.5,46);
    gauge(c,58,"Left",b.left,b.leftCharging,waiting,b.exact&1);
    gauge(c,165,"Right",b.right,b.rightCharging,waiting,b.exact&2);
    gauge(c,334,"Case",b.kase,b.caseCharging,waiting,b.exact&4);
}

// A single small texture rotated by Core Animation while the first report is pending.
void rp_spinner(CGContextRef c){
    CGContextSaveGState(c);
    CGContextTranslateCTM(c,RP_SPINNER_SIZE/2,RP_SPINNER_SIZE/2);
    for(int i=0;i<12;i++){
        CGPathRef spoke=rounded(CGRectMake(-1,-9.5,2,5),1);
        fill(c,.12,.17,.23,.17+.067*i);
        CGContextAddPath(c,spoke);CGContextFillPath(c);CGPathRelease(spoke);
        CGContextRotateCTM(c,.523598776);
    }
    CGContextRestoreGState(c);
}


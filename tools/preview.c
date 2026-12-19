#include <stdlib.h>
// Renders a Mac preview of the RetroPods popup from tweak/art.c, at iPad 4 Retina scale.
// Build and run: sh tools/preview.sh   (writes tools/preview.png)
#include "../tweak/art.h"
#include <ImageIO/ImageIO.h>
#include <stdio.h>
#include <assert.h>
#include <string.h>

// Same cases as battery.py selfcheck(), so the Mac decoder and the device decoder agree.
static void selfcheck(void) {
    RPBattery a = rp_decode(0x2B, 0x98, 0x15);
    assert(a.left == 80 && a.right == 90 && a.kase == 50 && a.leftCharging && !a.rightCharging && !a.caseCharging);
    RPBattery b = rp_decode(0x0B, 0x98, 0x25);
    assert(b.left == 90 && b.right == 80 && b.leftCharging && !b.rightCharging);
    assert(rp_decode(0x0B, 0x98, 0x15).rightCharging);
    RPBattery c = rp_decode(0x20, 0xFF, 0x4F);
    assert(c.left == -1 && c.right == -1 && c.kase == -1 && c.caseCharging && !c.leftCharging);
    assert(rp_checking(c,1) && !rp_checking(c,0));
    assert(!rp_checking(a,1));
    c.kase=0; // A low case is a real reading, even when both buds are missing.
    assert(!rp_checking(c,1));
    c.kase=-1;c.left=100;
    assert(!rp_checking(c,1));
    c.left=-1;c.right=100;
    assert(!rp_checking(c,1));
}

int main(int argc, char **argv) {
    selfcheck();
    const char *out = argc > 1 ? argv[1] : "tools/preview.png";
    const CGFloat fit=argc>3?atof(argv[3]):1;   // e.g. 0.644 for a 320-point phone
    // Fifth argument 1: a whole 320 x 568 point screen at 2x, with the card where the tweak puts it
    // (centred, 28 design points above the bottom edge) over the dimmed background.
    const int screen=argc>5 && atoi(argv[5]);
    const CGFloat scale=2*fit,W=screen?320/fit:568,H=screen?568/fit:508;
    const int w=screen?640:(int)(W*scale),h=screen?1136:(int)(H*scale);
    CGColorSpaceRef space=CGColorSpaceCreateDeviceRGB();
    CGContextRef c=CGBitmapContextCreate(0,w,h,8,w*4,space,(CGBitmapInfo)kCGImageAlphaPremultipliedLast);
    CGContextScaleCTM(c,scale,scale);rp_flip(c,H);
    CGFloat comps[]={.35,.42,.51,1,.095,.122,.172,1};
    CGGradientRef bg=CGGradientCreateWithColorComponents(space,comps,NULL,2);
    CGContextDrawRadialGradient(c,bg,CGPointMake(W/2,0),0,CGPointMake(W/2,0),600,kCGGradientDrawsAfterEndLocation);
    CGGradientRelease(bg);
    unsigned seed=6;
    for(int j=0;j<2*(int)(W>H?W:H);j++){
        seed=seed*1664525+1013904223;
        CGFloat lum=(j%3==0)?1:0;
        CGContextSetRGBFillColor(c,lum,lum,lum, (seed>>24)*.00018);
        CGContextFillRect(c,CGRectMake(j*.5,0,.5,H));
        CGContextFillRect(c,CGRectMake(0,j*.5,W,.5));
    }
    if(screen){ CGContextSetRGBFillColor(c,0,0,0,.38); CGContextFillRect(c,CGRectMake(0,0,W,H)); }   // the tweak's dim layer
    if(screen) CGContextTranslateCTM(c,(W-RP_PANEL_W)/2,H-28-RP_PANEL_H);
    else CGContextTranslateCTM(c,48,48);
    CGContextSaveGState(c);
    CGFloat shadow[]={0,0,0,.54};
    CGColorRef dark=CGColorCreate(space,shadow);
    CGContextSetShadowWithColor(c,CGSizeMake(0,-23),52,dark);
    CGPathRef path=rp_round_path(CGRectMake(0,0,RP_PANEL_W,RP_PANEL_H),16);
    CGContextAddPath(c,path); CGContextFillPath(c); CGPathRelease(path);
    CGContextRestoreGState(c); CGColorRelease(dark);
    rp_panel(c,"AirPods Pro");
    const char *mode=argc>2?argv[2]:"ready";
    int waiting=strcmp(mode,"timeout")!=0;
    RPBattery b={100,100,0,1,1,0,0};
    if(!strcmp(mode,"exact")) b=(RPBattery){93,95,64,0,0,1,7};
    if(!strcmp(mode,"mixed")) b=(RPBattery){93,95,0,1,1,0,3};
    int opening=!strcmp(mode,"opening");
    if(opening || !strcmp(mode,"checking") || !waiting) b=(RPBattery){-1,-1,-1,0,0,0,0};
    if(!strcmp(mode,"partial")) b.kase=-1;
    CGContextSaveGState(c);
    CGContextTranslateCTM(c,0,RP_ROW_Y);
    const int kind=argc>4?atoi(argv[4]):0;   // 0 Pro, 1 plain AirPods, 2 AirPods Max
    rp_row(c,b,waiting,kind);
    if(!opening && rp_checking(b,waiting)){
        CGContextTranslateCTM(c,RP_SPINNER_X,RP_SPINNER_Y);
        rp_spinner(c);
    }
    CGContextRestoreGState(c);
    CGContextSaveGState(c);
    CGContextTranslateCTM(c,4,RP_HEADER_H);
    CGContextClipToRect(c,CGRectMake(0,0,RP_MOV_W,RP_MOV_H));
    rp_products(c,kind);
    CGContextRestoreGState(c);
    CGImageRef image=CGBitmapContextCreateImage(c);
    CFStringRef name=CFStringCreateWithCString(0,out,kCFStringEncodingUTF8);
    CFURLRef url=CFURLCreateWithFileSystemPath(0,name,kCFURLPOSIXPathStyle,0);
    CGImageDestinationRef dest=CGImageDestinationCreateWithURL(url,CFSTR("public.png"),1,0);
    CGImageDestinationAddImage(dest,image,0);
    return !CGImageDestinationFinalize(dest);
}

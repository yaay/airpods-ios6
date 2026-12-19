#pragma once
#include <CoreGraphics/CoreGraphics.h>
enum { RP_MOV_W=464, RP_MOV_H=196 };
// Backdrop with floor shadows: two for buds and case, or one for headphones.
static inline void studio(CGContextRef c,int single) {
    CGColorSpaceRef rgb=CGColorSpaceCreateDeviceRGB();
    const CGFloat colors[]={0.84,0.86,0.89,1, 0.963,0.969,0.976,1, 0.925,0.936,0.95,1, 0.818,0.838,0.864,1};
    const CGFloat locs[]={0,.26,.67,1};
    CGGradientRef bg=CGGradientCreateWithColorComponents(rgb,colors,locs,4);
    CGContextDrawLinearGradient(c,bg,CGPointZero,CGPointMake(0,RP_MOV_H),0);
    CGGradientRelease(bg);
    for(int i=single;i<2;i++){
        CGContextSaveGState(c);
        CGContextTranslateCTM(c,single?232:i?330:100,single?176:i?179:168);
        CGContextScaleCTM(c,1,.106);
        CGFloat stops[]={0.09,0.13,0.2,0.16,0.13,0.17,0.22,0.055,0.12,0.16,0.2,0};
        CGGradientRef shadow=CGGradientCreateWithColorComponents(rgb,stops,NULL,3);
        CGContextDrawRadialGradient(c,shadow,CGPointZero,0,CGPointZero,single?118:i?99:81,0);
        CGGradientRelease(shadow);
        CGContextRestoreGState(c);
    }
    CGColorSpaceRelease(rgb);
}

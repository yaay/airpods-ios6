// Mac preview of the Settings header artwork at iPad Retina scale.
// sh settings/hero-preview.sh [out.png]   (default settings/build/hero.png)
#include "Hero.h"
#include <ImageIO/ImageIO.h>
#include <stdio.h>
#include <stdlib.h>

static void row(CGContextRef c, CGFloat width, CGFloat y, RPBattery b, int connected, int selected) {
    CGContextSaveGState(c);
    CGContextTranslateCTM(c, 0, y);
    rp_hero(c, width, b, connected);
    // Stand-in for the iOS 6 segmented control, to judge the glyphs only.
    CGFloat x0 = 42, w = (width - 84) / 3, top = RP_HERO_H + 8;
    for (int i = 0; i < 3; i++) {
        static const int modes[] = {3, 4, 2};
        int on = modes[i] == selected;
        CGContextSetRGBFillColor(c, on ? .22 : .97, on ? .47 : .97, on ? .90 : .97, 1);
        CGContextFillRect(c, CGRectMake(x0 + i * w, top, w - 1, 44));
        CGFloat ink = on ? 1 : .30;
        CGContextSetRGBFillColor(c, ink, ink, on ? 1 : .36, 1);
        CGContextSetRGBStrokeColor(c, ink, ink, on ? 1 : .36, 1);
        rp_mode_icon(c, modes[i], x0 + i * w + w / 2, top + 22);
    }
    CGContextRestoreGState(c);
}

int main(int argc, char **argv) {
    const char *out = argc > 1 ? argv[1] : "settings/build/hero.png";
    const CGFloat fit = argc > 2 ? atof(argv[2]) : 1;   // e.g. 0.762 with width 420 for a phone
    const CGFloat scale = 2 * fit, W = argc > 3 ? atof(argv[3]) : 703, H = 3 * 210;
    CGColorSpaceRef space = CGColorSpaceCreateDeviceRGB();
    CGContextRef c = CGBitmapContextCreate(0, (size_t)(W * scale), (size_t)(H * scale), 8, 0, space, (CGBitmapInfo)kCGImageAlphaPremultipliedLast);
    CGContextScaleCTM(c, scale, scale);
    CGContextTranslateCTM(c, 0, H); CGContextScaleCTM(c, 1, -1);
    CGContextSetRGBFillColor(c, .886, .898, .918, 1);   // iPad grouped table background
    CGContextFillRect(c, CGRectMake(0, 0, W, H));
    row(c, W, 0, (RPBattery){61, 80, 64, 0, 0, 1, 7}, 1, 2);
    row(c, W, 210, (RPBattery){90, 15, -1, 1, 0, 0, 1}, 1, 3);
    row(c, W, 420, (RPBattery){-1, -1, -1, 0, 0, 0, 0}, 0, 0);
    CGImageRef image = CGBitmapContextCreateImage(c);
    CFStringRef path = CFStringCreateWithCString(0, out, kCFStringEncodingUTF8);
    CFURLRef url = CFURLCreateWithFileSystemPath(0, path, kCFURLPOSIXPathStyle, 0);
    CGImageDestinationRef dest = CGImageDestinationCreateWithURL(url, CFSTR("public.png"), 1, 0);
    CGImageDestinationAddImage(dest, image, 0);
    int ok = CGImageDestinationFinalize(dest);
    printf("%s %s\n", ok ? "wrote" : "failed", out);
    return !ok;
}

// Mac preview of the Settings header artwork at iPad Retina scale.
// sh settings/hero-preview.sh [out.png]   (default settings/build/hero.png)
#include "Hero.h"
#include <ImageIO/ImageIO.h>
#include <stdio.h>
#include <stdlib.h>

static int kind;   // 0 Pro, 1 plain AirPods, 2 AirPods Max
static void row(CGContextRef c, CGFloat width, CGFloat y, RPBattery b, int connected, int selected) {
    CGContextSaveGState(c);
    CGContextTranslateCTM(c, 0, y);
    rp_hero(c, width, b, connected, kind);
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

// ---- Simulated iPhone 5 screen of the whole page (fifth argument 1). Everything outside the
// header artwork is a hand-drawn stand-in for iOS 6 controls, to show layout only.
#include <CoreText/CoreText.h>
static void fillGradient(CGContextRef c, CGRect r, const CGFloat top[3], const CGFloat bottom[3]) {
    CGColorSpaceRef space = CGColorSpaceCreateDeviceRGB();
    CGFloat comps[8] = {top[0], top[1], top[2], 1, bottom[0], bottom[1], bottom[2], 1};
    CGGradientRef g = CGGradientCreateWithColorComponents(space, comps, NULL, 2);
    CGContextSaveGState(c);
    CGContextClipToRect(c, r);
    CGContextDrawLinearGradient(c, g, CGPointMake(0, CGRectGetMinY(r)), CGPointMake(0, CGRectGetMaxY(r)), 0);
    CGContextRestoreGState(c);
    CGGradientRelease(g); CGColorSpaceRelease(space);
}
static void roundPath(CGContextRef c, CGRect r, CGFloat radius) {
    CGFloat x0 = CGRectGetMinX(r), y0 = CGRectGetMinY(r), x1 = CGRectGetMaxX(r), y1 = CGRectGetMaxY(r);
    CGContextMoveToPoint(c, x0 + radius, y0);
    CGContextAddArcToPoint(c, x1, y0, x1, y1, radius);
    CGContextAddArcToPoint(c, x1, y1, x0, y1, radius);
    CGContextAddArcToPoint(c, x0, y1, x0, y0, radius);
    CGContextAddArcToPoint(c, x0, y0, x1, y0, radius);
    CGContextClosePath(c);
}
// Baseline text. align 0 left, .5 centre, 1 right. shadow +1 white below, -1 dark above, 0 none.
static void label(CGContextRef c, const char *s, CGFloat size, int bold, CGFloat x, CGFloat y, CGFloat align,
                  CGFloat r, CGFloat g, CGFloat b, int shadow, CGFloat fit) {
    CTFontRef font = CTFontCreateWithName(bold ? CFSTR("Helvetica-Bold") : CFSTR("Helvetica"), size, 0);
    CGColorSpaceRef space = CGColorSpaceCreateDeviceRGB();
    CGFloat ink[4] = {r, g, b, 1};
    CGColorRef color = CGColorCreate(space, ink);
    CFStringRef string = CFStringCreateWithCString(0, s, kCFStringEncodingUTF8);
    const void *keys[] = {kCTFontAttributeName, kCTForegroundColorAttributeName}, *values[] = {font, color};
    CFDictionaryRef attrs = CFDictionaryCreate(0, keys, values, 2, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFAttributedStringRef attributed = CFAttributedStringCreate(0, string, attrs);
    CTLineRef line = CTLineCreateWithAttributedString(attributed);
    CGFloat width = (CGFloat)CTLineGetTypographicBounds(line, 0, 0, 0), shrink = fit > 0 && width > fit ? fit / width : 1;
    CGContextSaveGState(c);
    if (shadow) {
        CGFloat tone[4] = {shadow > 0, shadow > 0, shadow > 0, shadow > 0 ? .9 : .45};
        CGColorRef shade = CGColorCreate(space, tone);
        CGContextSetShadowWithColor(c, CGSizeMake(0, shadow > 0 ? -1 : 1), 0, shade);
        CGColorRelease(shade);
    }
    CGContextTranslateCTM(c, x, y);
    CGContextScaleCTM(c, shrink, -shrink);
    CGContextSetTextMatrix(c, CGAffineTransformIdentity);
    CGContextSetTextPosition(c, -width * align, 0);
    CTLineDraw(line, c);
    CGContextRestoreGState(c);
    CFRelease(line); CFRelease(attributed); CFRelease(attrs); CFRelease(string);
    CGColorRelease(color); CGColorSpaceRelease(space); CFRelease(font);
}
// One grouped-table block of `rows` cells starting at y. Returns the y below it.
static CGFloat group(CGContextRef c, CGFloat y, int rows, const char *names[], const char *values[], const int chevron[]) {
    CGRect box = CGRectMake(10, y, 300, 44 * rows);
    CGContextSetRGBFillColor(c, 1, 1, 1, 1);
    roundPath(c, box, 9); CGContextFillPath(c);
    CGContextSetRGBStrokeColor(c, .67, .67, .68, 1);
    CGContextSetLineWidth(c, 1);
    roundPath(c, CGRectInset(box, .5, .5), 9); CGContextStrokePath(c);
    for (int i = 0; i < rows; i++) {
        CGFloat top = y + 44 * i;
        if (i) { CGContextSetRGBFillColor(c, .86, .86, .87, 1); CGContextFillRect(c, CGRectMake(11, top, 298, 1)); }
        label(c, names[i], 17, 1, 20, top + 28, 0, 0, 0, 0, 0, 0);
        if (values[i]) label(c, values[i], 17, 0, chevron[i] ? 281 : 299, top + 28, 1, .22, .33, .53, 0, 150);
        if (chevron[i]) {
            CGContextSetRGBStrokeColor(c, .50, .52, .55, 1);
            CGContextSetLineWidth(c, 2.6);
            CGContextSetLineJoin(c, kCGLineJoinMiter);
            CGContextMoveToPoint(c, 290, top + 15.5); CGContextAddLineToPoint(c, 296.5, top + 22);
            CGContextAddLineToPoint(c, 290, top + 28.5); CGContextStrokePath(c);
        }
    }
    return y + 44 * rows;
}
static void page(CGContextRef c) {
    const CGFloat W = 320, H = 568, ink[3] = {.298, .337, .424};
    // Grouped table background with pinstripes.
    CGContextSetRGBFillColor(c, .773, .80, .827, 1);
    CGContextFillRect(c, CGRectMake(0, 0, W, H));
    CGContextSetRGBFillColor(c, 1, 1, 1, .13);
    for (CGFloat x = 0; x < W; x += 5) CGContextFillRect(c, CGRectMake(x, 0, 2, H));
    // Header artwork, scaled as on a phone, then the Listening Mode control.
    const CGFloat f = W / 420, top = 64, h = 106;
    CGContextSaveGState(c);
    CGContextTranslateCTM(c, 0, top);
    CGContextScaleCTM(c, f, f);
    rp_hero(c, 420, (RPBattery){93, 95, 64, 0, 0, 1, 7}, 1, kind);
    CGContextRestoreGState(c);
    label(c, "Listening Mode", 17, 1, 19, top + h + 21, 0, ink[0], ink[1], ink[2], 1, 0);
    CGRect control = CGRectMake(10, top + h + 32, 300, 44);
    const CGFloat light[3] = {.99, .99, .99}, grey[3] = {.83, .84, .86}, blue0[3] = {.40, .60, .94}, blue1[3] = {.14, .36, .84};
    static const int modes[3] = {3, 4, 2};
    static const char *titles[3] = {"Transparency", "Adaptive", "Noise Cancellation"};
    CGContextSaveGState(c);
    roundPath(c, control, 9); CGContextClip(c);
    fillGradient(c, control, light, grey);
    fillGradient(c, CGRectMake(210, control.origin.y, 100, 44), blue0, blue1);     // selected: Noise Cancellation
    CGContextSetRGBFillColor(c, .55, .57, .61, 1);
    CGContextFillRect(c, CGRectMake(110, control.origin.y, 1, 44));
    CGContextFillRect(c, CGRectMake(210, control.origin.y, 1, 44));
    CGContextRestoreGState(c);
    CGContextSetRGBStrokeColor(c, .50, .52, .57, 1);
    CGContextSetLineWidth(c, 1);
    roundPath(c, CGRectInset(control, .5, .5), 9); CGContextStrokePath(c);
    for (int i = 0; i < 3; i++) {
        CGFloat tone = i == 2 ? 1 : .30;
        CGContextSetRGBFillColor(c, tone, tone, i == 2 ? 1 : .42, 1);
        CGContextSetRGBStrokeColor(c, tone, tone, i == 2 ? 1 : .42, 1);
        rp_mode_icon(c, modes[i], 60 + 100 * i, control.origin.y + 22);
        label(c, titles[i], 13, 1, 60 + 100 * i, top + h + 95, .5, ink[0], ink[1], ink[2], 1, 94);
    }
    // The list below the header.
    CGFloat y = top + h + 126 + 10;
    const char *name[] = {"Name"}, *nameValue[] = {"AirPods Pro"}; const int plain[] = {0};
    y = group(c, y, 1, name, nameValue, plain);
    static const char *about[] = {"\xE2\x89\x88 marks a nearby estimate in 10% steps.", "Listening Mode highlights the last mode",
                                  "set from this device. Changes made with", "a stem don\xE2\x80\x99t appear here."};
    for (int i = 0; i < 4; i++) label(c, about[i], 15, 0, W / 2, y + 22 + 19 * i, .5, ink[0], ink[1], ink[2], 1, 290);
    y += 22 + 19 * 4 + 6;
    label(c, "Press and Hold AirPods", 17, 1, 19, y + 20, 0, ink[0], ink[1], ink[2], 1, 0);
    const char *sides[] = {"Left", "Right"}, *sideValues[] = {"Listening Mode", "Listening Mode"}; const int links[] = {1, 1};
    group(c, y + 30, 2, sides, sideValues, links);
    // Navigation bar and status bar strip, drawn last so the list runs under them.
    const CGFloat nav0[3] = {.69, .737, .804}, nav1[3] = {.427, .518, .635}, bar0[3] = {.50, .58, .69}, bar1[3] = {.36, .44, .56};
    const CGFloat drop0[3] = {.55, .58, .63}, drop1[3] = {.773, .80, .827};
    fillGradient(c, CGRectMake(0, 64, W, 3), drop0, drop1);                 // shadow under the bar
    CGContextSetRGBFillColor(c, 1, 1, 1, .13);
    for (CGFloat x = 0; x < W; x += 5) CGContextFillRect(c, CGRectMake(x, 64, 2, 3));
    // Status bar tinted to match the navigation bar, with sample contents.
    fillGradient(c, CGRectMake(0, 0, W, 20), bar0, bar1);
    CGContextSetRGBFillColor(c, .16, .21, .30, 1); CGContextFillRect(c, CGRectMake(0, 19.5, W, .5));
    CGContextSetRGBFillColor(c, .96, .97, .98, 1);
    for (int i = 0; i < 5; i++) CGContextFillRect(c, CGRectMake(6 + 4 * i, 14 - 2 * i - 3, 3, 3 + 2 * i));   // signal
    label(c, "Carrier", 13, 1, 30, 14.5, 0, .96, .97, .98, -1, 0);
    CGContextSetRGBStrokeColor(c, .96, .97, .98, 1);                        // Wi-Fi fan
    CGContextSetLineWidth(c, 1.6); CGContextSetLineCap(c, kCGLineCapButt);
    for (int i = 1; i <= 2; i++) { CGContextAddArc(c, 88, 15, 3.2 * i + 1, -2.36, -.78, 0); CGContextStrokePath(c); }
    CGContextFillEllipseInRect(c, CGRectMake(86.4, 12.6, 3.2, 3.2));
    label(c, "9:41 AM", 13, 1, W / 2, 14.5, .5, .96, .97, .98, -1, 0);
    CGContextSetLineWidth(c, 1);                                            // battery
    CGContextStrokeRect(c, CGRectMake(289.5, 5.5, 21, 9));
    CGContextFillRect(c, CGRectMake(311.5, 8, 1.5, 4));
    CGContextFillRect(c, CGRectMake(291, 7, 18, 6));
    fillGradient(c, CGRectMake(0, 20, W, 44), nav0, nav1);
    CGContextSetRGBFillColor(c, 1, 1, 1, .35); CGContextFillRect(c, CGRectMake(0, 20, W, 1));
    CGContextSetRGBFillColor(c, .18, .22, .29, 1); CGContextFillRect(c, CGRectMake(0, 63, W, 1));
    label(c, "AirPods", 20, 1, W / 2, 49, .5, 1, 1, 1, -1, 0);
    // Back button with an arrow point.
    const CGFloat back0[3] = {.54, .62, .74}, back1[3] = {.28, .39, .56};
    CGRect back = CGRectMake(5, 27, 70, 30);
    CGContextSaveGState(c);
    CGContextMoveToPoint(c, back.origin.x, back.origin.y + 15);
    CGContextAddLineToPoint(c, back.origin.x + 12, back.origin.y);
    CGContextAddArcToPoint(c, CGRectGetMaxX(back), back.origin.y, CGRectGetMaxX(back), CGRectGetMaxY(back), 5);
    CGContextAddArcToPoint(c, CGRectGetMaxX(back), CGRectGetMaxY(back), back.origin.x + 12, CGRectGetMaxY(back), 5);
    CGContextAddLineToPoint(c, back.origin.x + 12, CGRectGetMaxY(back));
    CGContextClosePath(c);
    CGPathRef outline = CGContextCopyPath(c);
    CGContextClip(c);
    fillGradient(c, back, back0, back1);
    CGContextRestoreGState(c);
    CGContextAddPath(c, outline);
    CGContextSetRGBStrokeColor(c, .17, .24, .37, 1);
    CGContextSetLineWidth(c, 1);
    CGContextStrokePath(c);
    CGPathRelease(outline);
    label(c, "Settings", 12, 1, 45, 46.5, .5, 1, 1, 1, -1, 0);
}

int main(int argc, char **argv) {
    const char *out = argc > 1 ? argv[1] : "settings/build/hero.png";
    kind = argc > 4 ? atoi(argv[4]) : 0;
    const CGFloat fit = argc > 2 ? atof(argv[2]) : 1;   // e.g. 0.762 with width 420 for a phone
    const int screen = argc > 5 && atoi(argv[5]);     // 1: a whole simulated iPhone 5 page
    const CGFloat scale = 2 * fit, W = screen ? 320 : argc > 3 ? atof(argv[3]) : 703, H = screen ? 568 : 3 * 210;
    CGColorSpaceRef space = CGColorSpaceCreateDeviceRGB();
    CGContextRef c = CGBitmapContextCreate(0, (size_t)(W * scale), (size_t)(H * scale), 8, 0, space, (CGBitmapInfo)kCGImageAlphaPremultipliedLast);
    CGContextScaleCTM(c, scale, scale);
    CGContextTranslateCTM(c, 0, H); CGContextScaleCTM(c, 1, -1);
    CGContextSetRGBFillColor(c, .886, .898, .918, 1);   // iPad grouped table background
    CGContextFillRect(c, CGRectMake(0, 0, W, H));
    if (screen) page(c);
    else {
    row(c, W, 0, (RPBattery){61, 80, 64, 0, 0, 1, 7}, 1, 2);
    row(c, W, 210, (RPBattery){90, 15, -1, 1, 0, 0, 1}, 1, 3);
    row(c, W, 420, (RPBattery){-1, -1, -1, 0, 0, 0, 0}, 0, 0);
    }
    CGImageRef image = CGBitmapContextCreateImage(c);
    CFStringRef path = CFStringCreateWithCString(0, out, kCFStringEncodingUTF8);
    CFURLRef url = CFURLCreateWithFileSystemPath(0, path, kCFURLPOSIXPathStyle, 0);
    CGImageDestinationRef dest = CGImageDestinationCreateWithURL(url, CFSTR("public.png"), 1, 0);
    CGImageDestinationAddImage(dest, image, 0);
    int ok = CGImageDestinationFinalize(dest);
    printf("%s %s\n", ok ? "wrote" : "failed", out);
    return !ok;
}

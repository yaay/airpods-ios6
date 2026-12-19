// Artwork for the AirPods Pro settings page: buds, case, iOS 6 battery gauges and listening-mode
// glyphs. Original CoreGraphics drawing, no bitmap assets, so it runs on the iPad (iOS 6) and in
// the Mac preview (settings/hero-preview.c). Callers pass a context with a top-left origin.
#include "Hero.h"
#include <CoreText/CoreText.h>
#include <stdio.h>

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
static CGColorRef rgba(CGFloat r, CGFloat g, CGFloat b, CGFloat a) {
    CGColorSpaceRef space = CGColorSpaceCreateDeviceRGB();
    CGFloat parts[] = {r, g, b, a};
    CGColorRef color = CGColorCreate(space, parts);
    CGColorSpaceRelease(space);
    return color;
}
// Fill a path with a vertical gradient, then hairline it.
static void body(CGContextRef c, CGPathRef p, CGRect r, int n, const CGFloat stops[][5], CGFloat edge) {
    CGContextSaveGState(c);
    CGContextAddPath(c, p); CGContextClip(c);
    vgradient(c, r, n, stops);
    CGContextRestoreGState(c);
    if (edge > 0) {
        CGContextSetRGBStrokeColor(c, .56, .59, .64, edge);
        CGContextSetLineWidth(c, .75);
        CGContextAddPath(c, p); CGContextStrokePath(c);
    }
}
static void plate(CGContextRef c, CGRect r, CGFloat radius, int n, const CGFloat stops[][5]) {
    CGPathRef p = rounded(r, radius);
    body(c, p, r, n, stops, 0);
    CGPathRelease(p);
}
static void oval(CGContextRef c, CGRect r, int n, const CGFloat stops[][5], CGFloat edge) {
    CGMutablePathRef p = CGPathCreateMutable();
    CGPathAddEllipseInRect(p, 0, r);
    body(c, p, r, n, stops, edge);
    CGPathRelease(p);
}
// Dark engraved text with the iOS 6 white drop highlight. align: 0 left, .5 centre, 1 right.
static CGFloat text(CGContextRef c, const char *s, CGFloat size, int bold, CGFloat x, CGFloat y, CGFloat align,
                    CGFloat r, CGFloat g, CGFloat b, int measure) {
    CTFontRef font = CTFontCreateWithName(bold ? CFSTR("Helvetica-Bold") : CFSTR("Helvetica"), size, 0);
    CGColorRef color = rgba(r, g, b, 1);
    CFStringRef string = CFStringCreateWithCString(0, s, kCFStringEncodingUTF8);
    if (!string) string = CFStringCreateWithCString(0, "", kCFStringEncodingUTF8);
    const void *keys[] = {kCTFontAttributeName, kCTForegroundColorAttributeName};
    const void *values[] = {font, color};
    CFDictionaryRef attrs = CFDictionaryCreate(0, keys, values, 2, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFAttributedStringRef attributed = CFAttributedStringCreate(0, string, attrs);
    CTLineRef line = CTLineCreateWithAttributedString(attributed);
    CGFloat width = (CGFloat)CTLineGetTypographicBounds(line, 0, 0, 0);
    if (!measure) {
        CGContextSaveGState(c);
        CGContextSetTextMatrix(c, CGAffineTransformMakeScale(1, -1));
        CGColorRef shade = rgba(1, 1, 1, .85);
        CGContextSetShadowWithColor(c, CGSizeMake(0, -1), 0, shade);
        CGContextSetTextPosition(c, x - width * align, y);
        CTLineDraw(line, c);
        CGContextRestoreGState(c);
        CGColorRelease(shade);
    }
    CFRelease(line); CFRelease(attributed); CFRelease(attrs); CFRelease(string);
    CGColorRelease(color); CFRelease(font);
    return width;
}

static const CGFloat shell[][5] = {{0, 1, 1, 1, 1}, {.55, .96, .965, .975, 1}, {1, .84, .855, .88, 1}};
static const CGFloat tip[][5] = {{0, .97, .975, .98, 1}, {1, .80, .815, .84, 1}};

static void soften(CGContextRef c, CGFloat alpha) {
    CGColorRef shadow = rgba(0, 0, 0, .28 * alpha);
    CGContextSetShadowWithColor(c, CGSizeMake(0, -3), 5, shadow);
    CGColorRelease(shadow);
    CGContextSetAlpha(c, alpha);
    CGContextBeginTransparencyLayer(c, 0);
}

// One AirPods Pro bud, about 50 x 84 points. side -1 draws the left bud, +1 the right.
static void bud(CGContextRef c, CGFloat cx, CGFloat y, int side, CGFloat alpha) {
    CGContextSaveGState(c);
    CGContextTranslateCTM(c, cx, y);
    CGContextRotateCTM(c,side * .145);
    CGContextScaleCTM(c, -side, 1);     // drawn as the left bud, mirrored for the right
    soften(c, alpha);
    CGRect stem = CGRectMake(3, 24, 11, 56);
    CGPathRef p = rounded(stem, 5.5);
    body(c, p, stem, 3, shell, .9);
    CGPathRelease(p);
    const CGFloat cap[][5] = {{0, .70, .72, .75, 1}, {1, .52, .54, .58, 1}};
    plate(c, CGRectMake(4.5, 76, 8, 3.5), 1.5, 2, cap);
    oval(c, CGRectMake(-24, 16, 21, 23), 2, tip, .8);              // silicone ear tip
    oval(c, CGRectMake(-15, 4, 32, 30), 3, shell, .9);             // head
    const CGFloat vent[][5] = {{0, .10, .11, .13, 1}, {1, .30, .32, .35, 1}};
    plate(c, CGRectMake(5, 10, 6, 14), 3, 2, vent);                // microphone grille
    oval(c, CGRectMake(-10, 19, 6.5, 4), 2, vent, .4);
    CGContextSetRGBFillColor(c, .9, .93, .97, .32);
    for (int j=0;j<5;j++) for (int i=0;i<2;i++)
        CGContextFillEllipseInRect(c, CGRectMake(6.6+i*2,12+j*2.2,.7,.7));
    const CGFloat groove[][5] = {{0, .80, .82, .85, 1}, {1, .93, .94, .955, 1}};
    plate(c, CGRectMake(6.5, 44, 4, 16), 2, 2, groove);            // force sensor
    CGContextEndTransparencyLayer(c);
    CGContextRestoreGState(c);
}

static void pod(CGContextRef c, CGFloat cx, CGFloat y, CGFloat alpha) {
    CGContextSaveGState(c);
    soften(c, alpha);
    CGRect r = CGRectMake(cx - 48, y + 12, 96, 70);
    CGPathRef p = rounded(r, 25);
    body(c, p, r, 3, shell, .9);
    CGPathRelease(p);
    CGContextSetRGBFillColor(c, .66, .68, .72, .9);
    CGContextFillRect(c, CGRectMake(cx - 47, y + 38, 94, .75));    // lid seam
    CGContextSetRGBFillColor(c, 1, 1, 1, .9);
    CGContextFillRect(c, CGRectMake(cx - 47, y + 38.75, 94, .75));
    CGContextSetRGBFillColor(c, .63, .67, .71, 1);
    CGContextFillEllipseInRect(c, CGRectMake(cx - 2.25, y + 48.5, 4.5, 4.5));
    CGContextSetRGBFillColor(c, .26, .84, .38, 1);
    CGContextFillEllipseInRect(c, CGRectMake(cx - 1.75, y + 49, 3.5, 3.5));
    CGContextEndTransparencyLayer(c);
    CGContextRestoreGState(c);
}

// The same glossy battery as the connection card, with the percentage beside it.
static void gauge(CGContextRef c, CGFloat mid, CGFloat y, int percent, int charging, int exact) {
    if (percent < 0) { text(c, "Unavailable", 12, 0, mid, y + 14, .5, .43, .47, .53, 0); return; }
    char label[12];
    if (percent == 0 && !exact) snprintf(label, sizeof label, "<10%%");
    else snprintf(label, sizeof label, "%s%d%%", exact ? "" : "\xE2\x89\x88", percent);
    CGFloat w = text(c, label, 15, 1, 0, 0, 0, 0, 0, 0, 1), total = 37 + 4 + 6 + w, x = mid - total / 2;
    CGRect cell = CGRectMake(x, y, 37, 17);
    const CGFloat metal[][5] = {{0, .18, .21, .24, 1}, {.36, .42, .45, .47, 1}, {1, .21, .26, .31, 1}};
    const CGFloat well[][5] = {{0, .12, .14, .16, 1}, {1, .33, .37, .42, 1}};
    const CGFloat white[][5] = {{0, 1, 1, 1, .6}, {1, 1, 1, 1, .95}};
    plate(c, CGRectOffset(cell, 0, 1), 4, 2, white);
    plate(c, CGRectMake(x + 36, y + 5, 3.5, 7), 1.5, 3, metal);
    plate(c, cell, 4, 3, metal); plate(c, CGRectInset(cell, 1, 1), 3, 2, well);
    if (percent > 0 || !exact) {
        CGRect bar = CGRectInset(cell, 1.5, 1.5); bar.size.width *= percent < 10 ? .09f : (percent * .01f);
        const CGFloat green[][5] = {{0, .67, .95, .42, 1}, {.47, .43, .84, .19, 1}, {.51, .22, .72, .065, 1}, {1, .27, .68, .05, 1}};
        const CGFloat red[][5] = {{0, 1, .65, .52, 1}, {.47, 1, .35, .24, 1}, {.51, .9, .12, .07, 1}, {1, .8, .06, .04, 1}};
        plate(c, bar, bar.size.width < 5 ? 1 : 2.5, 4, percent <= 20 ? red : green);
    }
    const CGFloat gleam[][5] = {{0, 1, 1, 1, .41}, {.5, 1, 1, 1, .05}, {1, 1, 1, 1, .15}};
    plate(c, CGRectInset(cell, .75, .75), 3, 3, gleam);
    if (charging) {
        CGFloat bx = x + 18.5, cy = y + 8.5;
        CGContextSetRGBFillColor(c, .07, .14, .05, .92);
        CGContextMoveToPoint(c, bx + 2, cy - 6); CGContextAddLineToPoint(c, bx - 4, cy + 1);
        CGContextAddLineToPoint(c, bx - .5, cy + 1); CGContextAddLineToPoint(c, bx - 2, cy + 6);
        CGContextAddLineToPoint(c, bx + 4, cy - 1); CGContextAddLineToPoint(c, bx + .5, cy - 1);
        CGContextClosePath(c); CGContextFillPath(c);
    }
    text(c, label, 15, 1, x + 47, y + 14, 0, .22, .25, .30, 0);
}

// The popup and Settings share original vector artwork.
#ifdef RP_CARD_ART
#include "../tweak/studio.h"
void rp_products(CGContextRef c) {
    CGContextSaveGState(c);
    studio(c);
    CGContextScaleCTM(c, 1.61, 1.61);
    bud(c, 29, 17, -1, 1);
    bud(c, 104, 17, 1, 1);
    pod(c, 205, 22, 1);
    CGContextRestoreGState(c);
}
#endif
void rp_hero(CGContextRef c, CGFloat width, RPBattery b, int connected) {
    CGFloat mid = width / 2, left = mid - 158, right = mid - 54, kase = mid + 106;
    CGFloat dim = connected ? 1 : .38;
    bud(c, left + 4, 10, -1, b.left < 0 ? .38 : dim);
    bud(c, right - 4, 10, 1, b.right < 0 ? .38 : dim);
    pod(c, kase, 10, b.kase < 0 ? .38 : dim);
    if (!connected) { text(c, "Not Connected", 15, 1, mid, 124, .5, .43, .47, .53, 0); return; }
    gauge(c, left, 108, b.left, b.leftCharging, b.exact & 1);
    gauge(c, right, 108, b.right, b.rightCharging, b.exact & 2);
    gauge(c, kase, 108, b.kase, b.caseCharging, b.exact & 4);
}

// Head and shoulders, centred on (x, y), about 16 points tall.
static void person(CGContextRef c, CGFloat x, CGFloat y) {
    CGContextFillEllipseInRect(c, CGRectMake(x - 4, y - 8, 8, 8));
    CGContextMoveToPoint(c, x - 8, y + 8);
    CGContextAddCurveToPoint(c, x - 8, y + 2.5, x - 5, y + 1.5, x, y + 1.5);
    CGContextAddCurveToPoint(c, x + 5, y + 1.5, x + 8, y + 2.5, x + 8, y + 8);
    CGContextClosePath(c);
    CGContextFillPath(c);
}

// mode: 2 Noise Cancellation, 3 Transparency, 4 Adaptive. Drawn in the current fill and stroke colour.
void rp_mode_icon(CGContextRef c, int mode, CGFloat x, CGFloat y) {
    if (mode == 2) {
        person(c, x, y + 1);
        CGContextSetLineWidth(c, 1.75);
        CGContextStrokeEllipseInRect(c, CGRectMake(x - 12.5, y - 12.5, 25, 25));
    } else if (mode == 3) {
        person(c, x, y + 2);
        static const CGFloat ring[][2] = {{-11.5, 0}, {-10, -5.75}, {-5.75, -10}, {0, -11.5}, {5.75, -10}, {10, -5.75}, {11.5, 0}};
        for (unsigned i = 0; i < sizeof ring / sizeof ring[0]; i++)
            CGContextFillEllipseInRect(c, CGRectMake(x + ring[i][0] - 1.4, y - 2 + ring[i][1] - 1.4, 2.8, 2.8));
    } else {
        person(c, x - 3, y + 2);
        CGFloat sx = x + 8, sy = y - 7, a = 6.5, w = 1.6;   // four-point sparkle
        CGContextMoveToPoint(c, sx, sy - a);
        CGContextAddQuadCurveToPoint(c, sx + w, sy - w, sx + a, sy);
        CGContextAddQuadCurveToPoint(c, sx + w, sy + w, sx, sy + a);
        CGContextAddQuadCurveToPoint(c, sx - w, sy + w, sx - a, sy);
        CGContextAddQuadCurveToPoint(c, sx - w, sy - w, sx, sy - a);
        CGContextFillPath(c);
    }
}

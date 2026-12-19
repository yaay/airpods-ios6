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


static void soften(CGContextRef c, CGFloat alpha) {
    CGColorRef shadow = rgba(0, 0, 0, .28 * alpha);
    CGContextSetShadowWithColor(c, CGSizeMake(0, -3), 5, shadow);
    CGColorRelease(shadow);
    CGContextSetAlpha(c, alpha);
    CGContextBeginTransparencyLayer(c, 0);
}

// Gradient helpers for shaded surfaces. Stops are {position, r, g, b, a}, at most 5.
static CGGradientRef ramp(int count, const CGFloat stops[][5]) {
    CGFloat comps[20], locs[5];
    for (int i = 0; i < count; i++) {
        locs[i] = stops[i][0];
        for (int k = 0; k < 4; k++) comps[i * 4 + k] = stops[i][k + 1];
    }
    CGColorSpaceRef space = CGColorSpaceCreateDeviceRGB();
    CGGradientRef g = CGGradientCreateWithColorComponents(space, comps, locs, count);
    CGColorSpaceRelease(space);
    return g;
}
// Fill the current clip with a gradient running across x0..x1 (a cylinder seen from the front).
static void across(CGContextRef c, CGFloat x0, CGFloat x1, int count, const CGFloat stops[][5]) {
    CGGradientRef g = ramp(count, stops);
    CGContextDrawLinearGradient(c, g, CGPointMake(x0, 0), CGPointMake(x1, 0), 3);
    CGGradientRelease(g);
}
// Fill the current clip with a radial gradient lit from (lx, ly).
static void lit(CGContextRef c, CGFloat lx, CGFloat ly, CGFloat radius, int count, const CGFloat stops[][5]) {
    CGGradientRef g = ramp(count, stops);
    CGContextDrawRadialGradient(c, g, CGPointMake(lx, ly), 0, CGPointMake(lx, ly), radius, 3);
    CGGradientRelease(g);
}
// An ellipse centred on (cx, cy), turned by `angle` radians. Caller releases.
static CGPathRef turned(CGFloat cx, CGFloat cy, CGFloat rx, CGFloat ry, CGFloat angle) {
    // Small angles only (under one radian), so short series stand in for sin and cos
    // and the iOS 6 link stubs need no maths library.
    CGFloat a2 = angle * angle, sn = angle * (1 - a2 / 6 + a2 * a2 / 120), cs = 1 - a2 / 2 + a2 * a2 / 24 - a2 * a2 * a2 / 720;
    CGAffineTransform t = {cs, sn, -sn, cs, cx, cy};
    CGMutablePathRef p = CGPathCreateMutable();
    CGPathAddEllipseInRect(p, &t, CGRectMake(-rx, -ry, 2 * rx, 2 * ry));
    return p;
}
static void hairline(CGContextRef c, CGPathRef p, CGFloat alpha) {
    CGContextSetRGBStrokeColor(c, .50, .53, .58, alpha);
    CGContextSetLineWidth(c, .6);
    CGContextAddPath(c, p); CGContextStrokePath(c);
}
static const CGFloat gloss[][5] = {{0, 1, 1, 1, 1}, {.45, .955, .96, .97, 1}, {.8, .87, .88, .90, 1}, {1, .76, .78, .81, 1}};

// One bud, about 50 x 84 points. side -1 draws the left bud, +1 the right.
// RP_ART_PRO has a silicone ear tip and a force sensor. RP_ART_PLAIN has neither.
static void bud(CGContextRef c, CGFloat cx, CGFloat y, int side, CGFloat alpha, int kind) {
    CGContextSaveGState(c);
    CGContextTranslateCTM(c, cx, y);
    CGContextRotateCTM(c, side * .145);
    CGContextScaleCTM(c, -side, 1);     // drawn as the left bud, mirrored for the right
    soften(c, alpha);
    // Stem: a glossy cylinder with a chrome ring at the foot.
    CGRect stem = CGRectMake(3, 24, 11, 56);
    CGPathRef p = rounded(stem, 5.5);
    CGContextSaveGState(c);
    CGContextAddPath(c, p); CGContextClip(c);
    const CGFloat tube[][5] = {{0, .80, .815, .84, 1}, {.30, 1, 1, 1, 1}, {.62, .945, .95, .96, 1}, {1, .78, .795, .82, 1}};
    across(c, 3, 14, 4, tube);
    const CGFloat ring[][5] = {{0, .42, .44, .47, 1}, {.28, .93, .94, .95, 1}, {.5, .58, .60, .63, 1}, {.74, .86, .87, .89, 1}, {1, .38, .40, .43, 1}};
    CGContextClipToRect(c, CGRectMake(3, 75.5, 11, 4.5));
    across(c, 3, 14, 5, ring);
    CGContextRestoreGState(c);
    hairline(c, p, .75);
    CGPathRelease(p);
    if (kind == RP_ART_PRO) {
        // Force sensor: a shallow flat on the stem.
        const CGFloat flat[][5] = {{0, .84, .855, .88, 1}, {1, .965, .97, .98, 1}};
        plate(c, CGRectMake(6.4, 43, 4.2, 16), 2.1, 2, flat);
        // Silicone ear tip behind the head, with a darker opening.
        CGPathRef tipPath = turned(-13.5, 27, 10.5, 12.5, -.45);
        CGContextSaveGState(c);
        CGContextAddPath(c, tipPath); CGContextClip(c);
        const CGFloat rubber[][5] = {{0, .995, .995, 1, 1}, {.55, .93, .935, .945, 1}, {1, .74, .755, .78, 1}};
        lit(c, -16, 22, 15, 3, rubber);
        CGContextRestoreGState(c);
        hairline(c, tipPath, .6);
        CGPathRelease(tipPath);
        CGPathRef hole = turned(-19.5, 29.5, 3.2, 5, -.45);
        CGContextSetRGBFillColor(c, .58, .60, .64, .55);
        CGContextAddPath(c, hole); CGContextFillPath(c);
        CGPathRelease(hole);
    }
    // Head: lit from the upper left, with a soft contact shadow on whatever is behind it.
    CGPathRef head = turned(1.5, 19, 17.5, 15.5, kind == RP_ART_PRO ? -.32 : -.2);
    CGContextSaveGState(c);
    CGColorRef contact = rgba(0, 0, 0, .22);
    CGContextSetShadowWithColor(c, CGSizeMake(-1.5, -1.5), 4, contact);
    CGColorRelease(contact);
    CGContextSetRGBFillColor(c, .93, .935, .945, 1);
    CGContextAddPath(c, head); CGContextFillPath(c);
    CGContextRestoreGState(c);
    CGContextSaveGState(c);
    CGContextAddPath(c, head); CGContextClip(c);
    lit(c, -5, 10, 30, 4, gloss);
    CGContextRestoreGState(c);
    hairline(c, head, .7);
    CGPathRelease(head);
    // Microphone grille: black mesh in a recessed slot, with a rim light.
    CGRect slot = CGRectMake(5, 9.5, 6.5, 15);
    CGPathRef grille = rounded(slot, 3.25);
    CGContextSaveGState(c);
    CGContextAddPath(c, grille); CGContextClip(c);
    const CGFloat mesh[][5] = {{0, .05, .055, .07, 1}, {.5, .17, .18, .20, 1}, {1, .30, .31, .34, 1}};
    vgradient(c, slot, 3, mesh);
    CGContextSetRGBFillColor(c, .62, .65, .70, .38);
    for (int j = 0; j < 7; j++) for (int i = 0; i < 3; i++)
        CGContextFillEllipseInRect(c, CGRectMake(6 + i * 1.75 + (j & 1) * .85, 10.6 + j * 1.9, .7, .7));
    CGContextRestoreGState(c);
    CGContextSetRGBStrokeColor(c, 1, 1, 1, .7);
    CGContextSetLineWidth(c, .5);
    CGContextAddPath(c, grille); CGContextStrokePath(c);
    CGPathRelease(grille);
    if (kind != RP_ART_PRO) {       // speaker mesh on the inner face
        const CGFloat vent[][5] = {{0, .10, .11, .13, 1}, {1, .30, .32, .35, 1}};
        oval(c, CGRectMake(-13.5, 13, 5, 11), 2, vent, .4);
    }
    // Specular streak on the head.
    CGPathRef shine = turned(-5.5, 9.5, 6.5, 2.6, -.75);
    CGContextSaveGState(c);
    CGContextAddPath(c, shine); CGContextClip(c);
    const CGFloat glint[][5] = {{0, 1, 1, 1, .95}, {1, 1, 1, 1, 0}};
    lit(c, -5.5, 9.5, 7, 2, glint);
    CGContextRestoreGState(c);
    CGPathRelease(shine);
    CGContextEndTransparencyLayer(c);
    CGContextRestoreGState(c);
}

// Charging case, lit from above. The plain AirPods case is narrower than the Pro case.
static void pod(CGContextRef c, CGFloat cx, CGFloat y, CGFloat alpha, int kind) {
    CGContextSaveGState(c);
    soften(c, alpha);
    CGFloat half = kind == RP_ART_PRO ? 48 : 38;
    CGRect r = CGRectMake(cx - half, y + 12, 2 * half, 70);
    CGPathRef p = rounded(r, kind == RP_ART_PRO ? 25 : 22);
    CGContextSaveGState(c);
    CGContextAddPath(c, p); CGContextClip(c);
    const CGFloat lacquer[][5] = {{0, 1, 1, 1, 1}, {.5, .965, .97, .978, 1}, {.82, .90, .91, .925, 1}, {1, .78, .795, .82, 1}};
    lit(c, cx - half * .35, y + 26, half * 2.1, 4, lacquer);
    // Broad reflection across the lid, fading out before the seam.
    const CGFloat sheen[][5] = {{0, 1, 1, 1, .85}, {1, 1, 1, 1, 0}};
    CGGradientRef g = ramp(2, sheen);
    CGContextDrawLinearGradient(c, g, CGPointMake(0, y + 13), CGPointMake(0, y + 34), 0);
    CGGradientRelease(g);
    // Lid seam: a dark groove with a light lower lip.
    CGContextSetRGBFillColor(c, .58, .60, .65, .9);
    CGContextFillRect(c, CGRectMake(cx - half, y + 38, 2 * half, .8));
    CGContextSetRGBFillColor(c, 1, 1, 1, .95);
    CGContextFillRect(c, CGRectMake(cx - half, y + 38.8, 2 * half, .8));
    // Shade under the belly.
    const CGFloat belly[][5] = {{0, .45, .48, .53, 0}, {1, .45, .48, .53, .30}};
    g = ramp(2, belly);
    CGContextDrawLinearGradient(c, g, CGPointMake(0, y + 62), CGPointMake(0, y + 82), 0);
    CGGradientRelease(g);
    CGContextRestoreGState(c);
    hairline(c, p, .8);
    CGPathRelease(p);
    // Status light in a small bezel.
    CGContextSetRGBFillColor(c, .60, .63, .68, 1);
    CGContextFillEllipseInRect(c, CGRectMake(cx - 2.6, y + 48.2, 5.2, 5.2));
    CGContextSetRGBFillColor(c, .22, .80, .36, 1);
    CGContextFillEllipseInRect(c, CGRectMake(cx - 1.9, y + 48.9, 3.8, 3.8));
    CGContextSetRGBFillColor(c, .75, 1, .80, .9);
    CGContextFillEllipseInRect(c, CGRectMake(cx - 1.2, y + 49.4, 1.5, 1.5));
    CGContextEndTransparencyLayer(c);
    CGContextRestoreGState(c);
}

// Over-ear headphones, about 116 x 84 points, centred on cx.
static void headphones(CGContextRef c, CGFloat cx, CGFloat y, CGFloat alpha) {
    CGContextSaveGState(c);
    soften(c, alpha);
    CGContextSetLineCap(c, kCGLineCapRound);
    // Steel frame. The stroke becomes a fill so it can carry a gradient.
    CGContextSaveGState(c);
    CGContextMoveToPoint(c, cx - 43, y + 48);
    CGContextAddCurveToPoint(c, cx - 43, y - 8, cx + 43, y - 8, cx + 43, y + 48);
    CGContextSetLineWidth(c, 3.6);
    CGContextReplacePathWithStrokedPath(c);
    CGContextClip(c);
    const CGFloat steel[][5] = {{0, .97, .975, .98, 1}, {.45, .70, .72, .76, 1}, {1, .88, .89, .91, 1}};
    vgradient(c, CGRectMake(cx - 46, y, 92, 50), 3, steel);
    CGContextRestoreGState(c);
    // Knit canopy stretched over the top of the frame.
    CGContextSaveGState(c);
    CGContextMoveToPoint(c, cx - 31, y + 14);
    CGContextAddCurveToPoint(c, cx - 12, y + 2.5, cx + 12, y + 2.5, cx + 31, y + 14);
    CGContextSetLineWidth(c, 9);
    CGContextReplacePathWithStrokedPath(c);
    CGContextClip(c);
    const CGFloat knit[][5] = {{0, .985, .985, .99, 1}, {1, .80, .815, .84, 1}};
    vgradient(c, CGRectMake(cx - 36, y + 1, 72, 18), 2, knit);
    CGContextSetRGBFillColor(c, .55, .58, .63, .30);
    for (int j = 0; j < 9; j++) for (int i = 0; i < 40; i++)
        CGContextFillEllipseInRect(c, CGRectMake(cx - 36 + i * 1.8 + (j & 1) * .9, y + 1 + j * 1.8, .6, .6));
    CGContextRestoreGState(c);
    const CGFloat pad[][5] = {{0, .40, .42, .46, 1}, {.5, .66, .68, .72, 1}, {1, .44, .46, .50, 1}};
    for (int side = -1; side <= 1; side += 2) {
        CGFloat mid = cx + side * 43;
        // Ear cushion peeking out on the inner side.
        CGRect cushion = CGRectMake(side < 0 ? mid + 10 : mid - 18, y + 41, 8, 38);
        CGPathRef soft = rounded(cushion, 4);
        CGContextSaveGState(c);
        CGContextAddPath(c, soft); CGContextClip(c);
        across(c, cushion.origin.x, cushion.origin.x + 8, 3, pad);
        CGContextRestoreGState(c);
        CGPathRelease(soft);
        // Aluminium cup, lit from the upper left.
        CGRect cup = CGRectMake(mid - 16, y + 36, 32, 48);
        CGPathRef p = rounded(cup, 14);
        CGContextSaveGState(c);
        CGContextAddPath(c, p); CGContextClip(c);
        lit(c, mid - 6, y + 44, 44, 4, gloss);
        const CGFloat streak[][5] = {{0, 1, 1, 1, 0}, {.5, 1, 1, 1, .7}, {1, 1, 1, 1, 0}};
        CGContextClipToRect(c, CGRectMake(mid - 11, y + 42, 5, 30));
        across(c, mid - 11, mid - 6, 3, streak);
        CGContextRestoreGState(c);
        hairline(c, p, .8);
        CGPathRelease(p);
    }
    // Digital crown and noise control button on the right cup.
    const CGFloat chrome[][5] = {{0, .42, .44, .47, 1}, {.3, .93, .94, .95, 1}, {.6, .58, .60, .63, 1}, {1, .82, .83, .85, 1}};
    for (int i = 0; i < 2; i++) {
        CGRect knob = i ? CGRectMake(cx + 33.5, y + 33.6, 5, 2.8) : CGRectMake(cx + 45.5, y + 32.2, 7.5, 4.2);
        CGPathRef k = rounded(knob, 1.4);
        CGContextSaveGState(c);
        CGContextAddPath(c, k); CGContextClip(c);
        across(c, knob.origin.x, knob.origin.x + knob.size.width, 4, chrome);
        CGContextRestoreGState(c);
        CGPathRelease(k);
    }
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
void rp_products(CGContextRef c, int kind) {
    CGContextSaveGState(c);
    studio(c, kind == RP_ART_MAX);
    CGContextScaleCTM(c, 1.61, 1.61);
    if (kind == RP_ART_MAX) headphones(c, 144, 16, 1);
    else {
        bud(c, 29, 17, -1, 1, kind);
        bud(c, 104, 17, 1, 1, kind);
        pod(c, 205, 22, 1, kind);
    }
    CGContextRestoreGState(c);
}
#endif
void rp_hero(CGContextRef c, CGFloat width, RPBattery b, int connected, int kind) {
    CGFloat mid = width / 2, left = mid - 158, right = mid - 54, kase = mid + 106;
    CGFloat dim = connected ? 1 : .38;
    if (kind == RP_ART_MAX) {       // one battery, kept in the first slot
        headphones(c, mid, 10, b.left < 0 ? .38 : dim);
        if (!connected) text(c, "Not Connected", 15, 1, mid, 124, .5, .43, .47, .53, 0);
        else gauge(c, mid, 108, b.left, b.leftCharging, b.exact & 1);
        return;
    }
    bud(c, left + 4, 10, -1, b.left < 0 ? .38 : dim, kind);
    bud(c, right - 4, 10, 1, b.right < 0 ? .38 : dim, kind);
    pod(c, kase, 10, b.kase < 0 ? .38 : dim, kind);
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

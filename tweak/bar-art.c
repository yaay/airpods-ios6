#include "bar-art.h"

// The AirPods and headphones shapes are the "device-airpods" and "headphones" filled icons from
// Tabler Icons (https://github.com/tabler/tabler-icons), MIT License, Copyright (c) 2020-2026
// Pawel Kuna. Their SVG paths were converted to move, line and curve steps on a 24-unit grid.
typedef struct { char op; float v[6]; } RPBarOp;
static const RPBarOp rp_airpods[] = {
    {'M', {6.000f, 3.000f}},
    {'C', {8.666f, 2.997f, 10.866f, 5.087f, 10.999f, 7.750f}},
    {'L', {11.000f, 8.000f}},
    {'L', {11.000f, 18.500f}},
    {'C', {11.000f, 19.881f, 9.881f, 21.000f, 8.500f, 21.000f}},
    {'C', {7.119f, 21.000f, 6.000f, 19.881f, 6.000f, 18.500f}},
    {'L', {6.000f, 13.000f}},
    {'C', {3.334f, 13.003f, 1.134f, 10.913f, 1.001f, 8.250f}},
    {'L', {1.000f, 8.000f}},
    {'C', {1.000f, 5.239f, 3.239f, 3.000f, 6.000f, 3.000f}},
    {'Z', {}},
    {'M', {13.001f, 7.750f}},
    {'C', {13.134f, 5.087f, 15.334f, 2.997f, 18.000f, 3.000f}},
    {'C', {20.761f, 3.000f, 23.000f, 5.239f, 23.000f, 8.000f}},
    {'L', {22.999f, 8.250f}},
    {'C', {22.866f, 10.913f, 20.666f, 13.003f, 18.000f, 13.000f}},
    {'L', {18.000f, 18.500f}},
    {'C', {18.000f, 19.881f, 16.881f, 21.000f, 15.500f, 21.000f}},
    {'C', {14.119f, 21.000f, 13.000f, 19.881f, 13.000f, 18.500f}},
    {'L', {13.000f, 8.000f}},
    {'L', {13.001f, 7.750f}},
    {'Z', {}},
    {0, {0}}};
static const RPBarOp rp_headphones[] = {
    {'M', {21.000f, 18.000f}},
    {'C', {21.000f, 19.589f, 19.762f, 20.902f, 18.176f, 20.995f}},
    {'L', {18.000f, 21.000f}},
    {'L', {17.000f, 21.000f}},
    {'C', {15.411f, 21.000f, 14.098f, 19.762f, 14.005f, 18.176f}},
    {'L', {14.000f, 18.000f}},
    {'L', {14.000f, 15.000f}},
    {'C', {14.000f, 13.411f, 15.238f, 12.098f, 16.824f, 12.005f}},
    {'L', {17.000f, 12.000f}},
    {'L', {18.000f, 12.000f}},
    {'C', {18.351f, 12.000f, 18.688f, 12.060f, 19.000f, 12.171f}},
    {'L', {19.000f, 12.000f}},
    {'C', {19.002f, 8.179f, 15.940f, 5.063f, 12.120f, 4.998f}},
    {'C', {8.300f, 4.932f, 5.133f, 7.942f, 5.004f, 11.760f}},
    {'L', {5.000f, 12.000f}},
    {'L', {5.000f, 12.170f}},
    {'C', {5.250f, 12.082f, 5.516f, 12.026f, 5.791f, 12.007f}},
    {'L', {6.000f, 12.000f}},
    {'L', {7.000f, 12.000f}},
    {'C', {8.589f, 12.000f, 9.902f, 13.238f, 9.995f, 14.824f}},
    {'L', {10.000f, 15.000f}},
    {'L', {10.000f, 18.000f}},
    {'C', {10.000f, 19.589f, 8.762f, 20.902f, 7.176f, 20.995f}},
    {'L', {7.000f, 21.000f}},
    {'L', {6.000f, 21.000f}},
    {'C', {4.411f, 21.000f, 3.098f, 19.762f, 3.005f, 18.176f}},
    {'L', {3.000f, 18.000f}},
    {'L', {3.000f, 12.000f}},
    {'C', {3.002f, 7.082f, 6.950f, 3.077f, 11.867f, 3.004f}},
    {'C', {16.785f, 2.932f, 20.849f, 6.820f, 20.996f, 11.735f}},
    {'L', {21.000f, 12.000f}},
    {'L', {21.000f, 18.000f}},
    {'Z', {}},
    {0, {0}}};

static void trace(CGContextRef c, const RPBarOp *o) {
    for (; o->op; o++) {
        if (o->op == 'M') CGContextMoveToPoint(c, o->v[0], o->v[1]);
        else if (o->op == 'L') CGContextAddLineToPoint(c, o->v[0], o->v[1]);
        else if (o->op == 'C') CGContextAddCurveToPoint(c, o->v[0], o->v[1], o->v[2], o->v[3], o->v[4], o->v[5]);
        else CGContextClosePath(c);
    }
}

// Both icons are 18 units tall, from y = 3. The glyph is drawn 74% of the bar height.
static CGFloat unit(CGFloat h) { return .74f * h / 18; }

CGFloat rp_bar_width(CGFloat h) {
    CGFloat w = 22 * unit(h) + 2 + .8f * h + 3;     // glyph, gap, battery, nub
    return (CGFloat)(int)(w + .999f);
}

void rp_bar(CGContextRef c, CGFloat w, CGFloat h, int kind, int percent, CGFloat r, CGFloat g, CGFloat b) {
    CGContextSaveGState(c);
    CGContextSetRGBFillColor(c, r, g, b, 1);
    CGContextSetRGBStrokeColor(c, r, g, b, 1);
    CGFloat s = unit(h), gw = 22 * s;                       // glyph box on the left
    CGFloat left = kind == 2 ? 3 : 1, wide = kind == 2 ? 18 : 22;
    CGContextSaveGState(c);
    CGContextTranslateCTM(c, (gw - wide * s) / 2 - left * s, (h - 18 * s) / 2 - 3 * s);
    CGContextScaleCTM(c, s, s);
    trace(c, kind == 2 ? rp_headphones : rp_airpods);
    CGContextFillPath(c);
    CGContextRestoreGState(c);
    CGFloat x0 = gw + 2, bw = w - x0 - 2.5f, bh = h * .42f;   // battery on the right
    if (bh < 7) bh = 7;
    if (bw >= 8) {
        CGFloat y0 = (h - bh) / 2;
        CGContextSetLineWidth(c, 1);
        CGContextMoveToPoint(c, x0 + 2, y0 + .5f);
        CGContextAddArcToPoint(c, x0 + bw - .5f, y0 + .5f, x0 + bw - .5f, y0 + bh - .5f, 1.5f);
        CGContextAddArcToPoint(c, x0 + bw - .5f, y0 + bh - .5f, x0 + .5f, y0 + bh - .5f, 1.5f);
        CGContextAddArcToPoint(c, x0 + .5f, y0 + bh - .5f, x0 + .5f, y0 + .5f, 1.5f);
        CGContextAddArcToPoint(c, x0 + .5f, y0 + .5f, x0 + bw - .5f, y0 + .5f, 1.5f);
        CGContextClosePath(c);
        CGContextStrokePath(c);
        CGContextFillRect(c, CGRectMake(x0 + bw, y0 + bh * .3f, 1.5f, bh * .4f));
        if (percent > 100) percent = 100;
        if (percent > 0) CGContextFillRect(c, CGRectMake(x0 + 2, y0 + 2, (bw - 4) * percent / 100, bh - 4));
    }
    CGContextRestoreGState(c);
}

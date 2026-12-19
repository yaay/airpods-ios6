#pragma once
// Status bar glyph: an AirPod (or headphones) beside a small battery. CoreGraphics only, so the
// same code runs inside apps on iOS 6 and in the Mac preview. Top-left origin, sizes in points.
#include <CoreGraphics/CoreGraphics.h>
// kind: 0 AirPods Pro, 1 AirPods, 2 AirPods Max. percent: 0 to 100, or below 0 for an empty outline.
// rp_bar_width gives the width this drawing wants for a bar of height h.
CGFloat rp_bar_width(CGFloat h);
void rp_bar(CGContextRef c, CGFloat w, CGFloat h, int kind, int percent, CGFloat r, CGFloat g, CGFloat b);

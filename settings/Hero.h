#pragma once
// Settings page artwork. See Hero.c. Coordinates are top-left points.
#include <CoreGraphics/CoreGraphics.h>
#include "../tweak/charge.h"

enum { RP_HERO_H = 140 };
void rp_hero(CGContextRef c, CGFloat width, RPBattery battery, int connected);
void rp_mode_icon(CGContextRef c, int mode, CGFloat x, CGFloat y);

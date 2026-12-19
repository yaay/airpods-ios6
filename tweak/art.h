#pragma once
#include "studio.h"
// RetroPods artwork, drawn with CoreGraphics and CoreText only, so the same code runs on the
// iPad (iOS 6) and on the Mac (tools/preview.c). All coordinates are top-left points: callers pass a
// context already flipped so y grows downward (see rp_flip).
#include <CoreGraphics/CoreGraphics.h>

enum { RP_PANEL_W = 472, RP_PANEL_H = 412, RP_HEADER_H = 54 };

#include "charge.h"
#include "../tweak-bt/stream.h"   // RP_ART_PRO, RP_ART_PLAIN, RP_ART_MAX

void rp_flip(CGContextRef c, CGFloat height);
CGPathRef rp_round_path(CGRect r, CGFloat radius);                 // caller releases
void rp_panel(CGContextRef c, const char *title);                  // full panel background, header and button
enum { RP_ROW_Y=255, RP_ROW_H=90, RP_SPINNER_X=226, RP_SPINNER_Y=22, RP_SPINNER_SIZE=20,
       RP_SPINNER_DELAY_MS=900,
       RP_CHECK_SECONDS=5 };
int rp_checking(RPBattery battery, int waiting);
void rp_row(CGContextRef c, RPBattery battery, int waiting, int kind);
void rp_spinner(CGContextRef c);
void rp_products(CGContextRef c, int kind);
void rp_text(CGContextRef,const char*,CGFloat,int,CGFloat,CGFloat,CGFloat,CGFloat,CGFloat);

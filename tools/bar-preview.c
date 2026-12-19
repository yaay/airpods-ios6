// Mac preview of the status bar glyph in tweak/bar-art.c, enlarged 12 times.
// sh tools/bar-preview.sh [out.png]
#include "../tweak/bar-art.h"
#include <ImageIO/ImageIO.h>
#include <stdio.h>
int main(int argc, char **argv) {
    const char *out = argc > 1 ? argv[1] : "build/bar.png";
    const CGFloat zoom = 12, h = 20, w = rp_bar_width(20); const int cols = 3, rows = 2;
    CGColorSpaceRef space = CGColorSpaceCreateDeviceRGB();
    CGContextRef c = CGBitmapContextCreate(0, (size_t)(w * zoom * cols), (size_t)(h * zoom * rows), 8, 0, space, (CGBitmapInfo)kCGImageAlphaPremultipliedLast);
    CGContextTranslateCTM(c, 0, h * zoom * rows); CGContextScaleCTM(c, zoom, -zoom);
    static const int level[] = {100, 60, 10};
    for (int row = 0; row < rows; row++) for (int kind = 0; kind < cols; kind++) {
        CGFloat bar = row ? .80 : .07, ink = row ? .25 : .82;     // dark bar with light ink, then the reverse
        CGContextSetRGBFillColor(c, bar, bar, bar + (row ? .03 : .01), 1);
        CGContextFillRect(c, CGRectMake(kind * w, row * h, w, h));
        CGContextSaveGState(c);
        CGContextTranslateCTM(c, kind * w, row * h);
        rp_bar(c, w, h, kind, level[kind], ink, ink, ink);
        CGContextRestoreGState(c);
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

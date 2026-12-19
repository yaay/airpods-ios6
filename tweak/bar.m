// AirPods for iOS 6: AirPods glyph in the status bar's headset battery item.
// On iOS 6 every app draws its own status bar, so this small library loads into every UIKit app
// (RetroPodsBar.plist). It does one thing: when SpringBoard says AirPods are connected and the
// owner turned the option on (Darwin state "com.retropods.bar": 0 off, otherwise art kind + 1),
// it redraws the image that -[UIStatusBarBluetoothBatteryItemView contentsImageForStyle:] returns.
// Anything unexpected returns Apple's own image untouched.
#import <objc/runtime.h>
#import <objc/message.h>
#import <CoreGraphics/CoreGraphics.h>
#include <notify.h>
#include <string.h>
#include "bar-art.h"

@interface NSObject (RPBarImage)
- (CGFloat)scale;
- (CGImageRef)CGImage;
+ (id)imageWithCGImage:(CGImageRef)image scale:(CGFloat)scale orientation:(long)orientation;
@end

static id (*original)(id, SEL, int);
static int token = -1;

static id replaced(id self, SEL _cmd, int style) {
    id image = original(self, _cmd, style);
    uint64_t state = 0;
    if (!image || token < 0 || notify_get_state(token, &state) || state < 1 || state > 3) return image;
    if (![image respondsToSelector:@selector(CGImage)] || ![image respondsToSelector:@selector(scale)]) return image;
    CGImageRef source = [image CGImage];
    CGFloat scale = [image scale];
    if (!source || scale < 1 || scale > 3) return image;
    size_t w = CGImageGetWidth(source), h = CGImageGetHeight(source);
    if (w < 16 || h < 8 || w > 400 || h > 200) return image;
    Ivar slot = class_getInstanceVariable(object_getClass(self), "_capacity");
    const char *shape = slot ? ivar_getTypeEncoding(slot) : NULL;
    int percent = shape && !strcmp(shape, "i") ? *(int *)((char *)self + ivar_getOffset(slot)) : -1;
    // Use the ink colour of Apple's own drawing, so light and dark status bars both match.
    uint8_t probe[8 * 8 * 4];
    memset(probe, 0, sizeof probe);
    CGColorSpaceRef space = CGColorSpaceCreateDeviceRGB();
    CGContextRef p = CGBitmapContextCreate(probe, 8, 8, 8, 32, space, (CGBitmapInfo)kCGImageAlphaPremultipliedLast);
    id result = nil;
    if (p) {
        CGContextDrawImage(p, CGRectMake(0, 0, 8, 8), source);
        CGContextRelease(p);
        unsigned long sum[4] = {0, 0, 0, 0};
        for (unsigned i = 0; i < sizeof probe; i++) sum[i & 3] += probe[i];
        // The item sizes itself to its image, so ask for the room the glyph and battery need.
        size_t wanted = (size_t)(rp_bar_width(h / scale) * scale);
        if (wanted > w && wanted <= 400) w = wanted;
        CGContextRef c = sum[3] ? CGBitmapContextCreate(NULL, w, h, 8, 0, space, (CGBitmapInfo)kCGImageAlphaPremultipliedLast) : NULL;
        if (c) {
            CGContextTranslateCTM(c, 0, h);
            CGContextScaleCTM(c, scale, -scale);
            rp_bar(c, w / scale, h / scale, (int)state - 1, percent,
                   (CGFloat)sum[0] / sum[3], (CGFloat)sum[1] / sum[3], (CGFloat)sum[2] / sum[3]);
            CGImageRef drawn = CGBitmapContextCreateImage(c);
            CGContextRelease(c);
            if (drawn) {
                result = [objc_getClass("UIImage") imageWithCGImage:drawn scale:scale orientation:0];
                CGImageRelease(drawn);
            }
        }
    }
    CGColorSpaceRelease(space);
    return result ? result : image;
}

__attribute__((constructor)) static void init(void) {
    Class cls = objc_getClass("UIStatusBarBluetoothBatteryItemView");
    if (!cls) return;
    // Only a method this class defines itself, with the exact iOS 6 shape: object result, one int.
    unsigned count = 0;
    Method *list = class_copyMethodList(cls, &count), found = NULL;
    for (unsigned i = 0; i < count; i++)
        if (sel_isEqual(method_getName(list[i]), sel_registerName("contentsImageForStyle:"))) found = list[i];
    free(list);
    if (!found) return;
    char result[8] = "", argument[8] = "";
    method_getReturnType(found, result, sizeof result);
    if (method_getNumberOfArguments(found) != 3) return;
    method_getArgumentType(found, 2, argument, sizeof argument);
    if (strcmp(result, "@") || strcmp(argument, "i")) return;
    if (notify_register_check("com.retropods.bar", &token)) { token = -1; return; }
    original = (id (*)(id, SEL, int))method_getImplementation(found);
    method_setImplementation(found, (IMP)replaced);
}

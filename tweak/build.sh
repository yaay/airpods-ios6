#!/bin/sh
# Builds tweak/build/RetroPods.dylib for iOS 6 armv7 with Xcode only (no Theos).
# The modern SDK has no 32-bit library slices, so link-time symbol lists (.tbd) stand in for the
# iPad's own system libraries, which the dylib loads at runtime.
set -eu
cd "$(dirname "$0")"
mkdir -p build
cd build
flags='-target armv7-apple-ios6.0 -marm -Os -Wall -Wextra -Werror -Wno-deprecated-declarations'
xcrun --sdk iphoneos clang $flags -fblocks -fno-objc-exceptions -c ../RetroPods.m -o RetroPods.o
xcrun --sdk iphoneos clang $flags -c ../art.c -o art.o
xcrun --sdk iphoneos clang $flags -DRP_CARD_ART -c ../../settings/Hero.c -o Hero.o
xcrun --sdk iphoneos clang $flags -fno-objc-exceptions -c ../bar.m -o bar.o
xcrun --sdk iphoneos clang $flags -c ../bar-art.c -o bar-art.o
stub() { # file, install name, symbols
    cat > "$1.tbd" <<STUB
--- !tapi-tbd-v3
archs: [ armv7 ]
platform: ios
install-name: '$2'
exports:
  - archs: [ armv7 ]
    symbols: [ $3 ]
...
STUB
}
fw=/System/Library/Frameworks
stub libSystem.B /usr/lib/libSystem.B.dylib '_notify_register_check, _notify_get_state, _notify_set_state, _notify_post, _memset, _strcmp, _free, ___stack_chk_fail, ___stack_chk_guard, _dlopen, _dlsym, _access, _fopen, _fprintf, _snprintf, _fclose, _fread, _fseek, _ftell, _malloc, _arc4random, _fstat, _geteuid, _rename, _unlink, _write, _open, _close, _read, _memcmp, _dispatch_queue_create, _dispatch_get_global_queue, _time, _free, _strstr, _strchr, _memchr, _strcmp, _dispatch_time, _dispatch_after, _dispatch_async, __dispatch_main_q, __NSConcreteGlobalBlock, __NSConcreteStackBlock, dyld_stub_binder'
stub libobjc.A /usr/lib/libobjc.A.dylib '_ivar_getTypeEncoding, _class_getInstanceVariable, _object_getClass, _ivar_getOffset, _sel_isEqual, _method_getReturnType, _method_getArgumentType, _method_getImplementation, _method_setImplementation, _objc_getClass, _objc_msgSend, _objc_msgSend_stret, _objc_allocateClassPair, _objc_registerClassPair, _class_addMethod, _sel_registerName, _sel_getName, _class_copyMethodList, _method_getName, _method_getNumberOfArguments, _method_getTypeEncoding, _method_setImplementation, _method_copyArgumentType, _class_getInstanceMethod'
stub CoreFoundation $fw/CoreFoundation.framework/CoreFoundation '_CFPreferencesAppSynchronize, _CFPreferencesGetAppBooleanValue, _CFPreferencesGetAppIntegerValue, _CFAttributedStringCreate, _CFDictionaryCreate, _CFRelease, _CFStringCreateWithCString, ___CFConstantStringClassReference, _kCFTypeDictionaryKeyCallBacks, _kCFTypeDictionaryValueCallBacks'
stub CoreGraphics $fw/CoreGraphics.framework/CoreGraphics '_CGAffineTransformMakeScale, _CGBitmapContextCreate, _CGBitmapContextCreateImage, _CGColorCreate, _CGColorRelease, _CGColorSpaceCreateDeviceRGB, _CGColorSpaceRelease, _CGContextAddCurveToPoint, _CGContextAddEllipseInRect, _CGContextAddLineToPoint, _CGContextAddPath, _CGContextAddQuadCurveToPoint, _CGContextAddRect, _CGContextBeginTransparencyLayer, _CGContextClip, _CGContextClipToRect, _CGContextClosePath, _CGContextDrawImage, _CGContextDrawLinearGradient, _CGContextDrawRadialGradient, _CGContextEOFillPath, _CGContextEndTransparencyLayer, _CGContextFillEllipseInRect, _CGContextFillPath, _CGContextFillRect, _CGContextMoveToPoint, _CGContextAddArcToPoint, _CGImageGetWidth, _CGImageGetHeight, _CGContextDrawImage, _CGContextRelease, _CGImageRelease, _CGRectGetMinX, _CGRectGetMinY, _CGRectGetMaxX, _CGRectGetMaxY, _CGContextReplacePathWithStrokedPath, _CGContextSetLineCap, _CGContextRelease, _CGContextRestoreGState, _CGContextRotateCTM, _CGContextSaveGState, _CGContextScaleCTM, _CGContextSetAlpha, _CGContextSetLineWidth, _CGContextSetRGBFillColor, _CGContextSetRGBStrokeColor, _CGContextSetShadowWithColor, _CGContextSetTextMatrix, _CGContextSetTextPosition, _CGContextStrokeEllipseInRect, _CGContextStrokePath, _CGContextTranslateCTM, _CGDataProviderCreateWithData, _CGDataProviderRelease, _CGGradientCreateWithColorComponents, _CGGradientRelease, _CGImageCreateWithJPEGDataProvider, _CGImageRelease, _CGPathAddArcToPoint, _CGPathAddEllipseInRect, _CGPathCloseSubpath, _CGPathCreateMutable, _CGPathMoveToPoint, _CGPathRelease, _CGPointZero, _CGRectGetHeight, _CGRectGetMaxX, _CGRectGetMaxY, _CGRectGetMidX, _CGRectGetMidY, _CGRectGetMinX, _CGRectGetMinY, _CGRectGetWidth, _CGRectInset, _CGRectOffset, _CGRectZero'
stub CoreText $fw/CoreText.framework/CoreText '_CTFontCreateWithName, _CTLineCreateWithAttributedString, _CTLineDraw, _CTLineGetTypographicBounds, _kCTFontAttributeName, _kCTForegroundColorAttributeName'
stub QuartzCore $fw/QuartzCore.framework/QuartzCore '_CACurrentMediaTime'
xcrun ld -dylib -arch armv7 -platform_version ios 6.0 6.1 -install_name /Library/MobileSubstrate/DynamicLibraries/RetroPods.dylib \
    -o RetroPods.dylib RetroPods.o art.o Hero.o libSystem.B.tbd libobjc.A.tbd CoreFoundation.tbd CoreGraphics.tbd CoreText.tbd QuartzCore.tbd
# The status bar glyph is its own small library, because it loads into every UIKit app.
xcrun ld -dylib -arch armv7 -platform_version ios 6.0 6.1 -install_name /Library/MobileSubstrate/DynamicLibraries/RetroPodsBar.dylib \
    -o RetroPodsBar.dylib bar.o bar-art.o libSystem.B.tbd libobjc.A.tbd CoreGraphics.tbd
codesign -f -s - --digest-algorithm=sha1,sha256 RetroPods.dylib
codesign --verify RetroPods.dylib
codesign -f -s - --digest-algorithm=sha1,sha256 RetroPodsBar.dylib
codesign --verify RetroPodsBar.dylib
cp ../RetroPodsBar.plist .
plutil -lint RetroPodsBar.plist
cp ../RetroPods.plist .
plutil -lint RetroPods.plist
file RetroPods.dylib
xcrun otool -L RetroPods.dylib

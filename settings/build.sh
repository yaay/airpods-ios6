#!/bin/sh
# Build the armv7 PreferenceLoader bundle.
set -eu
cd "$(dirname "$0")"
out=build/RetroPodsSettings.bundle
mkdir -p "$out"
plutil -convert xml1 -o "$out/Info.plist" Info.plist
plutil -lint RetroPodsSettings.plist "$out/Info.plist"
cp RetroPodsSettings.plist build/
clang -fobjc-arc -Wall -Werror Icon.m -framework AppKit -framework Foundation -o build/icon
(cd "$out" && ../icon)
flags='-target armv7-apple-ios6.0 -marm -Os -fblocks -fno-objc-exceptions -Wall -Wextra -Werror -Wno-deprecated-declarations'
xcrun --sdk iphoneos clang $flags -c Panel.m -o build/Panel.o
xcrun --sdk iphoneos clang -target armv7-apple-ios6.0 -marm -Os -Wall -Wextra -Werror -c Hero.c -o build/Hero.o
stub() {
    cat > "build/$1.tbd" <<STUB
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
stub pref /System/Library/PrivateFrameworks/Preferences.framework/Preferences '_OBJC_CLASS_$_PSListController, _OBJC_METACLASS_$_PSListController, _OBJC_CLASS_$_PSSpecifier'
stub foundation /System/Library/Frameworks/Foundation.framework/Foundation '_NSClassFromString, _OBJC_CLASS_$_NSArray, _OBJC_CLASS_$_NSIndexPath, _OBJC_CLASS_$_NSNotificationCenter, _OBJC_CLASS_$_NSNumber, _OBJC_CLASS_$_NSString, _OBJC_CLASS_$_NSTimer'
stub core /System/Library/Frameworks/CoreFoundation.framework/CoreFoundation '_CFPreferencesAppSynchronize, _CFPreferencesGetAppBooleanValue, _CFPreferencesGetAppIntegerValue, _CFPreferencesSetAppValue, ___CFConstantStringClassReference, _kCFBooleanFalse, _kCFBooleanTrue, _CFAttributedStringCreate, _CFDictionaryCreate, _CFRelease, _CFStringCreateWithCString, _kCFTypeDictionaryKeyCallBacks, _kCFTypeDictionaryValueCallBacks'
stub objc /usr/lib/libobjc.A.dylib '_OBJC_METACLASS_$_NSObject, __objc_empty_cache, _ivar_getOffset, _class_getInstanceVariable, _objc_enumerationMutation, _objc_msgSend, _objc_msgSendSuper2, _objc_msgSend_stret, _object_getIvar, _object_setIvar'
stub system /usr/lib/libSystem.B.dylib '_strstr, __Block_object_assign, __Block_object_dispose, __NSConcreteStackBlock, ___stack_chk_fail, ___stack_chk_guard, __dispatch_main_q, _dispatch_async, _dispatch_get_global_queue, _open, _close, _read, _write, _geteuid, _fstat, _dlopen, _time, _floorf, _memcmp, _snprintf, dyld_stub_binder'
fw=/System/Library/Frameworks
stub uikit $fw/UIKit.framework/UIKit '_OBJC_CLASS_$_UIColor, _OBJC_CLASS_$_UIFont, _OBJC_CLASS_$_UIImage, _OBJC_CLASS_$_UIImageView, _OBJC_CLASS_$_UILabel, _OBJC_CLASS_$_UIScreen, _OBJC_CLASS_$_UISegmentedControl, _OBJC_CLASS_$_UITableView, _OBJC_CLASS_$_UITableViewCell, _OBJC_CLASS_$_UIView, _OBJC_METACLASS_$_UIView'
stub graphics $fw/CoreGraphics.framework/CoreGraphics '_CGContextRotateCTM, _CGAffineTransformMakeScale, _CGBitmapContextCreate, _CGBitmapContextCreateImage, _CGColorCreate, _CGColorRelease, _CGColorSpaceCreateDeviceRGB, _CGColorSpaceRelease, _CGContextAddCurveToPoint, _CGContextAddLineToPoint, _CGContextAddPath, _CGContextAddQuadCurveToPoint, _CGContextBeginTransparencyLayer, _CGContextClip, _CGContextClosePath, _CGContextDrawLinearGradient, _CGContextEndTransparencyLayer, _CGContextFillEllipseInRect, _CGContextFillPath, _CGContextFillRect, _CGContextMoveToPoint, _CGContextReplacePathWithStrokedPath, _CGContextDrawRadialGradient, _CGContextClipToRect, _CGContextSetLineCap, _CGContextRelease, _CGContextRestoreGState, _CGContextSaveGState, _CGContextScaleCTM, _CGContextSetAlpha, _CGContextSetLineWidth, _CGContextSetRGBFillColor, _CGContextSetRGBStrokeColor, _CGContextSetShadowWithColor, _CGContextSetTextMatrix, _CGContextSetTextPosition, _CGContextStrokeEllipseInRect, _CGContextStrokePath, _CGContextTranslateCTM, _CGGradientCreateWithColorComponents, _CGGradientRelease, _CGImageRelease, _CGPathAddArcToPoint, _CGPathAddEllipseInRect, _CGPathCloseSubpath, _CGPathCreateMutable, _CGPathMoveToPoint, _CGPathRelease, _CGRectGetMaxX, _CGRectGetMaxY, _CGRectGetMinX, _CGRectGetMinY, _CGRectInset, _CGRectOffset, _CGRectZero'
stub text $fw/CoreText.framework/CoreText '_CTFontCreateWithName, _CTLineCreateWithAttributedString, _CTLineDraw, _CTLineGetTypographicBounds, _kCTFontAttributeName, _kCTForegroundColorAttributeName'
bin="$out/RetroPodsSettings"
xcrun ld -bundle -arch armv7 -platform_version ios 6.0 6.1 -dead_strip -o "$bin" build/Panel.o build/Hero.o build/*.tbd
codesign -f -s - --digest-algorithm=sha1,sha256 "$bin"
codesign --verify "$bin"
file "$bin"

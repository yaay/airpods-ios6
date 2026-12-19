#!/bin/sh
# Builds tweak-bt/build/btlog.dylib for iOS 6 armv7 with Xcode only (no Theos).
set -eu
cd "$(dirname "$0")"
mkdir -p build
cd build
xcrun --sdk iphoneos clang -target armv7-apple-ios6.0 -marm -Os -Wall -Wextra -Werror \
    -Wno-deprecated-declarations -fblocks -c ../btlog.c -o btlog.o
xcrun --sdk iphoneos clang -target armv7-apple-ios6.0 -marm -Os -Wall -Wextra -Werror \
    -c ../aap.c -o aap.o
stub() {
    cat > "$1.tbd" <<STUB
--- !tapi-tbd-v3
archs: [ armv7 ]
platform: ios
install-name: '/usr/lib/$1.dylib'
exports:
  - archs: [ armv7 ]
    symbols: [ $2 ]
...
STUB
}
stub libSystem.B '___stack_chk_fail, ___stack_chk_guard, _fopen, _fprintf, _fclose, _time, _sleep, _usleep, _memcpy, _memset, _bzero, _open, _close, _read, _write, _chown, _mkfifo, _unlink, _rename, _fstat, _geteuid, ___error, _strstr, _strlen, _memcmp, _arc4random, _access, _pthread_mutex_trylock, _pthread_mutex_unlock, _strcmp, _malloc, _free, _sysctl, _dlsym, _notify_register_dispatch, _dispatch_queue_create, _dispatch_time, _dispatch_after_f, __NSConcreteGlobalBlock, _pthread_create, _pthread_detach, __dyld_image_count, __dyld_get_image_name, __dyld_get_image_header, __dyld_get_image_vmaddr_slide, dyld_stub_binder'
cat > CoreFoundation.tbd <<STUB
--- !tapi-tbd-v3
archs: [ armv7 ]
platform: ios
install-name: '/System/Library/Frameworks/CoreFoundation.framework/CoreFoundation'
exports:
  - archs: [ armv7 ]
    symbols: [ _CFNumberCreate, _CFDictionaryCreate, _CFRelease, _CFNotificationCenterGetLocalCenter, _CFNotificationCenterPostNotification, _kCFTypeDictionaryKeyCallBacks, _kCFTypeDictionaryValueCallBacks, ___CFConstantStringClassReference ]
...
STUB
xcrun ld -dylib -arch armv7 -platform_version ios 6.0 6.1 \
    -install_name /Library/MobileSubstrate/DynamicLibraries/RetroPodsBT.dylib \
    -o btlog.dylib btlog.o aap.o libSystem.B.tbd CoreFoundation.tbd
codesign -f -s - --digest-algorithm=sha1,sha256 btlog.dylib
codesign --verify btlog.dylib
cp ../btlog.plist .
plutil -lint btlog.plist
file btlog.dylib

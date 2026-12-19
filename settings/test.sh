#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
clang -Wall -Werror -fblocks -fsanitize=address,undefined Test.m -framework Foundation -framework CoreFoundation -o build/test
build/test build/fixture
codesign --verify --strict build/RetroPodsSettings.bundle
codesign --verify ../tweak/build/RetroPods.dylib

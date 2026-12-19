#!/bin/sh
# Mac preview of the status bar glyph in tweak/bar-art.c
set -eu
cd "$(dirname "$0")/.."
mkdir -p tools/build build
clang -Wall -Wextra -Werror -O1 -o tools/build/bar-preview tools/bar-preview.c tweak/bar-art.c -framework CoreGraphics -framework ImageIO -framework CoreFoundation
tools/build/bar-preview "${1:-build/bar.png}"

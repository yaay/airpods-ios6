#!/bin/sh
# Mac preview of the Settings header artwork in settings/Hero.c
set -eu
cd "$(dirname "$0")/.."
mkdir -p settings/build
clang -Wall -Wextra -Werror -O1 -o settings/build/hero-preview settings/hero-preview.c settings/Hero.c -framework CoreGraphics -framework CoreText -framework ImageIO -framework CoreFoundation
settings/build/hero-preview "${1:-settings/build/hero.png}" "${2:-1}" "${3:-703}" "${4:-0}" "${5:-0}"

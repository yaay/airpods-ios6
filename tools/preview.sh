#!/bin/sh
# Mac preview of the popup artwork in tweak/art.c
set -eu
cd "$(dirname "$0")/.."
mkdir -p tools/build
clang -DRP_CARD_ART -Wall -Wextra -Werror -O1 -o tools/build/preview tools/preview.c tweak/art.c settings/Hero.c -framework CoreGraphics -framework CoreText -framework ImageIO -framework CoreFoundation
tools/build/preview "${1:-tools/preview.png}" "${2:-ready}" "${3:-1}" "${4:-0}" "${5:-0}"

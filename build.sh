#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
for name in aap stream; do
    clang -Wall -Wextra -Werror -fsanitize=address,undefined "tests/$name.c" -o "build/$name"
    "build/$name"
done
for dir in tweak tweak-bt settings; do sh "$dir/build.sh"; done
sh settings/test.sh
sh tools/preview.sh build/card.png exact
sh settings/hero-preview.sh build/settings.png
python3 -B packaging/build.py
python3 -B tests/package.py

#!/bin/sh
# Builds AppRecipes.MirrorClip.asi and its test. The compilers of llvm-mingw must be in PATH.
set -e
cd "$(dirname "$0")"
i686-w64-mingw32-clang -O2 -Wall -Wextra -Werror -shared -static -s -o AppRecipes.MirrorClip.asi mirror_clip.c
i686-w64-mingw32-clang -O1 -Wall -Wextra -static -Wl,--image-base,0x400000 -Wl,--disable-dynamicbase -o test_mirror_clip.exe test_mirror_clip.c

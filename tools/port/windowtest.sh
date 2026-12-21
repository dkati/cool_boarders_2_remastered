#!/bin/sh
# Minimizes the game's window again and again, without the game: sh tools/port/windowtest.sh [ROUNDS] [SECONDS]   Prints "0 wrong".
set -e
cd "$(dirname "$0")/../.."
D=build/windowtest
mkdir -p $D
"${CB2_GCC_DIR:-$HOME/.local/share/winlibs-gcc-16.2.0}/mingw64/bin/gcc.exe" -O2 -g -Wall -Wextra -Wno-unused-parameter -Iport \
    tools/port/windowtest.c port/platform.c port/video.c port/hd_pictures.c port/gpu.c port/settings.c port/weather.c port/tracks.c port/cups.c port/endless.c port/challenges.c port/prize_boards.c port/graphics_cards.c port/controller.c port/controls.c -o $D/windowtest.exe \
    -Wl,--image-base=0x60200000 -Wl,--disable-dynamicbase -lgdi32 -luser32 -lwinmm -lhid -lsetupapi
cd $D
./windowtest.exe "${1:-60}" "${2:-20}"

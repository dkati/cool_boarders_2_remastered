#!/bin/sh
# Compare the picture that Direct3D draws (port/video.c) with the PS1's (port/gpu.c), without the game:
#   sh tools/port/videotest.sh [rounds] [warp]
# See videotest.c; pictures to look at are written to build/videotest/.
set -e
cd "$(dirname "$0")/../.."
CC=${CB2_GCC_DIR:-$HOME/.local/share/winlibs-gcc-16.2.0}/mingw64/bin/gcc.exe
D=build/videotest
mkdir -p $D
$CC -O2 -g -Wall -Wextra -Wno-unused-parameter -Iport port/gpu.c port/video.c port/hd_pictures.c port/settings.c port/weather.c port/tracks.c port/cups.c port/endless.c port/challenges.c port/prize_boards.c port/graphics_cards.c tools/port/videotest.c -o $D/videotest.exe -lgdi32 -luser32
$D/videotest.exe ${1:-20} $2

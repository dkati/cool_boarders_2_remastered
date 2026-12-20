#!/bin/sh
# Build the course picker: sh picker/build.sh -> build/picker/cb2pick.exe (or `make picker`)
set -e
cd "$(dirname "$0")/.."
BIN=${CB2_GCC_DIR:-$HOME/.local/share/winlibs-gcc-16.2.0}/mingw64/bin
[ -x "$BIN/gcc.exe" ] || { echo "no GCC in $BIN: run make setup (or sh tools/port/get_gcc.sh)"; exit 1; }
O=build/picker
mkdir -p $O
sh tools/resource.sh editor/cb2workshop.ico "Cool Boarders 2: play a course" $O/icon.res
"$BIN/gcc" -O2 -Wall -Wextra -municode picker/picker.c $O/icon.res -o $O/cb2pick.exe -mwindows -luser32 -lgdi32
echo "built $O/cb2pick.exe"

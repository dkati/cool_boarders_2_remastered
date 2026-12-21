#!/bin/sh
# make release: an internal release in the folder release/ (made if it is not there): the three programs, the read-me, an
# empty original_rom/ for the discs and the HD pictures of textures/ (not textures/dump, which the game never reads).
# The game makes saves/, the workshop boards/ and clothes/ by themselves. Whatever else is in release/ (saves, cb2.ini,
# discs that you put there to try it) is left alone; disc images are never copied in.
# Not for GitHub: the HD pictures are made from the game's files.
set -e
cd "$(dirname "$0")/.."
BIN=${CB2_GCC_DIR:-$HOME/.local/share/winlibs-gcc-16.2.0}/mingw64/bin
version=$(tr -d ' \r\n' < VERSION)
D=release
mkdir -p "$D/original_rom"
for exe in port/cb2.exe editor/cb2workshop.exe picker/cb2pick.exe; do # what only a debugger reads is most of it
    name=${exe#*/}
    "$BIN/strip.exe" -g "build/$exe" -o "$D/$name" || { echo "$D/$name is running: close it and try again"; exit 1; }
done
sed "s/VERSION/$version/; s/\$/\r/" tools/release_readme.txt > "$D/README.txt"
sed 's/$/\r/' > "$D/original_rom/put your discs here.txt" <<'TXT'
Put the .cue and all .bin files of your own discs into this folder, just as they are. Folders in it are fine too.
The game sees by itself which version each one is:

Cool Boarders 2, US version (SCUS-94358)              needed
Cool Boarders 2 - Killing Session, Japan (SLPS-00967)  not needed: more boards, voices, pictures and videos
Cool Boarders 2, European version (SCES-00992)        not needed: more music, another title screen
TXT
if [ -d textures ]; then
    echo "$version" > textures/version.txt # the main menu shows it (port/version.c)
    # the same as textures/ without dump: only changed pictures are copied, removed ones go
    MSYS2_ARG_CONV_EXCL='*' robocopy textures "$D\\textures" /MIR /XD dump /NFL /NDL /NJH /NJS /NP >/dev/null || [ $? -lt 8 ] ||
        { echo "copying textures failed"; exit 1; }
else
    echo "no textures/: the release has no HD pictures (python tools/hd/make_hd.py makes them)"
fi
echo "release/ is ready, version $version:"
ls -1 "$D"
echo "textures: $(find "$D/textures" -type f 2>/dev/null | wc -l) pictures, $(du -sh "$D/textures" 2>/dev/null | cut -f1)"

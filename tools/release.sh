#!/bin/sh
# make release: the two zips of a release, in the folder release/ (VERSION is the number in the file VERSION):
#   CB2-Remaster-VERSION.zip   cb2.exe, cb2workshop.exe, README.txt and original_rom/ with only a note in it
#   hd_textures VERSION.zip    the folder textures/, without textures/dump, which the game never reads
# They are put together in build/release and tested. Only then release/ is cleaned: it keeps these two and
# dkatis_test_files.zip; everything else in it goes to the Recycle Bin.
# Disc images are never copied. The HD pictures are made from the game's files: never into git.
# RELEASE_DIR=folder: another folder than release/ (to try this script)
set -e
cd "$(dirname "$0")/.."
BIN=${CB2_GCC_DIR:-$HOME/.local/share/winlibs-gcc-16.2.0}/mingw64/bin
TAR=$(cygpath -u "$SYSTEMROOT")/System32/tar.exe # Windows' own: it writes zips
version=$(tr -d ' \r\n' < VERSION)
D=${RELEASE_DIR:-release}
W=build/release
GAME="CB2-Remaster-$version.zip"
PICTURES="hd_textures $version.zip"
KEEP=dkatis_test_files.zip
[ -n "$version" ] || { echo "the file VERSION is empty"; exit 1; }
[ -d textures ] || { echo "no textures/: python tools/hd/make_hd.py makes the HD pictures"; exit 1; }

rm -rf "$W"
mkdir -p "$W/game/original_rom" "$D"
for exe in port/cb2.exe editor/cb2workshop.exe; do # what only a debugger reads is most of it
    "$BIN/strip.exe" -g "build/$exe" -o "$W/game/${exe#*/}"
done
sed "s/VERSION/$version/; s/\$/\r/" tools/release_readme.txt > "$W/game/README.txt"
sed 's/$/\r/' > "$W/game/original_rom/put your discs here.txt" <<'TXT'
Put the .cue and all .bin files of your own discs into this folder, just as they are. Folders in it are fine too.
The game sees by itself which version each one is:

Cool Boarders 2, US version (SCUS-94358)              needed
Cool Boarders 2 - Killing Session, Japan (SLPS-00967)  not needed: more boards, voices, pictures and videos
Cool Boarders 2, European version (SCES-00992)        not needed: more music, another title screen
TXT

echo "zipping the game"
"$TAR" -a -c -f "$W/$GAME" -C "$W/game" cb2.exe cb2workshop.exe README.txt original_rom
echo "zipping the HD pictures"
echo "$version" > textures/version.txt # the main menu shows it (port/version.c)
"$TAR" -a -c -f "$W/$PICTURES" --options zip:compression=store --exclude textures/dump textures # PNGs do not get smaller

# are they whole, and is all of it in there?
"$TAR" -x -O -f "$W/$GAME" > /dev/null
"$TAR" -x -O -f "$W/$PICTURES" > /dev/null
in_zip=$("$TAR" -t -f "$W/$PICTURES" | tr -d '\r' | grep -vc '/$')
there=$(find textures -path textures/dump -prune -o -type f -print | wc -l)
[ "$in_zip" -eq "$there" ] || { echo "$PICTURES has $in_zip files, textures/ has $there: release/ stays as it was"; exit 1; }

mv -f "$W/$GAME" "$W/$PICTURES" "$D/"
rm -rf "$W"
CB2_D=$(cygpath -w "$D") CB2_KEEP="$GAME|$PICTURES|$KEEP" powershell.exe -NoProfile -Command '
    Add-Type -AssemblyName Microsoft.VisualBasic
    $ErrorActionPreference = "Stop"
    $keep = $env:CB2_KEEP.Split("|")
    foreach ($i in Get-ChildItem -LiteralPath $env:CB2_D -Force) {
        if ($keep -contains $i.Name) { continue }
        if ($i.PSIsContainer) { [Microsoft.VisualBasic.FileIO.FileSystem]::DeleteDirectory($i.FullName, "OnlyErrorDialogs", "SendToRecycleBin") }
        else { [Microsoft.VisualBasic.FileIO.FileSystem]::DeleteFile($i.FullName, "OnlyErrorDialogs", "SendToRecycleBin") }
        "to the Recycle Bin: " + $i.Name
    }' || { echo "the zips are ready, but $D/ could not be cleaned: is something in it open?"; exit 1; }
echo "$D/ is ready, version $version:"
du -h "$D"/*

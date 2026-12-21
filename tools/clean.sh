#!/bin/sh
# make clean: delete what was built for Windows. make distclean (clean.sh all): also the PS1 build and what splat made
# from the disc. Nothing of the player's is in these places.
# release/ too: only the zips of make release, of any version, and dkatis_test_files.zip stay in it.
set -e
cd "$(dirname "$0")/.."
if [ "$1" = all ]; then
    rm -rf build asm assets scus_943.58.ld scus_943.58.d undefined_*_auto.txt ovl/*.ld ovl/*.d ovl/*.undefined_*_auto.txt
else
    for f in build/*; do
        case $f in
            build/SCUS_943.58|build/scus_943.58.*|build/ovl|build/asm|build/src|build/assets) ;; # ps1.mk: slow to make
            *) rm -rf "$f" ;;
        esac
    done
fi
find tools -name __pycache__ -prune -exec rm -rf {} +
rm -rf __pycache__
sh tools/clean_release.sh release "CB2-Remaster-*.zip" "hd_textures *.zip"
echo "clean"

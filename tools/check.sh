#!/bin/sh
# make check: all of it, some minutes. Both compilers, the PS1 files against the disc, the C code, the tests
cd "$(dirname "$0")/.."
mkdir -p build
bad=0
step() { # name, how the good one ends, command
    name=$1 good=$2 log=build/check_$1.txt
    shift 2
    "$@" > "$log" 2>&1
    if grep -q "$good" "$log" && ! grep -q "warning:\|error:" "$log"; then echo "$name: good"
    else echo "$name: WRONG, see $log"; bad=1; fi
}
sh tools/ps1.sh > build/check_ps1.txt 2>&1 || bad=1 # (its old compiler warns; what counts is that the files are the same)
n=$(grep -c ": OK" build/check_ps1.txt)
[ "$n" = 15 ] || bad=1
echo "PS1 files that are like the disc's: $n of 15"
step game "^built" sh port/build.sh
step game_clang "^built" sh port/build.sh clang
step workshop "^built" sh editor/build.sh
step picker "^built" sh picker/build.sh
found=$(python tools/check_args.py; python tools/check_returns.py)
[ -z "$found" ] || { echo "$found"; bad=1; }
python tools/port/ptrcheck.py | tail -1
python tools/port/argcheck.py | tail -1
sh tools/test.sh || bad=1
[ $bad = 0 ] && echo "all good"
exit $bad

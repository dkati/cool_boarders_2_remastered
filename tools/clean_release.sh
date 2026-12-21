#!/bin/sh
# sh tools/clean_release.sh FOLDER NAME...: everything in the folder goes to the Recycle Bin, except the files with these
# names (* stands for anything) and dkatis_test_files.zip. For make release and make clean.
set -e
D=$1
shift
[ -d "$D" ] || exit 0
keep=dkatis_test_files.zip
for name; do keep="$keep|$name"; done
CB2_D=$(cygpath -w "$D") CB2_KEEP=$keep powershell.exe -NoProfile -Command '
    Add-Type -AssemblyName Microsoft.VisualBasic
    $ErrorActionPreference = "Stop"
    $keep = $env:CB2_KEEP.Split("|")
    foreach ($i in Get-ChildItem -LiteralPath $env:CB2_D -Force) {
        if (-not $i.PSIsContainer -and ($keep | Where-Object { $i.Name -like $_ })) { continue }
        if ($i.PSIsContainer) { [Microsoft.VisualBasic.FileIO.FileSystem]::DeleteDirectory($i.FullName, "OnlyErrorDialogs", "SendToRecycleBin") }
        else { [Microsoft.VisualBasic.FileIO.FileSystem]::DeleteFile($i.FullName, "OnlyErrorDialogs", "SendToRecycleBin") }
        "to the Recycle Bin: " + $i.Name
    }' || { echo "$D/ could not be cleaned: is something in it open?"; exit 1; }

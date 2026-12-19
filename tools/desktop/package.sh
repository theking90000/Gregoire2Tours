#!/usr/bin/env bash
# Packs a distribution build into the archive players download (C36):
#
#   tools/desktop/package.sh <macos|windows|linux> <version> <out dir>
#
#   macos   build/dist-macos/app/Gregoire2Tours.app -> Gregoire2Tours-<version>-macos.zip
#   windows build/dist-windows/app/Gregoire2Tours.exe -> Gregoire2Tours-<version>-windows.zip
#   linux   build/dist-linux/app/Gregoire2Tours -> Gregoire2Tours-<version>-linux.tar.gz
#
# One program each, its data inside. Prints the archive's path. Run from the
# repository's root, after `cmake --build --preset dist-<system>`.
set -euo pipefail

system=$1
version=$2
out=$3
mkdir -p "$out"
name="Gregoire2Tours-$version-$system"

case "$system" in
macos)
    # ditto, as Apple advises for an app; --keepParent puts Gregoire2Tours.app
    # at the top; no extended attributes (no ._ files: nothing in them counts).
    archive="$out/$name.zip"
    ditto -c -k --norsrc --noextattr --keepParent build/dist-macos/app/Gregoire2Tours.app "$archive"
    ;;
windows)
    archive="$out/$name.zip"
    # Only the program at the archive's top (PowerShell, on GitHub's Windows).
    pwsh -NoProfile -Command "Compress-Archive -Path build/dist-windows/app/Gregoire2Tours.exe -DestinationPath '$archive' -Force"
    ;;
linux)
    archive="$out/$name.tar.gz"
    tar -czf "$archive" -C build/dist-linux/app Gregoire2Tours
    ;;
*)
    echo "unknown system '$system' (macos, windows, linux)" >&2
    exit 1
    ;;
esac
echo "$archive"

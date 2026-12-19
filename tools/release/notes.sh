#!/usr/bin/env bash
# The text of a version's GitHub Release (C35, C36): writes title.txt (the
# version's title in CHANGELOG.md, « 0.26.0 — … ») and notes.md (its section,
# then where the downloads are). Run from the root of the version's checkout.
#
#   tools/release/notes.sh <version>
set -euo pipefail

version=$1
awk -v v="$version" '
  /^## / { if (found) exit; if (index($0, "## " v " ") == 1) { found = 1; print substr($0, 4) > "title.txt"; next } }
  found { print }
' CHANGELOG.md > notes.md
if [ ! -s title.txt ]; then
    echo "$version" > title.txt
    echo "Pas de section $version dans CHANGELOG.md." > notes.md
fi
cat >> notes.md <<NOTES

---

Ci-dessous, dans « Assets » (mode d'emploi : docs/PUBLIER.md) :

- Android : **Gregoire2Tours-$version.apk** ;
- macOS (Mac Apple ou Intel, macOS 13.3 ou plus récent) : **Gregoire2Tours-$version-macos.zip** ;
- Windows (10 ou 11, 64 bits) : **Gregoire2Tours-$version-windows.zip** ;
- Linux (64 bits) : **Gregoire2Tours-$version-linux.tar.gz**.
NOTES

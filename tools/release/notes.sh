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

if [[ ${GITHUB_EVENT_NAME:-push} == push ]]; then
    cat >> notes.md <<'NOTES'

Pour héberger le jeu, décompressez **greg2-web.zip** dans le répertoire servi sous `/greg2/`.
Le serveur Linux est disponible pour **amd64** et **arm64** avec un script d’installation **greg2-deploy.sh**.
Consultez le [guide d’installation](https://github.com/theking90000/Gregoire2Tours/blob/main/server/README.md).
NOTES
fi

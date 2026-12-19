#!/usr/bin/env bash
# Attaches files to a version's GitHub Release (C36), making the Release if
# nobody made it yet. Run from the root of the version's checkout (its
# CHANGELOG.md), with GH_TOKEN set; the workflows run the copy of the
# workflow's own commit (.ci/), so that an older version can be built too.
#
#   tools/release/attach.sh publish <tag> <version> <files…>   the tag's Release
#   tools/release/attach.sh draft <tag> <version> <files…>     a draft for a trial
#
# Two jobs attach to the same Release (the APK's, the desktop programs'):
# the workflows run them one after the other (« needs »), never at once, so
# that two « create » never race. Whichever comes first makes the Release;
# the next one only uploads (--clobber: a job run again replaces its files).
set -euo pipefail

mode=$1
tag=$2
version=$3
shift 3

if gh release view "$tag" > /dev/null 2>&1; then
    gh release upload "$tag" "$@" --clobber
else
    "$(dirname "$0")/notes.sh" "$version"
    title="Grégoire2Tours $(cat title.txt)"
    if [ "$mode" = publish ]; then
        gh release create "$tag" "$@" --verify-tag --title "$title" --notes-file notes.md
    else
        gh release create "$tag" "$@" --draft --target "$(git rev-parse HEAD)" \
            --title "$title (essai)" --notes-file notes.md
    fi
fi
echo "Release $tag:"
gh release view "$tag" --json name,isDraft,tagName,assets \
    --jq '{name, isDraft, tagName, assets: [.assets[] | "\(.name) \(.size)"]}'

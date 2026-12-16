#!/bin/sh
# Compare the production ink pass with two alternate light rigs, through the native UI.
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
work=$(mktemp -d "$PWD/build/stash-light.XXXXXXXX")
trap 'rm -rf "$work"' EXIT
for rig in sodium ultraviolet; do
    mkdir -p "$work/$rig"
    cp -R art/icons/plates "$work/$rig/plates"
    python3 tools/render-icons.py --cache "$work/$rig/plates" --output "$work/$rig/items.bin.gz" \
        --lighting "art/icons/$rig.json" --items Lumen Oracle Torch Survey Visor Antiserum Cassette FlareBulb "$@"
done
sh tools/capture.sh --tour --lighting "$work"

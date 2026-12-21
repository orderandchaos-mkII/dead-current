#!/usr/bin/env bash
# Rebuild all four edits and the eight silent loops.
set -euo pipefail
cd "$(dirname "$0")/../../.."
R=tools/reel/overdrive
W=build/overdrive
mkdir -p "$W"
node "$R/lineup.cjs"
if [[ -z "${PYTHON:-}" ]]; then
  PYTHON=python3
  if ! "$PYTHON" -c 'import numpy' 2>/dev/null; then
    for p in /Applications/Blender.app/Contents/Resources/*/python/bin/python3.*; do
      if [[ -x "$p" ]] && "$p" -c 'import numpy' 2>/dev/null; then PYTHON="$p"; break; fi
    done
  fi
fi
"$PYTHON" -c 'import numpy'
for binary in film covers; do
  # shellcheck disable=SC2046
  "${CXX:-c++}" -std=c++17 -O3 -ffast-math -Wall -Wextra "$R/$binary.cpp" \
    $(pkg-config --cflags --libs cairo freetype2 libpng libwebp) -o "$W/$binary"
done
"$W/film" --check
"$W/covers"
"$PYTHON" -B "$R/pictures.py"
"$PYTHON" -B "$R/sound.py"
"$PYTHON" -B "$R/deliver.py"
"$PYTHON" -B "$R/verify.py"
"$PYTHON" -B "$R/package.py"
if [[ "${1:-}" == --qr ]]; then
  "${CXX:-c++}" -std=c++17 -O2 -fobjc-arc -framework Foundation -framework CoreImage \
    "$R/read-code.mm" -o "$W/read-code"
  "$PYTHON" -B "$R/verify.py" --qr
fi

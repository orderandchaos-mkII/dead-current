#!/usr/bin/env bash
# Local-only capture, edit, print and checks for the two Live Fire layouts.
set -euo pipefail
cd "$(dirname "$0")/../../.."
export PATH="$HOME/.cargo/bin:/opt/homebrew/bin:/usr/local/bin:$PATH"
R=tools/reel/live-fire
W=build/weapon-promo
OUT=captures/local/weapon-promo/Night-Shift
mode=${1:---all}
mkdir -p "$W" "$OUT"
if [[ -z "${PYTHON:-}" ]]; then
  PYTHON=python3
  if ! "$PYTHON" -c 'import numpy' 2>/dev/null; then
    for p in /Applications/Blender.app/Contents/Resources/*/python/bin/python3.*; do
      if [[ -x "$p" ]] && "$p" -c 'import numpy' 2>/dev/null; then PYTHON="$p"; break; fi
    done
  fi
fi
"$PYTHON" -B -c 'import numpy'
case "$mode" in
  --all|--shoot|--edit|--night|--verify|--package|--compile) ;;
  *) echo 'Use --all, --shoot, --compile, --edit, --night, --verify or --package' >&2; exit 2 ;;
esac
if [[ "$mode" == --verify ]]; then
  exec "$PYTHON" -B "$R/verify.py" --delivery
elif [[ "$mode" == --package ]]; then
  exec "$PYTHON" -B "$R/package.py"
fi
"$PYTHON" -B "$R/cut.py"
if [[ "$mode" != --edit ]]; then
  B=${LIVE_FIRE_BUILD:-$W/game}
  if [[ -z "${LIVE_FIRE_BUILD:-}" ]]; then
    cmake -S . -B "$B" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
    cmake --build "$B" --target dead-current --parallel 4
  fi
  # A snapshot may include its exact headers. Never mix its layouts with
  # newer assets while the game is being recompiled in another directory.
  headers=.
  if [[ -f "$B/src/game.hpp" && -f "$B/tests/device-reel.hpp" ]]; then headers="$B"; fi
  for map in highcross blackpine; do
    test -s "$B/assets/$map.bin.gz"
    if [[ -f "$B/districts/$map.bin.gz" ]]; then
      cmp "$B/districts/$map.bin.gz" "$B/assets/$map.bin.gz"
    fi
  done
  gl=(-lGL)
  if [[ "$(uname -s)" == Darwin ]]; then gl=(-framework OpenGL); fi
  libs=(sdl3 libpng opus freetype2 libjpeg libenet)
  # shellcheck disable=SC2046
  "${CXX:-c++}" -std=c++17 -O2 -Wall -Wextra -Wno-missing-braces -DNDEBUG -DDC_FULL_DISTRICTS -DDC_HIGHCROSS -DDC_BLACKPINE \
    -I"$headers/tests" -I"$headers/src" $(pkg-config --cflags "${libs[@]}") \
    "$R/camera.cpp" "$headers/src/render.cpp" "$headers/src/device.cpp" \
    "$headers/src/figures.cpp" "$headers/src/effects.cpp" \
    "$B/libfrontend.a" "$B/libsim.a" -lz "${gl[@]}" \
    $(pkg-config --libs "${libs[@]}") -o "$W/shoot"
  if [[ "$mode" == --night ]]; then
    exec "$PYTHON" -B "$R/night.py" --assets "$B/assets"
  fi
  if [[ "$mode" != --compile ]]; then
    "$PYTHON" -B "$R/cut.py"
    "$W/shoot" "$B/assets/" "$OUT/negative" 1920 1080 "$W/takes.txt" all both
    "$PYTHON" -B -c "import sys; sys.path.insert(0, '$R'); import verify; verify.check_takes()"
  fi
  if [[ "$mode" == --shoot ]]; then exit 0; fi
fi
if [[ ! -s build/overdrive/weapons.bin || ! -s build/overdrive/lineup.txt ]]; then
  node tools/reel/overdrive/lineup.cjs
fi
# shellcheck disable=SC2046
"${CXX:-c++}" -std=c++17 -O3 -Wall -Wextra "$R/film.cpp" \
  $(pkg-config --cflags --libs cairo freetype2 libwebp libpng libjpeg) -o "$W/film"
if [[ "$mode" == --compile ]]; then exit 0; fi
"$PYTHON" -B "$R/sound.py"
"$PYTHON" -B "$R/deliver.py"
"$PYTHON" -B "$R/verify.py"
if [[ "$mode" == --all ]]; then "$PYTHON" -B "$R/night.py" --assets "$B/assets"; fi
"$PYTHON" -B "$R/package.py"

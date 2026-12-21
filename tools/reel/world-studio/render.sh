#!/usr/bin/env bash
# Rebuild the Canal District films. Only --web updates public site files.
set -euo pipefail
cd "$(dirname "$0")/../../.."
R=tools/reel/world-studio
W=build/world-studio-reel
T=tools/studio-rs
web=false
qr=false
verify=false
for arg in "$@"; do
  case "$arg" in
    --web) web=true ;;
    --qr) qr=true ;;
    --verify) verify=true ;;
    *) echo "Usage: $0 [--web] [--qr] [--verify]" >&2; exit 2 ;;
  esac
done
mkdir -p "$W"
if [[ -z "${PYTHON:-}" ]]; then
  PYTHON=python3
  if ! "$PYTHON" -c 'import numpy' 2>/dev/null; then
    for p in /Applications/Blender.app/Contents/Resources/*/python/bin/python3.*; do
      if [[ -x "$p" ]] && "$p" -c 'import numpy' 2>/dev/null; then PYTHON="$p"; break; fi
    done
  fi
fi
"$PYTHON" -c 'import numpy'
if ! "$verify"; then
  "$PYTHON" -B "$R/track.py"
  node "$R/atlas.cjs"
  cargo build --release --locked --manifest-path "$T/Cargo.toml" --example world-studio-reel
  # shellcheck disable=SC2046
  "${CXX:-c++}" -std=c++17 -O3 -Wall -Wextra "$R/picture.cpp" \
    $(pkg-config --cflags --libs cairo freetype2 libpng libwebp) -o "$W/picture"
  capture="${CARGO_TARGET_DIR:-$T/target}/release/examples/world-studio-reel"
  "$capture" wide
  "$capture" tall
  "$PYTHON" -B "$R/canal.py"
  "$PYTHON" -B "$R/export.py" all
  "$PYTHON" -B "$R/package.py"
  if "$web"; then
    cp "$R/web.json" "$W/web.json"
    "$capture" web
    bash "$R/web.sh"
  fi
fi
set --
if "$web"; then set -- "$@" --web; fi
if "$verify" && [[ ! -f "$W/wide/0000.rgba" || ! -f "$W/tall/0000.rgba" ]]; then
  set -- "$@" --without-raw
fi
if "$qr"; then
  "${CXX:-c++}" -std=c++17 -O2 -fobjc-arc -framework Foundation -framework CoreImage \
    tools/reel/overdrive/read-code.mm -o "$W/read-code"
  set -- "$@" --qr
fi
"$PYTHON" -B "$R/verify.py" "$@"

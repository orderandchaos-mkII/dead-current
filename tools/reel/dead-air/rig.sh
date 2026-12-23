#!/bin/bash
# From the repository root. Keep the offscreen target separate from the installed game.
set -eu
export PATH="$HOME/.cargo/bin:/opt/homebrew/bin:$PATH"
if [[ -z ${ANGLE_DIR:-} ]]; then
  for lib in "$HOME"/Library/Caches/ms-playwright/chromium_headless_shell-*/chrome-headless-shell-mac-*/; do
    if [[ -f "$lib/libEGL.dylib" ]]; then ANGLE_DIR="$lib"; fi
  done
fi
: "${ANGLE_DIR:?Set ANGLE_DIR to the ANGLE directory with SwiftShader}"
export ANGLE_DIR
export VK_ICD_FILENAMES="$ANGLE_DIR/vk_swiftshader_icd.json"
if [[ ! -f $VK_ICD_FILENAMES ]]; then echo "Missing $VK_ICD_FILENAMES" >&2; exit 1; fi
R=tools/reel/dead-air
W=build/dead-air
case "${1:-build}" in
  build)
    cmake -S "$R" -B "$W" -DCMAKE_BUILD_TYPE=Release -DDC_ANGLE_DIR="$ANGLE_DIR"
    cmake --build "$W" --parallel "${JOBS:-5}" --target camera print-film ;;
  shoot)
    shift
    root=$PWD
    cd "$ANGLE_DIR"
    exec "$root/$W/camera" "$root/$W/assets/" "$root/$W/" "$@" ;;
  *) echo 'Use build or shoot' >&2; exit 1 ;;
esac

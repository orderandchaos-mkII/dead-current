#!/bin/sh
# Optional development tool. Uses the real game renderer with an EGL pbuffer.
set -eu
cd "$(dirname "$0")/.."
root="$(pwd)"
art="$root/assets"
output="$root/build/render"
if [ "${1:-}" = --packaged ]; then
    shift
    art="$root/build/Dead Current.app/Contents/Resources/assets"
    output="$root/build/app-render"
    if [ ! -d "$art" ]; then
        echo "Build the mac-app target before checking its packaged resources." >&2
        exit 1
    fi
fi
lib="${ANGLE_DIR:-}"
if [ -z "$lib" ] && [ "$(uname)" = Darwin ]; then
    for candidate in "$HOME"/Library/Caches/ms-playwright/chromium_headless_shell-*/chrome-headless-shell-mac-*/; do
        if [ -f "${candidate}libEGL.dylib" ]; then lib="$candidate"; fi
    done
fi
if [ -z "$lib" ] || [ ! -f "$lib/vk_swiftshader_icd.json" ]; then
    echo "Set ANGLE_DIR to the folder containing ANGLE, EGL, GLESv2 and vk_swiftshader_icd.json." >&2
    exit 1
fi
lib="$(cd "$lib" && pwd)"
cmake -S . -B build/capture -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF -DDC_ANGLE_DIR="$lib"
cmake --build build/capture --parallel "${JOBS:-5}" --target dead-current-capture
mkdir -p "$output"
if [ "${3:-}" = props ]; then node tools/export-props.cjs --sheet; fi
cd "$lib"
VK_ICD_FILENAMES="$lib/vk_swiftshader_icd.json" "$root/build/capture/dead-current-capture" "$art/" "$output/" "$@"

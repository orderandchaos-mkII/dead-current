#!/bin/sh
# Optional development tool. Uses the real game renderer with an EGL pbuffer.
set -eu
cd "$(dirname "$0")/.."
root="$(pwd)"
art="$root/assets"
output="$root/captures/local/native"
if [ "${1:-}" = --packaged ]; then
    shift
    art="$root/build/Dead Current.app/Contents/Resources/assets"
    output="$root/captures/local/packaged"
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
if [ "${1:-}" = --workbench ] || [ "${1:-}" = --items ]; then
    if [ "$art" = "$root/assets" ]; then art="$root/build/capture/assets"; fi
    output="$output/workbench"
fi
if [ "${1:-}" = --weapons ]; then
    if [ "$art" = "$root/assets" ]; then art="$root/build/capture/assets"; fi
    output="$output/weapons"
fi
if [ "${1:-}" = --seven ]; then
    # A lens test must never replace a finished plate in the 1080p rolls.
    if [ "$art" = "$root/assets" ]; then art="$root/build/capture/assets"; fi
    case "${2:-}:${3:-}" in
        *:angles|*:angle-keys|*:angle-test|*:portrait|*:portrait-keys|*:portrait-test|*:inserts|*:insert-keys) output="$root/captures/local/throughborn/cameras/$3" ;;
        1920:wide|1920:tall|1920:escape) output="$root/captures/local/throughborn/$3" ;;
        1080:square) output="$root/captures/local/throughborn/square" ;;
        *:square*) output="$root/captures/local/throughborn/square-preview" ;;
        *:tall*) output="$root/captures/local/throughborn/tall-preview" ;;
        *) output="$root/captures/local/throughborn/wide-preview" ;;
    esac
    if [ "${6:-}" = night ]; then output="$output/blackout"; fi
fi
if [ "${1:-}" = --tour ] && [ "${3:-}" = film ]; then
    case "${2:-}" in
        --investigate) film=investigation ;;
        --creatures) film=throughborn ;;
        --swallow) film=swallow ;;
        --pursuit) film=pursuit ;;
        --undertide) film=undertide ;;
        --falls) film=falls ;;
        --melee) film=melee ;;
        --choir) film=choir ;;
        --operator) film=operator ;;
        --visitors) film=visitors ;;
        --moth) film=moth ;;
        --porter) film=porter ;;
        --negative) film=negative ;;
        --kiln) film=kiln ;;
        --throws) film=throws ;;
        --ordnance) film=ordnance ;;
        *) echo "Unknown film sequence $2" >&2; exit 2 ;;
    esac
    output="$root/captures/local/sequences/$film"
fi
mkdir -p "$output"
if [ "${3:-}" = props ]; then node tools/export-props.cjs --sheet "$output"; fi
echo "Writing captures to $output"
cd "$lib"
VK_ICD_FILENAMES="$lib/vk_swiftshader_icd.json" "$root/build/capture/dead-current-capture" "$art/" "$output/" "$@"

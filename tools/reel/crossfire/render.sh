#!/usr/bin/env bash
# Rebuild the local trailer from any directory. No deploy or website edits.
set -euo pipefail
cd "$(dirname "$0")/../../.."
r=tools/reel/crossfire
out=captures/local/crossfire
build=build/streets
py="${PYTHON:-python3}"
if [[ -z "${PYTHON:-}" ]] && ! "$py" -c 'import numpy' 2>/dev/null; then
    for exe in /Applications/Blender.app/Contents/Resources/*/python/bin/python3.*; do
        if [[ -x $exe ]] && "$exe" -c 'import numpy' 2>/dev/null; then py="$exe"; break; fi
    done
fi
"$py" -c 'import numpy'
if [[ -z "${FFMPEG:-}" ]] && ! command -v ffmpeg >/dev/null; then
    for exe in build/turntable-tools/imageio_ffmpeg/binaries/ffmpeg-*; do
        if [[ -x $exe ]]; then export FFMPEG="$exe"; break; fi
    done
fi
"${FFMPEG:-ffmpeg}" -version >/dev/null
mkdir -p "$out" build
mode="${1:---all}"
case "$mode" in
    --all|--shoot)
        cmake -S . -B "$build" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DDC_DISTRICT_TRIAL=ON
        cmake --build "$build" --target crossfire -j 6
        shift || true
        "$py" "$r/capture.py" --build "$build" "$@"
        if [[ $mode == --shoot ]]; then exit 0; fi
        ;;
    --edit|--print|--verify) ;;
    *) echo "Usage: $0 [--all | --shoot [roll ...] | --edit | --print | --verify]" >&2; exit 2 ;;
esac
if [[ $mode == --edit || $mode == --all ]]; then
    "$py" "$r/score.py"
    "$py" "$r/mix.py"
fi
if [[ $mode != --verify ]]; then bash "$r/encode.sh" all; fi
"$py" "$r/verify.py"
if [[ $mode != --verify ]]; then "$py" "$r/pack.py"; fi

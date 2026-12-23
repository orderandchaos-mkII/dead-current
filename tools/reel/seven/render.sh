#!/bin/sh
# Shoot, cut, score and verify four films and the two alternate edits.
set -eu
cd "$(dirname "$0")/../../.."
work="$PWD/captures/local/throughborn"
bin="$PWD/build/throughborn"
mkdir -p "$bin" "$work/prints" "$work/samples"
mode="${1:-all}"
python="${PYTHON:-python3}"
cc="${CXX:-c++}"
if [ -z "${PYTHON:-}" ] && ! python3 -c "import numpy" >/dev/null 2>&1; then
    for exe in /Applications/Blender.app/Contents/Resources/*/python/bin/python3.*; do
        if [ -x "$exe" ]; then python="$exe"; fi
    done
fi
"$python" -c "import numpy"
case "$mode" in
    all)
        sh tools/capture.sh --seven 576 test
        for lens in wide tall escape; do sh tools/capture.sh --seven 1920 "$lens"; done
        sh tools/capture.sh --seven 1080 square
        ;;
    --edit|--audio|--print|--encode) ;;
    --check|--package) exec "$python" tools/reel/seven/export.py "$mode" ;;
    *) echo "Usage: $0 [--edit | --audio | --print | --encode | --check | --package]" >&2; exit 2 ;;
esac
if [ "$mode" != --encode ]; then
    "$cc" -std=c++17 -O3 -ffast-math -pthread tools/reel/seven/print.cpp \
        $(pkg-config --cflags --libs cairo freetype2 libpng) -o "$bin/print"
    "$bin/print" cues
fi
if [ "$mode" != --print ] && [ "$mode" != --encode ]; then
    "$cc" -std=c++17 -O3 -DDC_FULL_DISTRICTS -Isrc $(pkg-config --cflags sdl3 libenet opus freetype2) \
        tools/reel/seven/samples.cpp "${SIM_LIB:-build/capture/libsim.a}" \
        $(pkg-config --libs sdl3 libenet opus freetype2) -lz -o "$bin/samples"
    "$bin/samples" "${REEL_AUDIO:-build/capture/assets}/"
    for cut in long short escape square; do "$python" tools/reel/seven/channel_seven.py "$cut"; done
fi
if [ "$mode" != --audio ] && [ "$mode" != --encode ]; then
    for cut in wide vertical escape square short tall; do "$bin/print" "$cut"; done
fi
exec "$python" tools/reel/seven/export.py

#!/bin/sh
# Shoot, cut, score and verify The Throughborn. Run from any directory.
set -eu
cd "$(dirname "$0")/../../.."
work="$PWD/captures/local/seven"
bin="$PWD/build/seven"
mkdir -p "$bin" "$work/raw" "$work/frames" "$work/tmp" "$work/config" "$work/samples" captures/audio
export BLENDER_USER_CONFIG="$work/config"
export TMPDIR="$work/tmp"
blender="${BLENDER:-blender}"
python="${PYTHON:-python3}"
if [ -x /Applications/Blender.app/Contents/MacOS/Blender ]; then
    blender="${BLENDER:-/Applications/Blender.app/Contents/MacOS/Blender}"
    if [ -z "${PYTHON:-}" ]; then
        for exe in /Applications/Blender.app/Contents/Resources/*/python/bin/python3.*; do
            if [ -x "$exe" ]; then python="$exe"; fi
        done
    fi
fi
command -v "$blender" >/dev/null
"$python" -c 'import numpy'
cc="${CXX:-c++}"
mode="${1:-all}"
case "$mode" in
    all)
        sh tools/capture.sh --seven 1920 shoot
        sh tools/capture.sh --seven 1920 rush
        sh tools/capture.sh --reel 2240 675 676 1 "$work/raw" preview
        sh tools/capture.sh --tour --porter film
        sh tools/capture.sh --tour --moth film
        ;;
    --edit|--audio|--print|--encode) ;;
    *) echo "Usage: $0 [--edit | --audio | --print | --encode]" >&2; exit 2;;
esac
if [ "$mode" != --print ] && [ "$mode" != --encode ]; then
    "$cc" -std=c++17 -O3 -Isrc $(pkg-config --cflags sdl3 libenet opus freetype2) \
        tools/reel/seven/samples.cpp "${SIM_LIB:-build/capture/libsim.a}" \
        $(pkg-config --libs sdl3 libenet opus freetype2) -lz -o "$bin/samples"
    if [ -f build/assets/cast.dcv ]; then bank=build/assets; else bank=assets; fi
    "$bin/samples" "${REEL_AUDIO:-$bank}/"
    "$python" tools/reel/seven/channel_seven.py
fi
if [ "$mode" != --audio ] && [ "$mode" != --encode ]; then
    "$cc" -std=c++17 -O3 -ffast-math -pthread tools/reel/seven/print.cpp \
        $(pkg-config --cflags --libs cairo libpng) -o "$bin/print"
    "$bin/print" cards
    "$bin/print" print
fi
run_blender(){
    "$blender" -b --factory-startup --disable-autoexec -noaudio --python-exit-code 1 -P "$@"
}
export_cut(){
    name="$1"
    crf="$2"
    suffix="$3"
    shift 3
    run_blender tools/reel/encode.py -- 720 "$crf" --seven "$@"
    "$python" tools/reel/package.py "$work/mux$suffix.mp4" "$work/$name.mp4"
    run_blender tools/reel/verify.py -- "$work/$name.mp4" 720 --seven "$@"
}
export_cut Dead-Current-Throughborn 23 -small
export_cut Throughborn-720p 24 -small-720 --compact
export_cut Dead-Current-Throughborn-Master 16 ""
cp "$work/Dead-Current-Throughborn.mp4" captures/
cp "$work/score.wav" captures/audio/Channel-Seven.wav
cp "$work/frames/0686.png" captures/Throughborn-Title.png

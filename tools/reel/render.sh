#!/bin/sh
# Rebuild the short from the project root, using only local game assets.
set -eu
cd "$(dirname "$0")/../.."
work="$PWD/captures/local/showreel"
tools="$PWD/build/reel"
mkdir -p "$tools" "$work/raw" "$work/frames" "$work/tmp" "$work/config" captures/audio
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
"$python" -c 'import numpy'
command -v "$blender" >/dev/null
case "${1:-}" in
    ''|--packaged)
        sh tools/capture.sh "$@" --reel 2560 0 720 1 "$work/raw"
        ;;
    --from-raw|--encode) ;;
    *) echo "Usage: $0 [--packaged | --from-raw | --encode]" >&2; exit 2;;
esac

if [ "${1:-}" != --encode ]; then
    cc="${CXX:-c++}"
    "$cc" -std=c++17 -O3 -Isrc $(pkg-config --cflags sdl3 libenet opus freetype2) \
        tools/reel/location.cpp build/capture/libsim.a $(pkg-config --libs sdl3 libenet opus freetype2) \
        -lz -o "$tools/location"
    "$tools/location"
    "$python" tools/reel/score.py
    "$cc" -std=c++17 -O3 $(pkg-config --cflags libpng) tools/reel/finish.cpp \
        $(pkg-config --libs libpng) -pthread -o "$tools/finish"
    "$tools/finish"
fi

run_blender() {
    "$blender" -b --factory-startup --disable-autoexec -noaudio --python-exit-code 1 -P "$@"
}
publish() {
    crf="$1"
    suffix="$2"
    name="$3"
    run_blender tools/reel/encode.py -- 720 "$crf"
    "$python" tools/reel/package.py "$work/mux$suffix.mp4" "$work/$name.mp4"
    run_blender tools/reel/verify.py -- "$work/$name.mp4"
    cp "$work/$name.mp4" "captures/$name.mp4"
}
publish 16 "" Dead-Current-Showreel
publish 24 -small Dead-Current-Share
"${FFMPEG:-ffmpeg}" -nostdin -v error -xerror -y -i "$work/score.wav" \
    -c:a aac -b:a 224k -movflags +faststart captures/audio/The-Last-Broadcast.m4a
cwebp -quiet -q 93 -sharp_yuv "$work/frames/0686.png" -o captures/Dead-Current-Title.webp

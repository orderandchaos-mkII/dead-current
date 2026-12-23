#!/bin/sh
# The Throughborn recut, Lights Out, Blackout and the Hart spot.
set -eu
cd "$(dirname "$0")/../../.."
export PYTHONDONTWRITEBYTECODE=1
here=tools/reel/seven
reels=captures/local/throughborn/cameras
out=build/throughborn/dailies
mode="${1:-all}"
cc="${CXX:-c++}"
python="${PYTHON:-python3}"
if [ -z "${PYTHON:-}" ] && ! python3 -c "import numpy" >/dev/null 2>&1; then
    for exe in /Applications/Blender.app/Contents/Resources/*/python/bin/python3.*; do
        if [ -x "$exe" ]; then python="$exe"; fi
    done
fi
"$python" -c "import numpy"
case "$mode" in
    --check) exec "$python" "$here/verify_angles.py" all ;;
    --package)
        "$python" "$here/edit_pack.py" all
        exec "$python" "$here/verify_angles.py" packages ;;
    all|--resume|--edit|--audio|--scout) ;;
    *) echo "Usage: $0 [--scout | --resume | --edit | --audio | --package | --check]" >&2; exit 2 ;;
esac

bin="${CAPTURE_BINARY:-build/capture/dead-current-capture}"
assets="${CAPTURE_ASSETS:-build/capture/assets}"
blender="${BLENDER:-blender}"
if [ "$blender" = blender ] && ! command -v blender >/dev/null 2>&1; then
    blender=/Applications/Blender.app/Contents/MacOS/Blender
fi
mkdir -p "$reels/samples" "$out"
record_cameras() {
    "$python" "$here/record_angles.py" --binary "$bin" --assets "$assets" "$@"
}
build_project() {
    script=$1
    shift
    "$blender" -b --factory-startup -noaudio --python-exit-code 11 -P "$here/$script" -- "$@"
}

if [ "$mode" = all ] || [ "$mode" = --resume ] || [ "$mode" = --scout ]; then
    if [ -z "${CAPTURE_BINARY:-}" ]; then
        sh tools/capture.sh --seven 512 angle-test 2134759
    fi
    "$python" "$here/record_angles.py" --binary "$bin" --assets "$assets" --scout
    "$python" "$here/night_review.py" --stills "$out/scout/dusk" "$out/scout/night"
    if [ "$mode" = --scout ]; then exit 0; fi
    "$cc" -O3 -ffast-math -std=c++17 -pthread "$here/motion_titles.cpp" \
        $(pkg-config --cflags --libs cairo libpng) -o "$out/title"
    if [ "$mode" = --resume ]; then
        record_cameras --stream --resume
        record_cameras --stream --night --resume
    else
        record_cameras --stream
        record_cameras --stream --night
    fi
    record_cameras --titles "$out/title"
    record_cameras --titles "$out/title" --night
    record_cameras --inserts
    "$out/title" "$out/titleframes" 086 full "$out/inserts"
    "$python" "$here/multiview.py"
    "$python" "$here/multiview.py" --night
fi

if [ "$mode" != --edit ]; then
    "$cc" -std=c++17 -O3 -DDC_FULL_DISTRICTS -Isrc $(pkg-config --cflags sdl3 libenet opus freetype2) \
        "$here/samples.cpp" "${SIM_LIB:-build/capture/libsim.a}" \
        $(pkg-config --libs sdl3 libenet opus freetype2) -lz -o "$out/samples"
    "$out/samples" "$assets/" "$reels/samples"
    for cut in hart blackout lights; do "$python" "$here/channel_seven.py" "$cut"; done
    "$python" "$here/action_sound.py"
fi

for film in Relay-Hart Throughborn Blackout Lights-Out; do
    if [ "$mode" = --audio ]; then
        "$python" "$here/edit_angles.py" "$film" --audio
    else
        "$python" "$here/edit_angles.py" "$film"
    fi
done
"$python" "$here/edit_projects.py"
"$python" "$here/night_review.py" --cards --compare
"$python" "$here/camera_room.py"
build_project blender_edit.py "$reels/Edit/Throughborn.json" "$reels/Edit/Relay-Hart.json" \
    "$reels/Edit/Blackout.json" "$reels/Edit/Lights-Out.json"
build_project blender_cameras.py "$reels"
"$python" "$here/edit_pack.py" all
exec "$python" "$here/verify_angles.py" all

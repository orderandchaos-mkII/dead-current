#!/usr/bin/env bash
# Use temporary outputs so a failed encode leaves the previous cut playable.
set -euo pipefail
cd "$(dirname "$0")/../../.."
R=tools/reel/crossfire
W=captures/local/crossfire
FF="${FFMPEG:-ffmpeg}"
film="$W/Dead-Current-Crossfire"
meta=(-map_metadata -1 -metadata 'title=Dead Current — Crossfire'
      -metadata 'artist=Dead Current' -metadata 'genre=Extraction horror'
      -metadata 'comment=Kestrel. Native engine captures with staged encounters, Field Atlas and 3D Armoury. Original score — Afterimage.'
      -colorspace bt709 -color_primaries bt709 -color_trc bt709 -movflags +faststart)
mode=${1:-all}
if [[ $mode == master || $mode == all ]]; then
    ${CXX:-c++} -std=c++17 -pthread -O3 -ffast-math -Wall -Wextra "$R/print.cpp" \
        $(pkg-config --cflags --libs cairo libpng freetype2) -o build/print-crossfire
    build/print-crossfire | "$FF" -v error -stats -y \
        -f rawvideo -pixel_format rgb24 -video_size 1920x1080 -framerate 30 -i pipe:0 \
        -i "$W/Crossfire.wav" -map 0:v:0 -map 1:a:0 \
        -vf 'scale=1920:1080:in_range=full:out_range=tv:out_color_matrix=bt709,format=yuv420p,setsar=1' \
        -c:v libx264 -preset medium -crf 16 -threads 9 -g 60 -pix_fmt yuv420p \
        -c:a aac -b:a 288k "${meta[@]}" "$film.wip.mp4"
    mv "$film.wip.mp4" "$film.mp4"
    cp "$R/Crossfire.vtt" "$film.vtt"
    build/print-crossfire --cover
    "$FF" -v error -y -i "$film.png" -q:v 2 -frames:v 1 -update 1 "$film.jpg"
fi
if [[ $mode == share || $mode == all ]]; then
    # Two passes reserve bits for fast cuts, the aperture and the noisy streets.
    # Encode straight from the master picture and lossless stereo mix.
    opts=(-vf 'scale=1280:720:flags=lanczos,hqdn3d=1.45:1.05:1.6:1.2,format=yuv420p,setsar=1'
          -c:v libx264 -preset medium -threads 9 -g 60 -pix_fmt yuv420p
          -b:v 4040k -maxrate 8M -bufsize 12M -passlogfile "$W/share-pass")
    "$FF" -v error -stats -y -i "$film.mp4" -map 0:v:0 "${opts[@]}" -pass 1 -an -f null -
    "$FF" -v error -stats -y -i "$film.mp4" -i "$W/Crossfire.wav" \
        -map 0:v:0 -map 1:a:0 "${opts[@]}" -pass 2 \
        -c:a aac -b:a 192k "${meta[@]}" "$film-Share.wip.mp4"
    mv "$film-Share.wip.mp4" "$film-Share.mp4"
    cp "$R/Crossfire.vtt" "$film-Share.vtt"
fi
case "$mode" in
    all|master|share) ;;
    *) echo 'Usage: encode.sh [master|share|all]' >&2; exit 2 ;;
esac

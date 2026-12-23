#!/usr/bin/env bash
# Render unvoiced picture to a temporary, mux-ready track. From the project root.
set -euo pipefail
cd "$(dirname "$0")/../../.."
R=tools/reel/first-light
W=build/first-light
: "${FFMPEG:=ffmpeg}"
mode=${1:-opening}
case "$mode" in
  opening) view=lettered ;;
  master) view=lettered ;;
  rip) view=clean ;;
  boards|origin) view=board ;;
  *) echo 'Use boards, origin, opening, master or rip' >&2; exit 1 ;;
esac
: "${WIDTH:=1920}"
list=$mode
if [[ $mode == opening ]]; then
    : "${QUALITY:=19.5}"
    peak=12500k
else
    : "${QUALITY:=16}"
    peak=22500k
    if [[ $mode == master ]]; then list=opening; fi
fi
: "${PRESET:=slow}"
colour="scale=in_range=pc:out_range=tv:out_color_matrix=bt709:flags=lanczos+accurate_rnd+full_chroma_int,format=yuv420p,setsar=1,setparams=range=limited:color_primaries=bt709:color_trc=bt709:colorspace=bt709"
"$W/print" "$WIDTH" "$view" "$R/$list.cut" | \
    "$FFMPEG" -nostdin -v error -y -filter_threads 2 -f rawvideo -pixel_format bgra -s:v "${WIDTH}x$((WIDTH*9/16))" -framerate 24 -i pipe:0 \
    -vf "$colour" -c:v libx264 -threads:v 6 -crf "$QUALITY" -preset "$PRESET" -profile:v high -level:v 4.1 \
    -g 48 -maxrate "$peak" -bufsize 31M -colorspace bt709 -color_trc bt709 -color_primaries bt709 -color_range tv \
    -x264-params colorprim=bt709:transfer=bt709:colormatrix=bt709 "$W/$mode-$WIDTH.mp4"

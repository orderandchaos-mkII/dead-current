#!/bin/bash
# Run from the repo root. Neither the rushes nor the mastering copy belong on the site.
set -euo pipefail
cd "$(dirname "$0")/../../.."
W=build/dead-air
R=tools/reel/dead-air
if [[ -z ${FFMPEG:-} ]] && ! command -v ffmpeg >/dev/null; then
  for exe in build/turntable-tools/imageio_ffmpeg/binaries/ffmpeg-*; do
    if [[ -x $exe ]]; then FFMPEG=$PWD/$exe; break; fi
  done
fi
if [[ -z ${PYTHON:-} ]] && ! python3 -c 'import numpy' 2>/dev/null; then
  for exe in /Applications/Blender.app/Contents/Resources/*/python/bin/python3.*; do
    if [[ -x $exe ]]; then PYTHON=$exe; break; fi
  done
fi
export FFMPEG=${FFMPEG:-ffmpeg} PYTHON=${PYTHON:-python3}
"$PYTHON" -c 'import numpy'
"$FFMPEG" -version >/dev/null
mode=${1:-film}
title='Dead Current'
base=Dead-Current-Promo
root=captures/local/dead-air
mkdir -p "$root" "$W"
"$PYTHON" "$R/edit.py"
size=1920x1080
printer=("$W/print-film")
mix=$W/mix.wav
rate=30
case "$mode" in
  all)
    bash "$R/rig.sh" build
    bash "$R/rig.sh" shoot 1920 1 plan.txt
    bash "$R/rig.sh" shoot 1080p 1 portrait.txt
    for cut in film spot vertical; do bash "$R/finish.sh" "$cut"; done
    exit 0 ;;
  draft)
    "$PYTHON" "$R/sound.py" --draft > "$W/mix.log"
    size=960x540
    printer+=(--draft --width 960) ;;
  film)
    "$PYTHON" "$R/sound.py" --stems > "$W/mix.log"
    "$W/print-film" --cover --stills captures ;;
  vertical)
    base=Dead-Current-Promo-Vertical
    size=1080x1920
    mix="$W/portrait.wav"
    printer+=(--portrait)
    quality=(-crf 16 -maxrate 21M -bufsize 30M)
    "$PYTHON" "$R/sound.py" --portrait > "$W/short-mix.log"
    "$W/print-film" --cover --portrait --stills captures ;;
  spot)
    base=Dead-Current-Promo-30
    mix="$W/spot.wav"
    printer+=(--spot)
    quality=(-crf 19 -maxrate 6100k -bufsize 8M)
    "$PYTHON" "$R/sound.py" --spot > "$W/spot-mix.log" ;;
  *) echo 'Use all, draft, film, spot or vertical' >&2; exit 1 ;;
esac

raw=(-nostdin -v warning -stats -y -filter_threads 2 -filter_complex_threads 2
     -f rawvideo -pixel_format bgra -s:v "$size" -framerate "$rate"
     -i pipe:0 -i "$mix" -i "captures/$base.vtt")
video=(-c:v libx264 -threads:v 4 -pix_fmt yuv420p -profile:v high -level:v 4.1 -g 60
       -color_range tv -colorspace bt709 -color_primaries bt709 -color_trc bt709
       -x264-params colorprim=bt709:transfer=bt709:colormatrix=bt709)
other=(-map 1:a -map 2:s -c:a aac -ar 48000 -ac 2 -c:s mov_text -disposition:s:0 0
       -metadata:s:s:0 language=eng -metadata:s:s:0 handler_name="English CC"
       -metadata:s:a:0 language=eng -metadata title="$title" -movflags +faststart+write_colr)
colour="scale=in_range=pc:out_range=tv:out_color_matrix=bt709:flags=lanczos+accurate_rnd+full_chroma_int,format=yuv420p,setsar=1,setparams=range=limited:color_primaries=bt709:color_trc=bt709:colorspace=bt709"
if [[ $mode == draft ]]; then
  "${printer[@]}" | "$FFMPEG" "${raw[@]}" -map 0:v -vf "$colour" "${video[@]}" -crf 19 -preset veryfast \
    "${other[@]}" -b:a 192k "$W/draft.mp4"
elif [[ $mode == vertical || $mode == spot ]]; then
  "${printer[@]}" | "$FFMPEG" "${raw[@]}" -map 0:v -vf "$colour" "${video[@]}" \
    "${quality[@]}" -preset slow "${other[@]}" -b:a 320k "captures/$base.mp4"
  "$PYTHON" "$R/check.py" --finish "captures/$base.mp4"
else
  "${printer[@]}" | "$FFMPEG" "${raw[@]}" \
    -filter_complex "[0:v]$colour,split=2[master][share]" \
    -map '[master]' "${video[@]}" -preset slow -crf 14 -maxrate 50M -bufsize 56M \
      "${other[@]}" -b:a 320k "$root/$base-Master.mp4" \
    -map '[share]' "${video[@]}" -preset slow -crf 18 -maxrate 15500k -bufsize 23M \
      "${other[@]}" -b:a 320k "captures/$base.mp4"
  "$PYTHON" "$R/check.py" --finish "captures/$base.mp4" "$root/$base-Master.mp4"
fi

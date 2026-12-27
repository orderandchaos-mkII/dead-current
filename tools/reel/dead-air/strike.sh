#!/usr/bin/env bash
# A night and a daylight impact, recorded without narration, player profiles or a server.
set -euo pipefail
cd "$(dirname "$0")/../../.."
R=tools/reel/dead-air
W=build/dead-air
mkdir -p "$W" captures
if [[ ${1:-all} != mix ]]; then
  bash "$R/rig.sh" build
  cmp -s assets/scene.frag "$W/assets/scene.frag" || cp assets/scene.frag "$W/assets/scene.frag"
  printf 'fall-rain street 0 204 2\nfall-side street 0 276 2\n' > "$W/strike.plan"
  bash "$R/rig.sh" shoot 1920 1 strike.plan
fi
n="$W/rush/fall-rain"
d="$W/rush/fall-side"
for shot in "$n" "$d"; do grep '179 Hollow' "$shot/events.txt"; done
cat "$n/audio.f32" "$d/audio.f32" > "$W/strike.f32"
test "$(wc -c < "$W/strike.f32")" -eq 3072000
stem=captures/Dead-Current-Particle-Strike
"${FFMPEG:-ffmpeg}" -hide_banner -loglevel error -y \
  -framerate 30 -pattern_type glob -i "$n/street-*.jpg" \
  -framerate 30 -pattern_type glob -i "$d/street-*.jpg" \
  -f f32le -ar 48000 -ac 2 -i "$W/strike.f32" \
  -filter_complex '[0:v]trim=end_frame=102,setpts=PTS-STARTPTS[n];[1:v]trim=end_frame=138,setpts=PTS-STARTPTS[d];[n][d]concat=n=2:v=1:a=0,scale=in_range=full:out_range=tv:out_color_matrix=bt709,format=yuv420p,setparams=range=limited:color_primaries=bt709:color_trc=bt709:colorspace=bt709[v]' \
  -map '[v]' -map 2:a -metadata title="Dead Current · Particle strike" \
  -c:v libx264 -crf 18 -maxrate 16M -bufsize 19M -preset slow -r 30 -color_primaries bt709 -color_trc bt709 -colorspace bt709 \
  -af "volume=8.5dB,afade=t=in:d=0.08,afade=t=out:st=7.94:d=0.06" -c:a aac -b:a 192k -movflags +faststart+write_colr -metadata:s:a:0 language=zxx "$stem.mp4"
cp "$d/street-0120.jpg" "$stem.jpg"

#!/usr/bin/env bash
# Publish only the finished media to the relocatable Pages tree.
set -euo pipefail
cd "$(dirname "$0")/../../.."
W=build/world-studio-reel
O=captures/local/world-studio
D=docs/world-builder
mkdir -p "$D"
if [[ -z "${FFMPEG:-}" ]] && ! command -v ffmpeg >/dev/null; then
  for exe in build/turntable-tools/imageio_ffmpeg/binaries/ffmpeg-*; do
    if [[ -x "$exe" ]]; then FFMPEG="$exe"; break; fi
  done
fi
encode() {
  "${FFMPEG:-ffmpeg}" -nostdin -hide_banner -loglevel error -y "$@"
}
movie() {
  local cut=$1 size=$2 name=$3 src=$4
  encode -i "$W/$cut.mp4" -i "$W/$cut.wav" -map 0:v:0 -map 1:a:0 -map_metadata -1 \
    -vf "scale=$size:flags=lanczos:in_color_matrix=bt709:out_color_matrix=bt709,setsar=1" \
    -c:v libx264 -threads 6 -preset slow -profile:v high -level:v 4.0 -crf 19 -g 48 \
    -maxrate 5500k -bufsize 8000k -pix_fmt yuv420p -colorspace bt709 -color_primaries bt709 \
    -color_trc bt709 -c:a aac -ar 48000 -ac 2 -b:a 192k -movflags +faststart "$W/$name.mp4"
  cp "$W/$name.mp4" "$D/$name.mp4"
  encode -i "$O/$src.png" -vf "scale=$size:flags=lanczos" -frames:v 1 \
    -c:v libwebp -quality 92 "$D/$name.webp"
}
frame() {
  encode -f rawvideo -pixel_format rgba -video_size 1920x1080 -i "$W/web/$1.rgba" \
    -vf "${3:-scale=1440:810:flags=lanczos}" -frames:v 1 -c:v libwebp -quality 89 "$D/$2.webp"
}
if [[ ${1:-} != --stills ]]; then
  movie wide 1280:720 world-studio Dead-Current-World-Studio
  movie tall 720:1280 world-studio-short Dead-Current-World-Studio-Vertical
fi
cp "$O/Captions/Dead-Current-World-Studio.vtt" "$D/world-studio.vtt"
cp "$O/Captions/Dead-Current-World-Studio-Vertical.vtt" "$D/world-studio-short.vtt"
encode -i "$O/Dead-Current-World-Studio.png" -vf 'scale=1200:-2:flags=lanczos,crop=1200:630' \
  -frames:v 1 -q:v 2 -update 1 "$D/canal.jpg"
frame 0001 roads
frame 0002 buildings
frame 0003 roof
frame 0004 benches
frame 0005 day
frame 0006 night
frame 0007 plan 'crop=1176:906:346:90,scale=882:-2:flags=lanczos'

# Preserve normal .vtt URLs on Pages and provide an offline fallback for
# browsers treating local files as separate origins.
node <<'SUBTITLES'
const fs=require('node:fs');
const folder='docs/world-builder/';
const file=folder+'index.html';
const names=['world-studio','world-studio-short'];
const fallback=names.map(name=>{
  const text=fs.readFileSync(folder+name+'.vtt','utf8');
  if(/<\/script/i.test(text))throw Error('Unusable caption');
  return '<script type="text/vtt" id="cc-'+name+'">'+text+'</script>';
}).join('\n  ');
const source=fs.readFileSync(file,'utf8');
const marker=/<!-- Offline captions -->[^]*?<!-- \/Offline captions -->/;
if(!marker.test(source))throw Error('No caption block in '+file);
fs.writeFileSync(file,source.replace(marker,()=>'<!-- Offline captions -->\n  '+fallback+'\n  <!-- /Offline captions -->'));
SUBTITLES

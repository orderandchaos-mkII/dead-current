#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../../.."
R=tools/reel/first-light
W=build/first-light
: "${FFMPEG:=ffmpeg}" "${PYTHON:=python3}"
mkdir -p captures/local/first-light
for mode in "$@"; do
    sub=Dead-Current-First-Light
    audio=opening
    title="Dead Current | First Light"
    case "$mode" in
        boards) sub=Dead-Current-First-Light-Storyboard; out=captures/$sub.mp4; audio=boards; title="Dead Current | First Light | Storyboard" ;;
        origin) sub=Dead-Current-The-Rip-Storyboard; out=captures/$sub.mp4; audio=origin; title="Dead Current | The Rip | Storyboard" ;;
        opening) out=captures/$sub.mp4 ;;
        rip) sub=Dead-Current-The-Rip; out=captures/$sub.mp4; audio=rip; title="Dead Current | The Rip" ;;
        master) out=captures/local/first-light/$sub-Master.mp4 ;;
        *) echo "Choose boards, origin, opening, rip or master" >&2; exit 1 ;;
    esac
    "$FFMPEG" -v error -nostdin -y -i "$W/$mode-1920.mp4" -i "$W/$audio-premix.wav" -i "captures/$sub.vtt" \
        -map 0:v:0 -map 1:a:0 -map 2:s:0 -c:v copy -af volume=-0.8dB -c:a aac -b:a 320k -ar 48000 -ac 2 \
        -c:s mov_text -metadata:s:s:0 language=eng -metadata:s:s:0 handler_name="English CC" \
        -metadata:s:a:0 language=zxx -disposition:s:0 0 -metadata title="$title" -movflags +faststart+write_colr "$out"
    "$PYTHON" "$R/check.py" --finish "$out"
done

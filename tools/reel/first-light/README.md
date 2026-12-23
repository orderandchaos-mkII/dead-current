# First Light · Production notes

[Story and pages](../../../design/first-light/README.md) · [Art and prompts](../../../art/first-light/ART.md) · [General promo](../dead-air/README.md)

| Review copy | Source | Captions |
| --- | --- | --- |
| [Opening storyboard · 108 s](../../../captures/Dead-Current-First-Light-Storyboard.mp4) | [boards.cut](boards.cut) | [Sound captions](../../../captures/Dead-Current-First-Light-Storyboard.vtt) |
| [The Rip · 30 s](../../../captures/Dead-Current-The-Rip-Storyboard.mp4) | [origin.cut](origin.cut) | [Sound captions](../../../captures/Dead-Current-The-Rip-Storyboard.vtt) |
| [Particle strike · 8 s](../../../captures/Dead-Current-Particle-Strike.mp4) | [strike.inc](strike.inc) | Game sound only |

## Manga boards

The full cut has 31 drawings and a title card. The opening stays with the characters until they can reconstruct the collapse. The shorter cut follows the physicist. Each row of a cut gives a plate, its first local frame and the number of frames to hold at 24 fps. [boards.inc](boards.inc) adds the same lettering as the print edition. The experiment uses a separate beam pass over the original spacecraft plate. [music.py](music.py) synthesises the score and effects without any voice recordings.

From the project root, use a C++17 compiler with pkg-config, Cairo, FreeType and libjpeg-turbo. Set `PYTHON` to Python 3 with NumPy and ReportLab and `FFMPEG` to FFmpeg with libx264, AAC, mov_text and ebur128. Use Poppler for print proofs.

```sh
export PYTHON=${PYTHON:-python3}
export FFMPEG=${FFMPEG:-ffmpeg}
unit=tools/reel/first-light
bash "$unit/compile.sh"
for cut in boards origin
do
    PRESET=medium QUALITY=16 bash "$unit/expose.sh" "$cut"
    "$PYTHON" "$unit/music.py" "$cut"
done
bash "$unit/finish.sh" boards origin
"$PYTHON" "$unit/pages.py"
pdftoppm -scale-to 1320 -png output/pdf/Dead-Current-First-Light-Storyboard.pdf tmp/pdfs/first-light/p
for page in 1 2 3 4 5 6 7 8 9
do
    cp "tmp/pdfs/first-light/p-$page.png" "design/first-light/pages/0$page.png"
done
```

The film checker verifies duration, H.264 picture, stereo AAC, each shot change, sound captions, loudness, peaks and the match to the original mix. The picture and sound intermediates live in `build/first-light`. The older `opening`, `rip` and `master` targets reproduce the early procedural studies. Use `boards` and `origin` for the current story.

## Particle strike

Run `bash tools/reel/first-light/strike.sh` on the capture Mac with the [native camera dependencies](../dead-air/README.md#rebuild-on-the-capture-mac) and FFmpeg. It stages two isolated Meridian Ward encounters at 60 simulation ticks per second, recording every other tick. The host selects the landing point and form. The camera moves closer for the shot. The other characters are cleared for the take. No player save is loaded. The two takes run at normal speed, with no narration or score.

The camera reuses frames under `build/dead-air/rush/fall-rain` and `build/dead-air/rush/fall-side` when resuming. Move these two directories aside before changing the renderer or shot. Run `bash tools/reel/first-light/strike.sh mix` to encode again from existing frames.

The [particle tests](../../../tests/particles.cpp) cover location choice, safety checks at arrival, nest independence, all four forms, late joins and reordered network updates. Run `ctest --test-dir build -R '^(particles|replication|link|return-field|pressure|garrison|street-contact)$' --output-on-failure` with a test-enabled native build.

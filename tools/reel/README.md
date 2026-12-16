# Dead Current · The Last Broadcast

[Watch the 30-second cut](../../captures/Dead-Current-Share.mp4) · [Score](../../captures/audio/The-Last-Broadcast.wav)

The 1080p mastering copy is produced locally at `captures/Dead-Current-Showreel.mp4`. The repository carries the smaller share cut.

The film runs for 720 frames at 24 fps. Every frame corresponds to 2,000 stereo samples. At 96 bpm, one beat lasts 15 frames. The last 15 frames of the chase are black and quiet. The title enters at frame 630, or 26.25 seconds.

## Rebuild

Run `sh tools/reel/render.sh` from the project root. Add `--packaged` to use the macOS app’s bundled visuals. The published cut used the packaged assets. The script writes both MP4s, the title still and the music WAV to `captures/`. It uses about 12 GB of scratch space under `captures/local/showreel/`.

The process uses the same compiler, CMake targets and ANGLE runtime as [the native capture tool](../capture.sh), plus libpng, Python with NumPy and Blender 5.3 with H.264 and AAC support. It looks for Blender on macOS and uses its bundled Python. Set `BLENDER` and `PYTHON` to select the executables elsewhere. All work is local.

| To change | Edit | Restart with |
|---|---|---|
| Camera blocking, cast, timing or encounters | [camera.hpp](camera.hpp) | `sh tools/reel/render.sh` |
| Stereo game cues, score or mix | [location.cpp](location.cpp) and [score.py](score.py) | `sh tools/reel/render.sh --from-raw` |
| Title, grade or fades | [lettering.hpp](lettering.hpp) and [finish.cpp](finish.cpp) | `sh tools/reel/render.sh --from-raw` |
| Encoding and playback checks | [encode.py](encode.py), [package.py](package.py) and [verify.py](verify.py) | `sh tools/reel/render.sh --encode` |

The restart options reuse intermediate files from a previous render. To preview individual angles, use the command below. It saves a PNG every 12 frames and both endpoints of each shot.

```sh
sh tools/capture.sh --reel 960 0 720 12 "$PWD/captures/local/showreel/preview" preview
```

The full shoot renders 2560 × 1152 images, downsamples to a 1920 × 864 picture and adds equal letterbox bars for 1080p. Blender assembles the sequence and stereo mix. Packaging places the MP4 index first and marks the exact number of samples in the final AAC packet. A fresh Blender process decodes both tracks and exports selected frames and a stereo listening copy to `captures/local/showreel/` for review.

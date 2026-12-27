# Dead Current · Cast studies

[View the cast sheet](../../../captures/Cast-Studies.webp) · [Model workflow](../../../MODELS.md) · [Field encounters](../../../THROUGHBORN.md)

The native capture target draws 15 Horrors, three Flood Authority uniforms and five playable raiders. Each silent movie shows a frozen pose turning once on the left. The right side cycles through the character’s movements and attacks. The four sets use pale pink, teal, electric blue and acid green with a horizon and contact shadows.

The [stage](stage.hpp) uses the game's orthographic archive view, materials, procedural construction, skinning and ink treatment. A light mask on the floor and the captions belong to the studio. The [cue sheet](poses.hpp) sets pose controls and holds the actors in place horizontally. Vertical motion, such as a leap, is preserved. Human studies begin with the four unarmed fitted clips, then show live procedural poses with equipment. Encounter triggers, victim animations, injuries to other characters, raid fog and world effects are outside the studies. For combat with sound, see [The Throughborn](../../../captures/Dead-Current-Throughborn.mp4).

## Scored films

[Preview the four cards](../../../captures/Cast-Films.webp). The three cuts use the full native turns. The four related Hollow forms are separated by other encounters, with Night Operator first and the Choir last. The Authority and Raider cuts each have their own chapter numbering. All three open on an animated cover and end on the Dead Current wordmark over the Kestrel skyline.

| MP4 | Duration | Music | Chapters including titles |
| --- | ---: | --- | ---: |
| The-Horrors | 4:42 | The Return Wire | 17 |
| Flood-Authority | 1:24 | The Blue Line | 5 |
| The-Raiders | 2:12 | Last Ferry | 7 |

After the full cast has been recorded, run the following from the project root. Use a Python with NumPy, a C++17 compiler, pkg-config, Cairo, libpng and FFmpeg with libx264, AAC, drawtext and ebur128. Set `FFMPEG` to the executable path if needed.

```sh
python3 tools/reel/turntables/promos.py
python3 tools/reel/turntables/promos.py --only check
```

The [film script](promos.py) writes stereo 1080p masters, separate music WAVs, chapter manifests, stills and smaller 720p copies under `captures/local/turntables/promos/`. Use `--only video`, `--only score`, `--only mux` or `--only share` to rebuild a stage. Supply `authority`, `raiders` or `horrors` to select one film. Each film verifies all picture samples, decodes its audio, and checks every chapter time. The 720p copies keep the complete audio track. When a WAV has been archived as an M4A, the mux stage copies its AAC stream directly. A fresh WAV takes priority on the next rebuild.

The [titles](slates.cpp) print the game's own portraits with the lettering from [The Throughborn](../seven/README.md). The [score](score.py) synthesises all instruments at 48 kHz. At 80 BPM each bar lasts three seconds. The three scores share a short opening and closing motif. Listen for the plate on the snare, the answering notes in the Raiders' lead, and the pitch splitting just before a Horror strikes. The timing of the last effect comes from each character's motion sheet.

## Render a selection

Run these commands from the repository root. Use the [native build dependencies](../../../README.md) and Blender 5.3 with its video encoder. The capture target needs ANGLE’s EGL, GLESv2 and SwiftShader libraries. On macOS the [capture script](../../capture.sh) detects the Playwright headless shell. On other installations, set `ANGLE_DIR` to the directory containing those libraries and `vk_swiftshader_icd.json`. Blender is used only for encoding and playback checks.

```sh
sh tools/capture.sh --turntable 640 list
python3 tools/reel/turntables/make.py --build build/capture --list
python3 tools/reel/turntables/make.py --build build/capture kiln moth
python3 tools/reel/turntables/make.py --build build/capture --group militia
```

If the capture target is already configured in `build/show`, omit `--build`. Set `BLENDER` or pass `--blender /path/to/blender` when the executable is elsewhere. The default width is 1920. Use multiples of 32 from 640 through 2560. Give lower resolution runs a separate directory, for example `--out captures/local/turntables/drafts --width 960`.

## Record and check the complete set

```sh
python3 tools/reel/turntables/make.py --build build/capture --jobs 2
python3 tools/reel/turntables/gallery.py --require-all
```

Each Horror has 540 frames. Each human has 720. At 30 fps the 23 studies run for 7 minutes 42 seconds. At 1080p, leave 5 GB of temporary space per worker plus space for the finished movies. One worker is the default. An interrupted batch can resume with `--skip-existing`. That option trusts existing movies and cue sheets. Omit it for changed models or timings. Use `--keep-frames` to retain the original TGA files. To retry just the encode and check, pass `--from-frames path/to/numbered-frames kiln` and the original width.

[The encoder](encode.py) decodes the H.264 output and compares sampled RGB values with the native frames at each action boundary, mid-action, every quarter turn and both sides of the loop. A failed check leaves the raw frames on disk. The [viewer builder](gallery.py) reads animation labels and frame offsets directly from the capture. `--require-all` rejects incomplete sets.

Open `captures/local/turntables/final/index.html` on disk. Copy the entire folder, including `notes`, to review elsewhere. It needs no web server. Select an action and choose **Loop action**, or choose **Play all** for the full cast.

| Control | Action |
|---|---|
| Space | Play or pause |
| Comma and period | Step one frame back or forward |
| Left and right arrows | Change character |
| F | Toggle full screen |
| Speed | Quarter, half, normal or 1.5× |

For a single file, the following optional command uses FFmpeg to join a complete set of equal-sized previews without re-encoding.

```sh
cd captures/local/turntables/final
awk -F '\t' '{ print "file " $1 ".mp4" }' notes/roster.tsv > cast.txt
ffmpeg -f concat -i cast.txt -map 0:v -c copy -movflags +faststart ../Dead-Current-Cast.mp4
```

To regenerate [the cast sheet](sheet.cjs) from a complete 1080p set, install the [site test dependencies](../../../SITE.md) and run `node tools/reel/turntables/sheet.cjs` from the repository root. Set `CHROME=1` to use a local Chrome installation.

Working video, stills and timing data remain under `captures/local/` outside the build, repository history and public download.

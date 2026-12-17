# Dead Current · The Throughborn

[Watch the promo](../../../captures/Dead-Current-Throughborn.mp4) · [Captions](../../../captures/Dead-Current-Throughborn.vtt) · [Hear Channel Seven](../../../captures/audio/Channel-Seven.wav) · [End title](../../../captures/Throughborn-Title.png)

Seven introductions in 30 seconds. At 24 fps and 144 BPM a beat is ten frames. Each Horror gets two bars, starting with a moving portrait. The freeze lands on beat three. [The cut list](cut.hpp) uses zero-based frames.

| Horror | Roll | First frame | Title frame |
| --- | --- | --- | --- |
| Lost Property Man | 3 | 40 | 60 |
| Relay Hart | 2 | 120 | 140 |
| The Listener | 1 | 200 | 220 |
| Night Bell | 4 | 280 | 300 |
| The Negative | 7 | 360 | 380 |
| The Choir | 9 | 440 | 460 |
| Transformer Moth | 5 | 520 | 540 |

The opening rupture and the end of the dive come from the native 30 fps animation studies. [The other cameras](portraits.hpp) run at 24 fps. [The Choir](choir.inc) needs its own camera because the victim's view is controlled by the grab. Frame 500 is first contact, 507 cuts into the captive's view, and 631 returns to the throw. The name card uses a second exposure of the same pose with room for the outer masks.

[Channel Seven](channel_seven.py) leaves the lead out of the second half of the Choir's phrase. The wails and sobs come from the game's synthesised effects bank. [The sampler](samples.cpp) selects two curses and three screams from the player cast. The local expanded cast supplies these takes. A missing take is logged and omitted. No open raid audio is mixed in.

## Render

Run `sh tools/reel/seven/render.sh` from the repository root. Allow disk space for about 8 GB of working files in addition to the two animation studies. The script uses the [native capture dependencies](../../capture.sh), C++17, pkg-config, Cairo, libpng, Python with NumPy and Blender 5.3 with H.264 and AAC support. On macOS it looks in Applications for Blender and its Python. Set `BLENDER` and `PYTHON` to override them. Set `REEL_AUDIO` to a directory of game audio assets to use a particular cast.

| Restart option | Rebuilds |
| --- | --- |
| `--edit` | Score, mix, cards, frames and exports using existing camera rolls |
| `--print` | Cards, frames and exports using existing camera rolls and mix |
| `--audio` | Score, mix and exports using existing finished frames |
| `--encode` | Exports and playback checks using finished frames and mix |

For a single retake, replace the roll number in the last two capture commands. The test runs the encounters without writing picture frames. Use `sh tools/capture.sh --seven 736 keys 9` for a quick look at the Choir. Test frames go to `captures/local/seven/preview/` so they cannot overwrite the full-resolution takes.

```sh
sh tools/capture.sh --seven 576 test
sh tools/capture.sh --seven 1920 shoot 9
sh tools/capture.sh --seven 1920 rush 9
sh tools/reel/seven/render.sh --print
```

[Letter shapes](display.hpp) and [poster compositions](poster.hpp) are drawn locally. The [finishing pass](print.cpp) uses the held creature's own silhouette to separate it from the location. After a full print, `captures/local/seven/Throughborn-Cards.png` shows the graded cards and end title at their actual crop.

The 1080p share copy, title still and music-only WAV go to `captures/`. The high-bitrate master, 720p copy, stereo mix and individual proofs stay in `captures/local/seven/`. Each export is reopened in Blender, which checks the frame count and correlates both audio channels against the mix every second.

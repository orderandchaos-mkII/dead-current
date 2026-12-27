# Dead Current · Dead air

[![Dead Current, first-person extraction horror](../../../captures/Dead-Current-Promo.webp)](../../../captures/Dead-Current-Promo.mp4)

Lamplighter has twenty minutes to recover a recording for Mara and extract from the floodplain.

| Watch | Picture | English sound captions | Cover |
| --- | --- | --- | --- |
| [Main trailer](../../../captures/Dead-Current-Promo.mp4) · 46 s | 1920 × 1080 | [WebVTT](../../../captures/Dead-Current-Promo.vtt) | [Landscape](../../../captures/Dead-Current-Promo.webp) |
| [Gameplay cut](../../../captures/Dead-Current-Promo-30.mp4) · 30 s | 1920 × 1080 | [WebVTT](../../../captures/Dead-Current-Promo-30.vtt) | [Landscape](../../../captures/Dead-Current-Promo.webp) |
| [Vertical teaser](../../../captures/Dead-Current-Promo-Vertical.mp4) · 15 s | 1080 × 1920 | [WebVTT](../../../captures/Dead-Current-Promo-Vertical.vtt) | [Portrait](../../../captures/Dead-Current-Promo-Vertical.webp) |

All three edits have **music and effects only**. Each MP4 carries a selectable English caption track. Use the matching WebVTT when a player takes captions separately. The end card directs viewers to the [solo demo](https://orderandchaos-mkii.github.io/dead-current/play/).

The [higher-bitrate master](../../../captures/local/dead-air/Dead-Current-Promo-Master.mp4) and two 48 kHz stereo tracks live in `captures/local/dead-air/` on the render machine. Start [On the Line](../../../captures/local/dead-air/On-the-Line.m4a) and [Game and effects](../../../captures/local/dead-air/Game-and-Effects.m4a) at frame zero, each at 0 dB, to reconstruct the main mix. Mute the movie audio when using these tracks.

## The edit

| Time | Main trailer |
| --- | --- |
| 0:00 | A phone rings. The four-note theme passes from the receiver to the tape deck at Meridian Exchange. |
| 0:05 | Mara’s contract appears over the street. Lamplighter assembles the Lumen. |
| 0:13 | The crane in Switchyard introduces the raid clock. At the Exchange, Lamplighter opens the shutters and takes the recording. |
| 0:21 | A firefight at the Saw Mill leads into the Hart’s charge, Night Bell and the Choir. |
| 0:36 | The Dust Lane portal charges. Lamplighter jumps through as the clock runs down. |
| 0:41 | The four notes return over the eclipse and the play address. |

The cameras record staged encounters in the native Ultra renderer. The main cut interleaves three districts and includes the player’s first-person view and HUD. A single simulated contract covers the pickup, portal crossing and delivery. The recorder checks that the recording reaches the backpack and Mara pays 140 CR. It uses a new game for each setup and never opens a player save.

The short edits go straight to Lamplighter and the first shot. The portrait version uses its own camera positions and lettering. The rotating workbench model is composited from the same transparent render in both formats. The two cover images use the [campaign artwork](../../../art/campaign/floodline.png).

## Rebuild on the capture Mac

From the repository root, run `bash tools/reel/dead-air/finish.sh all`. This builds the camera, records both frame sizes, mixes the audio, prints the titles, exports the movies and checks each one. It writes temporary frames under `build/dead-air/`. Allow about 3 GB of free space for a fresh run with the native dependencies installed.

The capture uses the [native build dependencies](../../../README.md), Node, Cargo, CMake, pkg-config, Cairo, FreeType, libpng, libjpeg-turbo and Playwright’s ANGLE libraries with SwiftShader. The edit needs Python 3 with NumPy and FFmpeg with libx264, AAC, mov_text and ebur128. Set `ANGLE_DIR`, `PYTHON` and `FFMPEG` to override local discovery. Keep the adjacent [Live Fire](../live-fire/action.hpp), [Throughborn](../seven/portraits.hpp) and [Crossfire](../crossfire/score.py) sources with this checkout.

| Change | Where to edit |
| --- | --- |
| Shot order or timing | [edit.py](edit.py) uses 30 fps frame numbers and 60 Hz simulation ticks |
| Staging and lenses | [camera.cpp](camera.cpp), [scenes.inc](scenes.inc) and [action.inc](action.inc) |
| Cards, grade or play address | [print.cpp](print.cpp), [cards.inc](cards.inc) and [portrait.inc](portrait.inc) |
| Score, effects and mix | [sound.py](sound.py) |
| Sound descriptions | The WebVTT files linked above |

An interrupted shoot can resume with the same command. It skips existing frames by name. After changing the game or camera, start with a fresh `build/dead-air/` so the old angles are not reused.

With the full captures in place, run `bash tools/reel/dead-air/rig.sh build` after a C++ change. Then run `bash tools/reel/dead-air/finish.sh film`, `spot` or `vertical` to remake an individual edit. The film command also prints the master and both soundtracks. To inspect individual frames, run `build/dead-air/print-film --stills build/dead-air/proofs 32 240 626 1201 1300`. Add `--spot` or `--portrait` and use frame numbers from the shorter edit.

The exports use H.264 High, BT.709, 30 fps and AAC stereo in fast-start MP4. [check.py](check.py) decodes each frame, checks picture timing, verifies every caption and measures loudness and true peak. During export it also compares the encoded audio with the instrumental mix and checks that the two main tracks sum sample for sample.

## Particle strike

Run `bash tools/reel/dead-air/strike.sh` on the capture Mac with the [native camera dependencies](#rebuild-on-the-capture-mac) and FFmpeg. It stages two isolated Meridian Ward encounters at 60 simulation ticks per second, recording every other tick. The host selects the landing point and form. The camera moves closer for the shot. The other characters are cleared for the take. No player save is loaded. The two takes run at normal speed, with no narration or score.

The camera reuses frames under `build/dead-air/rush/fall-rain` and `build/dead-air/rush/fall-side` when resuming. Move these two directories aside before changing the renderer or shot. Run `bash tools/reel/dead-air/strike.sh mix` to encode again from existing frames.

The [particle tests](../../../tests/particles.cpp) cover location choice, safety checks at arrival, nest independence, all four forms, late joins and reordered network updates. Run `ctest --test-dir build -R '^(particles|replication|link|return-field|pressure|garrison|street-contact)$' --output-on-failure` with a test-enabled native build.

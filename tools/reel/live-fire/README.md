# Dead Current · Live Fire

A 38.4-second promo for the eight weapons, captured at 60 fps in Highcross and Blackpine Works.

[Watch with chapter and audio controls](../../../captures/local/weapon-promo/Night-Shift/index.html) · [Landscape master](../../../captures/local/weapon-promo/Night-Shift/Masters/Dead-Current-Live-Fire-Night-Shift.mp4) · [Vertical master](../../../captures/local/weapon-promo/Night-Shift/Masters/Dead-Current-Live-Fire-Night-Shift-Vertical.mp4) · [Share kit](../../../captures/local/weapon-promo/Night-Shift/Dead-Current-Live-Fire-Night-Shift-Share.zip) · [Effects without music](../../../captures/local/weapon-promo/Night-Shift/Extras/Dead-Current-Live-Fire-Night-Shift-Effects.mp4) · [Contact, original score](../../../captures/local/weapon-promo/Night-Shift/Extras/Contact.wav)

These links open local exports after rendering. The offline player keeps your position when you switch aspect ratio or toggle the score. Select a weapon to jump to its firefight. Use Loop chapter to repeat the encounter. Each master has a PNG cover and English sound captions. The ZIP contains both 720p60 MP4s, two JPEG covers and both WebVTT files. The videos also carry optional English captions.

[Blackout, 33.4 seconds of full night](../../../captures/local/weapon-promo/Night-Shift/Dead-Current-Blackout.mp4) · [Nine clean POV clips](../../../captures/local/weapon-promo/Night-Shift/Dead-Current-Night-Clips.zip)

Use `--night` for the night reel and nine 4.8-second first-person takes. Each uses the active weapon’s rail torch and game sound.

## Cut

| Start | Picture and sound |
| --- | --- |
| 0.0 s | Vesper fires two bursts on Laundry Road. Three reloads slide together behind the title. |
| 4.8 s | Lumen trades fire with two militia at the log deck in Blackpine Works. |
| 8.0 s | Kite fires six rounds at a Halo on Station Avenue in time with the score. The last hit drops it as the magazine runs dry. |
| 11.2 s | Breaker fires three times on Market Road. Four reloads cut to the beat. |
| 16.0 s | Keel sights in at Test Gallery. The score drops away as the camera follows the shot. |
| 20.0 s | Morrow meets a Venin on Charge Road. |
| 23.2 s | Shrike fires down the Melt Shop aisle. The burst slows and returns to real time. |
| 26.4 s | Toll fires both barrels, reloads and fires again in the West Concourse. |
| 30.4 s | Vesper opens up on the charging Kiln Ox at North Post. |
| 35.2 s | Four moving Armoury models frame the demo invitation. |

[Action](action.hpp) sets positions, loadouts, lighting, starting health and scripted player inputs. The native game runs AI, ballistics, hits, animation, effects and the mixer. The encounters are staged and some actors start wounded. The cut is unsuitable as a damage benchmark. The Keel camera follows the game's contact path with 24 exposures per physics tick. Separate recordings of the same shot at the muzzle and the target keep the report and impact in sync with the tracking camera. The grade, motion graphics, tempo changes, transition sounds and score are part of the edit.

[Camera](camera.cpp) replays the same action at 1920 × 1080 and 1440 × 1920. The 1080 × 1920 edit reframes the second pass, tracks the Kiln Ox from above and stacks three landscape reloads in the title. The game produces 800 stereo samples per tick. [Contact](sound.py) uses the Crossfire instrument bank for an original 24-bar arrangement at 150 BPM.

## Rebuild

Run `bash tools/reel/live-fire/render.sh` at the project root. A full render uses the native game toolchain and an OpenGL display, libjpeg-turbo, libpng, Cairo, FreeType, libwebp, Python with NumPy, Node and FFmpeg with libx264 and AAC. The Overdrive lineup tool uses qrcode-terminal from npm. Allow about 7 GB for the temporary JPEGs, plus space for the native build and films. The script writes to `build/weapon-promo` and `captures/local/weapon-promo/Night-Shift`. The earlier promo remains in its parent folder. It never publishes the films.

| Option | Work |
| --- | --- |
| `--compile` | Compile the camera and compositor and write the capture plan. |
| `--shoot` | Record both camera passes and check the fire ticks, hit flags and sound against each other before the edit. |
| `--edit` | Use existing JPEGs and game audio to rebuild and verify all exports. |
| `--verify` | Decode all six films. Check all 69 trigger events, frames, captions, colour, timing, stereo alignment, peaks, loudness, score and ZIP contents. |
| `--package` | Produce both effects versions, the score, the ZIP and the offline player from existing exports. |

Set `LIVE_FIRE_BUILD` to reuse a matching native build with its assets and both static libraries. With no override the script builds the current maps in its own directory. The December 22 shoot used the deployed eefb8c7 districts. The local build with matching headers and torch rendering is `LIVE_FIRE_BUILD=build/weapon-promo/game-eefb8c7`. Retake both orientations after a map change and check the cameras against any moved cover.

Run `node tools/reel/live-fire/check-player.cjs` with the local Playwright installation in `tools/site` and Chrome to check seeking, captions, looping, audio changes and mobile layout.

[The edit list](cut.py) generates the precise camera ranges for delivery. [The extended take list](takes.txt) includes alternative lenses and longer handles for scouting. For example, after compiling with the default build, run `build/weapon-promo/shoot build/weapon-promo/game/assets/ build/weapon-promo/scout 640 360 tools/reel/live-fire/takes.txt shrike` to review Shrike alone. Set `CXX`, `PYTHON`, `FFMPEG` or `LIVE_FIRE_WORKERS` to override the compiler, interpreter, encoder or number of compositor workers.

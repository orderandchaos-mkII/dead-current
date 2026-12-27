# Dead Current · Crossfire

A 1 minute 29.6 second trailer at 30 fps. The original instrumental *Afterimage* runs at 150 BPM. Each beat lasts 12 frames. Each of the four reloads gets two beats. There is no spoken dialogue. The workbench Shrike carries a laser in the fourth reload insert and the Ice Docks firefight. The remaining takes run without it.

[Share copy](../../../captures/local/crossfire/Dead-Current-Crossfire-Share.mp4) · [Share kit](../../../captures/local/crossfire/Dead-Current-Crossfire-Share.zip) · [1080p master](../../../captures/local/crossfire/Dead-Current-Crossfire.mp4) · [Cover](../../../captures/local/crossfire/Dead-Current-Crossfire.jpg.webp) · [Sound captions](Crossfire.vtt) · [Score](../../../captures/local/crossfire/Afterimage.m4a)

These media links point at local exports after rendering. The film and its source takes stay under `captures/local/crossfire/`, outside Git and the public site.

## Cut sheet

| Start | Picture | Sound |
| --- | --- | --- |
| 00:00.0 | Undertide charges down the alley. Fast fade to black before the bite. | A burst from the Shrike gives way to a scrape and sudden silence. |
| 00:02.0 | Crossfire glitches out of black and locks clear over the eclipse. | Tape static tears into bass and drums hitting together. |
| 00:04.8 | The Field Atlas moves from Kestrel to the Ice Docks frontage pin. | Stereo pings follow the move. |
| 00:08.8 | Unbroken sweep down Ice Docks and around Lamplighter’s shoulder into her card. | Footfalls, then the lead synth. |
| 00:14.4 | Fit five parts to a Shrike. Separate the pieces, label them and snap them back. | A click on each change. |
| 00:19.2 | Breaker, Vesper, Lumen, Shrike | Four reloads over a quieter beat. |
| 00:22.4 | Same-side sweep and slow-motion guard fire into an unbroken 7.2s first-person firefight. | Patrol fire, armour hits and a hurried reload. |
| 00:32.0 | Full Field Kit view: drag the orange Vesper from the body into the empty On Back slot. | Cloth, pickup click and a latch when it lands. |
| 00:35.2 | Spindle Works aerial chase behind three militia, swooping over the shoulder into FP as the Kiln Ox bursts around the corner into its boss card. | Pursuing footfalls build into a roar. |
| 00:44.8 | Aerial split as Lamplighter dives through the fence gap and the Ox slams the patrol, then creeps along the rails as a guard flanks. | Pull back the score to hear hooves, gunfire and steps. |
| 00:59.2 | Unbroken 8.0s first-person stand: drop the flanker, reload in the Ox’s face and stop its second charge point-blank on the rails. | The main melody crashes back under the fight. |
| 01:07.2 | Halo, Venin, Rasp | Short reports, venom and a shriek. |
| 01:13.6 | East Ferry. Push in on the final fraction of the extraction clock. | Four rising ticks. |
| 01:19.2 | Return to the opening leap. This time the teeth close. | Muffle the attack and cut to silence. |
| 01:21.6 | Dead Current, then the demo address at 01:25.6 | Last refrain and a tape click. |

The full [edit list](cut.tsv) uses zero-based frames. The next row gives the exclusive end of each shot. The jump back to Undertide is a reprise of the opening encounter, separate from the ferry run.

## Laser check

The separate [15-second comparison](../../../captures/local/laser/Dead-Current-Laser.mp4) pairs the first-person feed with the observer camera at Venn. The Shrike, Kite and Toll each fire their last round, reload, swing and fire through the sights. The laser stays on the weapon, including the Toll’s opening barrels. Its resting hip-fire zero is 14 metres. It helps players place shots visually and gives away their position. Recoil and pellet spread are unchanged.

With the camera built and FFmpeg on the path, run `python3 tools/reel/crossfire/laser.py`. Use `--edit` to assemble existing takes. The script checks the simulation logs from both cameras before combining them.

## Capture method

The camera sets actor positions and starting equipment, isolates patrols, blocks reinforcements and drives scripted player inputs through the native 60 Hz simulation. Enemy decisions, damage, shooting, inventory and the extraction timer run in the game. The HUD is visible in first-person combat. External cameras and the short weapon studies run with it hidden. The montage cuts between separate staged encounters.

The atlas and workbench are captures of the companion site served offline. [screens.cjs](screens.cjs) exposes the cameras in memory during capture. The atlas is separate from the in-raid HUD. [Open the filmed Shrike](https://orderandchaos-mkii.github.io/dead-current/armoury/index.html#v1.72.51.13.0.0.85.86.0.89.0.0.105) with Prism, Cascade, Laser, Rake, Spine and Vesper ribbon. The payload is validated by the same solver that drives the armoury.

The mixer writes 800 stereo samples per tick. The sound edit layers these takes with game effects, original transition sounds and the score. The character cards use the project’s ink portraits and custom lettering. The title uses the Dead Current wordmark.

## Rebuild

Use the native game toolchain, Cairo, libpng, FreeType, a Python interpreter with NumPy, Node, Playwright Chromium in `tools/site` and FFmpeg with libx264 and AAC. Full retakes need an OpenGL desktop and several GB of scratch space. Select external tools with `PYTHON`, `CXX` and `FFMPEG`. The scripts also recognise the local Blender Python and the turntable FFmpeg binary.

```sh
bash tools/reel/crossfire/render.sh --all
```

| Command option | Scope |
| --- | --- |
| `--shoot` | Rebuild the camera and record all source rolls. Add names such as `atlas bench breaker` to record only those rolls. |
| `--edit` | Rebuild the score and mix from existing takes, print both videos, then verify. |
| `--print` | Reuse all takes and the final stereo mix. Useful for a type or colour change. |
| `--verify` | Decode both files and check cadence, black frames, colour tags, duration, stereo sync, true peak and integrated loudness. |

Run `python3 tools/reel/crossfire/capture.py --list` for the exact capture schedule. After a print, `build/print-crossfire 408 529 1302` writes full-size proofs of both character cards and the labelled assembly. Changes to the actual raid simulation can alter the timing of hits, looting or pathing. Check the event and blocking logs after reshooting.

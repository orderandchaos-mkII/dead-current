# Dead Current · Horror promos

[Films and English captions](../../../captures/README.md#the-throughborn) · [Seven Warnings](../../../captures/audio/Seven-Warnings.m4a) · [Title art](../../../captures/Throughborn-Title.webp)

## Camera Room

The [30-second recut](../../../captures/Dead-Current-Throughborn-Recut.mp4) opens inside Switchyard. A cut from the bag to an overhead view carries the same inspection through the torn floor. The Lost Property Man turns his open case towards the lettering. Night Bell and the Transformer Moth have their own night entrances, attacks and exits. During the Moth’s power cut a glowstick lights the raider from below. A second, brighter exposure of each night portrait supplies the detail in the printed artwork.

| Picture | Camera changes | Contact in the edit |
| --- | --- | --- |
| [Throughborn](../../../captures/Dead-Current-Throughborn-Recut.mp4) | 48 shots, seven moving cards, five dusk encounters and two at night | Bell at 14.37 s and 15.03 s, Moth at 24.67 s |
| [Lights Out](../../../captures/Dead-Current-Lights-Out.mp4) | Five lenses per creature, continuous action through both attacks | Moth at 2 s, Bell at 4.8 s and 5.8 s |
| [Blackout](../../../captures/Dead-Current-Blackout.mp4) | Close and wide pairs for Moth, Listener, Bell, Negative and Hart | The Hart lands at 9.6 s |
| [Relay Hart](../../../captures/Dead-Current-Relay-Hart.mp4) | Hooves, face, shoulder, low tracking shot, raider view, profile, crane and master | Lightning and impact at 3.2 s |

### Review and edit

Open `captures/local/throughborn/cameras/index.html` after a shoot. Each tab follows one encounter. The Moth and Bell open at night. Choose **Solo**, select a lens, then switch **Dusk** and **Night** to compare it at the same frame. The lamp, glowstick and torch are real game light sources. The lighting comparison uses the ungraded takes. The finished films have separate dusk and night colour grades.

Use **Space** to play, the arrow keys to step a frame and **Shift** with an arrow to move ten frames. In **Edit cuts**, press **1–9** or click a camera to cut there. Drag a cut boundary to trim. Each lighting setup keeps its own browser edit. **Export** writes a 60 fps timeline in Final Cut Pro 7 XML, OpenTimelineIO or CSV. The preview speed never changes the exported timing. One video drives the whole camera wall, including all nine Hart angles.

| File under `captures/local/throughborn/cameras/` | What to open |
| --- | --- |
| `Blackout-Comparison.mp4` and `Lighting.jpg` | Ten seconds of matching action and a still pair for each of the seven horrors |
| `Throughborn-Cards.jpg` and `Edit/Cards/` | Contact sheet and eight full-resolution PNGs, including the end title |
| `Hart-Nine-Cameras.mp4` | All nine views at speed, then half speed with a hold on tick 80 |
| `Camera-Room-ProRes.blend` | Twelve Blender scenes with 39 dusk and 16 night takes at 60 fps. The project keeps its original filename when the footage is archived as MP4. |
| `Camera-Room.zip` | Portable browser switcher, Blender multicam project, 55 H.264 proxies and four finished films |
| `Throughborn-Edits.zip` | All four 30 fps Blender projects, XML, CSV, complete graded clips, music and effects stems, captioned references and cards |
| `Relay-Hart-Edit.zip` | The six-second Hart project on its own |

Extract the entire ZIP before opening a project. Keep its subfolders together. Press **Home** over the Blender sequencer to fit the timeline. The 30 fps projects put music on channel 1, effects on 2 and picture on 3. The reference mix is the sum of the two stems. The 60 fps projects start at frame 0 and use separate multicam scenes. The 30 fps projects display their first frame as 1. CSV and XML use zero-based frames and exclusive out points.

### Rebuild the district edits

The local archive uses WebP for stills and M4A for listening copies. The camera room, Blender and angle selection tools can use either a fresh MOV or its MP4 replacement in `Media/`. Keep the camera basename unchanged. Fresh renders and sample-accurate stem tests still generate uncompressed working audio.

Use `sh tools/reel/seven/angles.sh` for a full shoot. Allow roughly 18 GB of free space for a fresh build. It uses the [capture dependencies](../../capture.sh), a C++17 compiler, Cairo, FreeType, libpng, pkg-config, Python with NumPy, Blender 5.3 and FFmpeg with libx264, ProRes, AAC, drawtext and ebur128. The recorder streams raw frames to FFmpeg through a POSIX named pipe. Ultra is selected only on the capture cameras.

Set `CAPTURE_BINARY` and `CAPTURE_ASSETS` together to reuse a specific build and its assets. Set `SIM_LIB` to its matching simulation library. The default is the local CMake capture build. `PYTHON`, `BLENDER`, `FFMPEG`, `ANGLE_DIR` and `CXX` override tool paths.

| Command option | Use |
| --- | --- |
| `--scout` | Rehearse the camera paths against the collision mesh and write the seven lighting comparisons |
| `--resume` | Finish interrupted takes from the same build, then remake titles and edits. Start a full shoot after a map or lighting change |
| `--edit` | Reuse the recorded rolls, graded clips, camera wall and sound stems to rebuild the edits and packages |
| `--audio` | Rebuild the mixes and replace audio while retaining the encoded picture |
| `--package` | Rebuild the three portable downloads from finished media |
| `--check` | Decode all rolls and films, check matched frames, stem sums, AAC peaks, cue timing and archive contents |

The [camera paths](coverage.inc) track the model’s animated head and the raider. The [cut list](edit_angles.py) follows the original 60 Hz ticks across lens switches. Full speed takes every second tick. Half speed takes every tick. The [name printer](motion_titles.cpp) uses moving game silhouettes. The [verifier](verify_angles.py) reconstructs the picture from the interchange timeline and checks each presentation frame against the master and the share copy.

## Survival guide and cast films

The [full trailer](../../../captures/Dead-Current-Throughborn.mp4) opens on three eyes. Each moving portrait carries one survival tip. A separate camera records the attack from a live 60 Hz simulation, including the frame when the raider first takes damage. The [vertical teaser](../../../captures/Dead-Current-Throughborn-Vertical.mp4) uses a second set of lenses. Both play at 30 fps.

| Full trailer | Portrait begins | Contact | Survival cue |
| --- | ---: | ---: | --- |
| Relay Hart | 1.20 s | 4.00 s | Cut sideways |
| The Listener | 4.80 s | 7.60 s | Find solid cover |
| Lost Property Man | 8.40 s | 11.20 s | Dodge the slam |
| Night Bell | 12.00 s | 14.80 s | Jump both waves |
| The Negative | 15.60 s | 18.40 s | Leave the mark |
| Transformer Moth | 19.20 s | 22.00 s | Lead it to the next lamp |
| The Choir | 22.80 s | 25.60 s | Dodge the rush |

The [contact camera](contact.inc) replays each encounter from its initial state. It checks the first wounded tick or the instant of capture on both passes. The Hart, Porter and Moth get a brief stretch of slow motion, with every simulation tick visible around impact. The [Choir sequence](choir.inc) cuts into the captive's view, then returns to the same throw. The [portrait cameras](portraits.hpp) use a second draw for the moving silhouette. The cinematic cameras select Ultra without writing any player preference.

The Relay Hart charges outside Meridian Exchange. The camera tracks from the raider's side at the original 54° angle to the charge. A glowstick and a flare light the wet road. Round 1421 starts this take at tick 1680 so the lightning peaks during the leap. The Hart launches 57 ticks into the replay and makes contact at tick 80. Both lenses follow that same encounter. The phone lens widens as the figures separate.

On a street layout where a parked vehicle blocks the raider’s stagger, the shoot moves both actors and the camera down the road together. In Breakwater, the Moth and runner start on the same side of the fence. The streetlight chase measures its run from the second lamp so a change in pavement width keeps the escape on the beat.

[Lose the Moth](../../../captures/Dead-Current-Moth-Escape.mp4) follows a single [sprint in Breakwater](escape.inc). The Moth spots the runner at simulation tick zero. At tick 60, the runner draws it to the next streetlight. The sound and a short graphic accent mark that switch at 3.60 seconds in the edit. The runner keeps going while the Moth circles its new lamp. The check fails if the runner is hit, the change happens on a different tick, the chase resumes during the escape or the Moth fails to reach the lamp.

[The Horrors](../../../captures/Dead-Current-The-Horrors.mp4) introduces all fifteen creatures in twenty seconds. The [square camera](rollcall.hpp) frames each of the original [cast performances](../turntables/poses.hpp) through its full attack. The studio shots are posed. For collision review use the combat trailer or the encounter tests.

## Rebuild

Run `sh tools/reel/seven/render.sh` from the repository root. Allow about 24 GB for native exposures, masks, printed frames and exports. The pipeline uses the [offscreen capture dependencies](../../capture.sh), a C++17 compiler, Cairo, FreeType, libpng, pkg-config, Python with NumPy and FFmpeg with libx264, AAC and ebur128. On macOS the script also checks for Blender's Python and the local FFmpeg installed for the cast studies. Set `PYTHON`, `FFMPEG` or `ANGLE_DIR` to override those paths.

| Restart option | Inputs already available | Work performed |
| --- | --- | --- |
| `--edit` | Native exposures and samples build | Rebuild music, mix, graphics and movies |
| `--print` | Native exposures and mixes | Redraw graphics and encode |
| `--audio` | Printed frames and samples build | Rebuild sound and encode |
| `--encode` | Printed frames and mixes | Encode, decode, verify and package |
| `--check` | Finished working copies and mixes | Verify playback and caption timing |
| `--package` | Finished working copies, prints and mixes | Verify and rebuild the downloads and offline player |

The [cut list](cut.hpp) uses zero-based frames. A beat is twelve frames at 150 BPM. The [score](channel_seven.py) uses the Channel Seven instruments and [isolated game sounds](samples.cpp). No player dialogue is mixed in. The [finishing pass](print.cpp) and square [cast artwork](cast-print.inc) use local fonts and the game's letterforms.

For a rehearsal, a single retake or a mix update, choose from the following commands.

```sh
sh tools/capture.sh --seven 576 test
sh tools/capture.sh --seven 672 keys 2
sh tools/capture.sh --seven 672 tall-keys 2
sh tools/capture.sh --seven 1920 wide 2 action
sh tools/capture.sh --seven 1920 tall 2 action
sh tools/capture.sh --seven 1920 escape
sh tools/capture.sh --seven 1080 square
sh tools/reel/seven/render.sh --edit
```

The optional roll numbers are 2 Hart, 1 Listener, 3 Porter, 4 Bell, 7 Negative, 5 Moth and 9 Choir. A final `action` argument keeps the existing intro portrait and replaces only the combat shot. Smaller lens tests write to separate preview folders. After compiling the print tool, `build/throughborn/print wide 119 120 121` redraws just the frames around the Hart impact. To encode one working copy, use `python3 tools/reel/seven/export.py --only wide`.

[Export checks](export.py) decode every picture and compare each second of both audio channels with the matching mix. The four share copies, VTT captions, trailer master ZIP, title and music-only WAV go to `captures/`. The working films, a full-length vertical version, a 15-second horizontal version, mixes and `verification.json` stay under `captures/local/throughborn/`.

Open `captures/local/throughborn/index.html` to play all six cuts locally. To give someone the same player, send `Dead-Current-Promos.zip` from that folder. Extract the whole archive before opening the page. The MP4s, posters and English captions work offline.

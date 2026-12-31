# District visibility tests

The [budget](../../design/maps/catalogue/BUDGET.md) includes the measured results. This optional target uses the native client, a hidden SDL window and a local raid. It needs the full district release configuration and a working OpenGL context. Nothing connects to a live raid.

## Compare the images

```sh
cmake --build build/raids --target visibility-survey district-cull-tests
build/raids/district-cull-tests
python3 -B tools/visibility/compare.py
python3 -B tools/visibility/compare.py --areas 3 4 --modes stress
python3 -B tools/visibility/compare.py --areas 3 4 --modes unculled --ticks 12000 --stride 30 --width 320
```

The first run includes rapid turns, street cameras, openings, stairs, windows and gates in three positions in Highcross and Blackpine Works. The second forces both maps into 32 cache slots. The third walks the same paths in both modes. The comparison checks the camera log and every RGB channel. Temporary captures are kept for one district at a time. A difference of one 8-bit code is allowed for raster rounding. Use `--tolerance 0` to insist on exact equality.

On the M2 Max the 26 December run had 470/471 exact static views against unculled and 469/471 against reference. The forced cache matched 193/195. The walks matched 801/802 including the loads, with all 800 gameplay samples exact. Maximum difference was one code in each comparison. These tests compare the same exported geometry and cannot detect a bad conversion shared by all modes. Run the field geometry and stock tests as well.

Use Cinematic for the [directional lamp checks](../../design/maps/LIGHTING.md). The ordinary Medium comparison leaves that feature disabled. The following runs on 30 December matched all 195 static views in each mode and all 182 samples in motion on the M2 Max, with zero differing RGB values.

```sh
python3 -B tools/visibility/compare.py --quality 7 --modes unculled reference stress --width 512 --tolerance 0
python3 -B tools/visibility/compare.py --ticks 1800 --stride 20 --quality 7 --modes unculled --width 512 --tolerance 0
```

### Check the solid scene shader

Native raids can use a program without fragment discard when all visible plot surfaces are solid and Echo is inactive. Blackpine routes the pine spans through the cutout program in the same triangle order, including the near depth pass and distant silhouettes. The `complete` control forces the general program for the whole scene with the same geometry and draw order. The cameras include painted markings, a turn back to the street and Echo through a closed gate.

```sh
python3 -B tools/visibility/compare.py --quality 7 --width 512 --modes complete --coverage
python3 -B tools/visibility/compare.py --quality 7 --width 512 --modes unculled reference stress
```

`--coverage` reads the internal depth and surface mask before the final filter. It checks every supersampled depth value for exact equality, even when a colour tolerance is set. The mask carries ink, water and smoke. Its 8-bit values use the RGB tolerance and the report counts every unequal sample. Use `--tolerance 0` to catch even one step of mask rounding. Omit `--coverage` to compare final RGB instead. A small RGB difference can survive the final filter when two programs compute a slightly different surface highlight. Check the camera and depth before attributing that difference to visibility.

## Inspect a run

```sh
build/raids/visibility-survey build/raids/assets/ 3 384 2 0 4 - default
```

Arguments are the asset directory with trailing slash, district index, width, preset ID (0 Eco, 1 Low, 2 Medium, 5 High, 6 Ultra, 7 Cinematic), ticks, stride, RGBA path or `-`, mode and optional output height. Height defaults to 16:9. Append `--no-supersampling` to test Ultra or Cinematic at up to 1× output resolution. IDs 3 and 4 are internal cameras. Zero ticks selects static cameras, positive ticks sample a deterministic path and negative ticks play a full raid up to the absolute limit at stride 1. A full raid includes simulation, HUD, GPU completion and the audio mix. Use a release build and leave the machine idle while timing.

| Mode | Difference from default |
| --- | --- |
| default | 512-triangle ranges, current-frame depth and facade openings, 256 cache slots |
| complete | Force the full scene shader, including the fragment discard instructions for pine needles, worn markings and Echo |
| unculled | Disable facade and hierarchical depth tests and the separate view tests for lamp pools and mist. Geometry frustum and range tests remain active |
| reference | As unculled, with fully resident geometry and individual prop draws |
| plants | Photograph individual cameras or time repeatable pans with and without plant instances |
| concealment | Measure the raider's depth pixels in the two versions of each view |
| resident | Keep all static geometry on the GPU |
| stress | Limit the cache to 32 slots |
| hiz, portals | Keep only the named occlusion method |
| always | Skip the coverage threshold for depth |
| coarse, fine | Set the range target to 1,024 or 256 triangles |

## Profile a raid

See the [native timing results](../../design/maps/FRAME-PACING.md) for the measured frame times, effect costs and visual comparisons.

Build both probes in Release. The ordinary visibility probe uses the client renderer. Only `frame-survey` compiles the timing hooks. Both simulate a local raid, draw the menu when searching and mix audio without accessing a profile.

```sh
cmake --build build/raids --target visibility-survey frame-survey
mkdir -p build/traces
for area in 3 4
do
    DC_TRACE_MODE=cpu DC_TRACE_PATH=build/traces/cpu-$area.csv \
        build/raids/frame-survey build/raids/assets/ "$area" 1280 7 -3600 1 - default 800 --no-supersampling \
        >build/traces/cameras-$area.csv
done
python3 -B tools/visibility/frame_report.py build/traces/cpu-*.csv
```

The camera CSV on stdout contains the positions, draw counts, page misses and ordinary elapsed times. Use the separate **DC_TRACE_PATH** file for the report. The default report skips the load and frames 1–40, then counts frames strictly over 25 ms. Change those with `--warmup` and `--budget`. Set `--worst 5` to list the five slowest frames per view. The shot subset counts only frames where the runner fired. At stride 1 it can be matched to the camera CSV by frame number. A positive tick count samples views without timing the simulation or HUD.

| DC_TRACE_MODE | What the timings mean |
| --- | --- |
| cpu | Wall time spent submitting each pass, including any waits inside the driver. The final wait is measured separately. Use this mode to locate spikes. |
| gpu | OpenGL elapsed queries read after the frame completes. The driver can shift work between passes or report zero for operations such as blits. This mode requires timer queries. |
| sync | Each pass ends with its own GPU fence. This includes CPU work and the cost of forcing completion. Use it to check a suspect pass in isolation. |
| film | Replay the final image pass with individual effects omitted. The camera CSV includes the extra draws and readbacks, so its elapsed time is unsuitable for frame-rate comparisons. |

CPU and GPU work can overlap. Keep their columns separate. Queries and fences change scheduling. For end-to-end comparisons use the ordinary `visibility-survey` executable without timing hooks or pixel capture. Its normal elapsed time includes a final GPU wait and excludes the display swap. To exercise the native 40 FPS limiter as well, run a negative-tick replay with `DC_SURVEY_CAP=40`. This adds a hidden-window swap and the same wait as a focused raid. It cannot measure monitor presentation times.

### Separate mist, wet reflections and sunlight

```sh
for front in rain sun
do
    DC_TRACE_MODE=film DC_TRACE_PATH=build/traces/film-$front.csv DC_TRACE_STRIDE=20 DC_TRACE_WEATHER=$front \
        build/raids/frame-survey build/raids/assets/ 4 1280 7 -1200 1 - default 800 --no-supersampling \
        >build/traces/views-$front.csv
done
python3 -B tools/visibility/frame_report.py --warmup 0 build/traces/film-*.csv
```

The optional weather selector finds a settled daytime front with ground mist for the first 1,200 steps. Omit it for the original raid. **DC_TRACE_STRIDE** selects how frequently to probe without skipping simulation or rendering. Leave the positional stride at 1 for a full replay.

Each sample reuses the same scene colour, depth, camera and mipmaps. The probe alternates two full and two omitted draws in ABBA or BAAB order, rotates the order of the effects, counts changed RGB pixels outside the timed section, and verifies the restored RGBA frame. The delta covers the work saved inside that pass. It excludes generating the mist field, updating the lights, drawing weather particles and building mipmaps. The report separates visible samples, retains negative deltas and gives the median change when there was no visible difference. Small differences around that value are timing noise.

## Check handheld dimensions and browser switching

```sh
python3 -B tools/visibility/presets.py --presets low medium high --csv handheld.csv
python3 -B tools/visibility/presets.py --save /tmp/dc-profile --csv all-presets.csv
python3 -B tools/visibility/presets.py --read /tmp/dc-profile
```

The first command tests three presets. The second tests all six and keeps the raw logs in a new directory. The last rechecks them without launching the game. The script compares camera paths, inventory visits, shots and searches within each district. It reports gameplay times after 40 warm-up frames and counts frames above the 25 ms budget for 40 FPS. The MiB column sums the tracked GPU objects after loading the map. Driver padding, swapchain, transient weather data and CPU memory are outside that figure.

To test for warm-up or power effects, run again in reverse order and pool both sets. The summary includes per-run p95 bounds. Use the same GPU, tick limit and build for each set.

```sh
python3 -B tools/visibility/presets.py --presets cinematic ultra high medium low eco --save /tmp/dc-reverse
python3 -B tools/visibility/presets.py --read /tmp/dc-profile /tmp/dc-reverse --csv matched.csv
```

For individual runs and WebGL checks, use the following commands.

```sh
build/raids/visibility-survey build/raids/assets/ 3 1280 2 -3600 1 - default 800
build/raids/visibility-survey build/raids/assets/ 4 1280 2 -3600 1 - default 800
node tools/visibility/browser.cjs docs/play presets
```

The browser check cycles the presets in both directions, checks render and shadow sizes and verifies that the floor texture is shared and released. Texture unit 12 holds a 1 × 1 depth texture when directional lamp shadows are off. High, Ultra and Cinematic use square depth atlases with sides of 512, 768 and 1024 pixels. The check repeats Highcross with a simulated 2048-pixel texture cap and compares the inventory, archive and map against the usual HUD layout. Test the native frame budget on the intended device. A desktop GPU at handheld resolution can establish relative cost only.

## Check vegetation at all six presets

The default Blackpine camera run ends with the grove, fence and watchtower against the sky. Use the `complete` comparison above to check the needle edges in depth and colour. The browser vegetation test switches presets on both maps with the normal device limit and a simulated 2048-pixel limit. It checks when the canopy texture is allocated, reused and released.

Build `visibility-survey` with the full districts enabled. The first command checks concealment across the six presets. The second compares Ultra and Cinematic with supersampling on and off. The third adds timing runs for views filled with plants. Run the raid survey separately for end-to-end costs.

```sh
python3 -B tools/visibility/vegetation.py --cover cover.csv
python3 -B tools/visibility/vegetation.py --presets ultra ultra-1x cinematic cinematic-1x --cover sampling.csv
python3 -B tools/visibility/vegetation.py --cover cover.csv --cost cost.csv --steps 120
python3 -B tools/visibility/presets.py --save /tmp/dc-planted --csv planted.csv
python3 -B tools/visibility/crossings.py --csv crossings.csv --save /tmp/dc-crossings
node tools/visibility/browser.cjs docs/play vegetation
node tools/visibility/browser.cjs docs/play profiles
```

* **Concealment** uses 32 fixed sightlines in each district. At each of 12, 33, 56 and 78 m the survey takes two views through tall grass, two through low shrubs, two towards the centres of mature bushes and two along patch edges or through mixed cover. Standing, crouching and prone give 192 cases. The distance determines the magnification (1×, 2.5×, 4× and 6×). Each case runs on all six presets for 1,152 measurements.
* The last field of a `concealment` camera line labels the view. For `grass` and `shrub`, the sightline must pass within 3 cm of a corresponding ground-level root in the 1.5 m in front of the target. A `thicket` must have a mature crown centred on the target. An `edge` needs dense growth within 3 m. The probe checks the loaded district so that a moved stand can no longer give misleading results under its old label.
* Each measurement takes four real depth-buffer reads. Count pixels where adding the raider moved the nearest surface towards the eye, then repeat with plants. Divide the second count by the first. This separates physical occlusion from fog, brightness, outline filters and shadow changes. A site with fewer than 80 baseline pixels fails. The test also checks for strong concealment at each distance and flags a spread over eight percentage points across the presets. For targets completely hidden on any preset the tolerance drops to two points.
* A guard then uses the same eye position. `open_eye` records whether the target is in range through clear air without a solid obstruction. `guard_sight` includes the dense brush. A target completely hidden on all tested presets must also break guard sight. Targets beyond the atmospheric recognition limit are counted separately.
* **Cost** uses four dense views per district. Each pan repeats in the order bare, planted, planted, bare with the same wind and camera. Only this diagnostic executable can remove the plant instances. The control retains the ground, moss, lichen and the original district props. The first tenth of each pan is excluded. At 120 frames that leaves 864 matched frame pairs per preset per district. The reported difference subtracts the two medians. This is rendering through GPU completion. Use the full raid results for simulation, HUD and audio.
* **Native crossings** take the same route through a wild bush in each district on foot, in a crouch, prone and at a sprint. The default sizes are 1280 × 720 and 1920 × 1080. The fixture uses game input, rain, HUD and audio with other actors disabled. Each frame includes the solo simulation step, drawing through GPU completion and 800 stereo samples. It excludes presentation and display pacing. The results omit warm-up and turns between passes. The test checks contact sounds by gait, verifies the moving branch data inside the bush, and rejects mismatched routes between settings. On a Mac, add `--assets "build/Dead Current.app/Contents/Resources/assets"` to use the packaged maps and sounds.
* **WebGL** needs a freshly built browser directory. Replace `docs/play` with the output directory for a local preview. The test selects two starts with a clear view of dense plants, freezes the simulation, and cycles quality in both directions with film on and off. It switches off supersampling on Ultra, carries that choice into Cinematic and switches it back on there. It checks the mesh range, material and exact 32-byte transform of every plant in the colour pass. Only the test reads buffers back from the GPU. Shadow and depth-only draws can vary.
* **Browser profiles** run the same two starts in fresh pages, one per district and preset. Each replays 720 ticks with turns and gunfire at a 1600 × 900 output size. This run skips the diagnostic readbacks. The first 75 ticks warm up the scene. Browser intervals include display pacing and can jump by a whole refresh period. Do not subtract these intervals from native GPU completion times.

For a custom still, supply one line per camera to `visibility-survey` in `plants` mode. Each line holds eye X, eye Z, deck, yaw and pitch in radians, magnification, target X and Z, target stance (−1 absent, 0 standing, 1 crouched, 2 prone), then 1 for planted or 0 for the control. Frame zero is the initial load. Later frames in the raw RGBA file are bottom-up.

```sh
echo '122.484 343.067 0 7.70541 -0.06491 2 134.352 341.291 1 1' | \
  build/raids/visibility-survey build/raids/assets/ 4 1280 5 0 1 shot.rgba plants 800
```

To inspect a particular result, use the district and zero-based `target` from [the depth survey](../../design/maps/catalogue/vegetation-depth.csv). This reproduces Highcross target 86 through a 4× lens. It catches a one-pixel gap on Eco. The input comes from the same camera table as the survey, including stance and eye height.

```sh
python3 -B -c 'import sys; sys.path.insert(0,"tools/visibility"); import vegetation as v; print(*list(v.targets(3))[86][2])' | \
  build/raids/visibility-survey build/raids/assets/ 3 1280 0 0 1 target.rgba concealment 800
```

The `probe` line on stderr lists the local sample index, internal width and height, uncovered and planted pixel counts, clear-air sight and guard sight. The output file holds five bottom-up 1280 × 800 RGBA frames. After the loading frame come bare ground without and with the subject, then planted ground without and with the subject. Use frame 2 and frame 4, counting from zero, to compare the same pose. The native client and browser game have no switch for removing foliage.

See [vegetation and sightlines](../../design/maps/VEGETATION.md) for the art, placement rules and measured tradeoffs.

## Collect the four native profiles and paired browser runs

```sh
dir=$(mktemp -d)
for area in 3 4
do
    for profile in a b
    do
        width=1600
        quality=2
        if [ "$profile" = b ]
        then
            width=1920
            quality=5
        fi
        stem="$dir/all$area$profile"
        DC_VISIBILITY_ALLOCATIONS="$stem-alloc.csv" /usr/bin/time -l \
          build/raids/visibility-survey build/raids/assets/ "$area" "$width" "$quality" \
          -30000 1 - default >"$stem.csv" 2>"$stem.log"
    done
done
node tools/visibility/browser.cjs "$BEFORE_PLAY_DIR" > "$dir/webbefore.jsonl"
node tools/visibility/browser.cjs docs/play > "$dir/webafter.jsonl"
python3 -B tools/visibility/report.py "$dir" "$dir/report"
```

Set `BEFORE_PLAY_DIR` to a matching earlier browser distribution including the old shaders, manifest, runtime and maps. The browser test runs Chrome from Playwright using the project's site dependencies. It loads a fresh temporary profile over loopback for each large map and requires hardware acceleration for a meaningful comparison. The native command uses macOS time for peak resident memory. On platforms without it use the executable directly and keep the stderr log.

## Design and limits

* The Studio exporter only shares complete, undeformed copies with identical final finishes. The district file retains the original spatial ranges and a separate table for props and transforms. The surface and transform tail follows the geometry. Compressed geometry pages can be decoded individually from the existing download.
* Dynamic gates, broken panes and shutters leave their openings available to the eye. The facade test first rejects entire enclosed groups, then checks individual props. Static opaque panels also contribute to a conservative low-resolution depth buffer rebuilt for the current eye. Empty regions, partially covered samples and ambiguous near-plane cases stay visible. The same decisions feed matching eye passes. Shadow casters, loot, actors and AI keep their own tests.
* Each 384 KiB page holds 8,192 triangles. The client plans around the eye in all directions and warms a limited number ahead of movement. Menu and spawn views get extra preparation. A miss is served synchronously before drawing. The page cache limits the static GPU buffer, while compressed assets, load-time decompression and CPU lookup structures have their own costs.
* Compare draws and triangles alongside timings. Chrome intervals are display paced. Per-frame work through GPU completion and the allocation snapshot are measured separately on native.

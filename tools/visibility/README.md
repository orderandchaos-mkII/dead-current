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

The first run includes rapid turns, street cameras, openings, stairs, windows and gates in three positions on all five maps. The second forces the two largest maps into 32 cache slots. The third walks the same paths in both modes. The comparison checks the camera log and every RGB channel. Temporary captures are kept for one district at a time. A difference of one 8-bit code is allowed for raster rounding. Use `--tolerance 0` to insist on exact equality.

On the M2 Max the 26 December run had 470/471 exact static views against unculled and 469/471 against reference. The forced cache matched 193/195. The walks matched 801/802 including the loads, with all 800 gameplay samples exact. Maximum difference was one code in each comparison. These tests compare the same exported geometry and cannot detect a bad conversion shared by all modes. Run the field geometry and stock tests as well.

## Inspect a run

```sh
build/raids/visibility-survey build/raids/assets/ 3 384 2 0 4 - default
```

Arguments are the asset directory with trailing slash, district index, width at 16:9, quality (2 High or 5 Ultra), ticks, stride, RGBA path or `-`, and mode. Zero ticks selects static cameras, positive ticks sample a deterministic path and negative ticks play a full raid up to the absolute limit at stride 1. A full raid includes simulation, HUD, GPU completion and the audio mix. Use a release build and leave the machine idle while timing.

| Mode | Difference from default |
| --- | --- |
| default | 512-triangle ranges, current-frame depth and facade openings, 256 cache slots |
| unculled | Disable facade and hierarchical depth tests. Frustum and range tests remain active |
| reference | As unculled, with fully resident geometry and individual prop draws |
| resident | Keep all static geometry on the GPU |
| stress | Limit the cache to 32 slots |
| hiz, portals | Keep only the named occlusion method |
| always | Skip the coverage threshold for depth |
| coarse, fine | Set the range target to 1,024 or 256 triangles |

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

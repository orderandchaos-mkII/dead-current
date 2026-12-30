# Reproduce the atmosphere study

[Open the review](../../design/atmosphere/index.html) from disk in a browser with H.264 support. [Design notes](../../design/atmosphere/README.md) explain the visual choices and which systems affect gameplay.

## Local build

Start at the repository root with the [native build dependencies](../../README.md). The probe requires the full districts, a working OpenGL context and an SDL video device. It opens a hidden window, creates local actors and never contacts a raid server.

```sh
cmake -S . -B build/raids -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DDC_HIGHCROSS=ON -DDC_BLACKPINE=ON -DDC_DISTRICT_TRIAL=OFF
cmake --build build/raids --parallel 4
cmake --build build/raids --target atmosphere-probe
ctest --test-dir build/raids --output-on-failure
node tools/atmosphere/litter.cjs --check
python3 -B tools/atmosphere/foley.py --check
```

The last two commands compare the checked-in banks with their sources. CTest also runs these as `litter-atlas` and `tin-foley` when the interpreters are present. To deliberately regenerate a bank, run its command without `--check` and rebuild. [litter.cjs](litter.cjs) bakes 40 small layers using local artwork and seeded wear. [foley.py](foley.py) cuts one original 48 kHz mono recording into a short impact and a longer rolling sound. The mixer handles positioning and speed changes.

On macOS the [runtime resource list](../runtime-assets.cmake) checks both banks against the source bytes during packaging. To exercise the mixer against the actual Finder bundle, run the following after building the tests.

```sh
cmake --build build/raids --target mac-app
build/raids/atmosphere-tests "build/raids/Dead Current.app/Contents/Resources/assets/"
```

### One shot

```sh
build/raids/atmosphere-probe build/raids/assets/ sidearm 31 1600 2 450 384 -
```

After the trailing slash on the asset path, supply a camera name, layer mask, width at 16:9, quality (2 Medium, 5 High, 6 Ultra, 7 Cinematic), tick count, scatter budget and output mode. A dash prints CSV. The `pipe` mode sends bottom-up RGBA frames to stdout. The capture tool holds the weather and camera route repeatable and schedules a single discharge and a burst in the firing views. A normal raid uses its own weather and actors.

| Mask bit | Layer | Test cameras |
| --- | --- | --- |
| 1 | Near-ground mist | `grocer`, `shutter`, `awning`, `upstairs` |
| 2 | Wake displacement, requires mist | `road` |
| 4 | Street litter, leaves, dust and tin | `door`, `forest`, `shop`, `standing`, `paper` |
| 8 | Muzzle and ejection gas | `road`, `street`, `witness` |
| 16 | Visor water | `sidearm`, `dayrain`, `drysky`, `coverrain` |

The combined mask is 31. Zero keeps the same scene, rain, distance fog and weapon flash while disabling these five additions. For a calm take, prefix a camera name with `still-`. The game checks shelter and rainfall to decide when to add drops. `drysky` starts ten seconds before a weather change and `coverrain` walks backwards into an awning. The wet flag stays set through the last bead and its trail.

The table gives zero-based simulation frames at 60 Hz. Repeat the command above with the camera name and frame count in each row. Read the `rain`, `covered` and `wet` columns. A visor starts dry at spawn. Once the first drop arrived in these tests the wet flag stayed set until the indicated frame. Each drop loses water independently.

| Camera | Frames | First wet | Incoming water stops | First dry after rain | Time to clear |
| --- | ---: | ---: | --- | ---: | ---: |
| dayrain | 960 | 4 | Rain continues | — | — |
| drysky | 3,360 | 1 | 599, rain below 0.002 | 1,776 | 19.62 s |
| coverrain | 3,360 | 4 | 372, under cover | 1,620 | 20.80 s |

### Make a new take

[reel.py](reel.py) renders in Ultra at 1920 × 1080, 60 ticks per second. It needs FFmpeg with libx264, AAC and the drawtext filter for the drying comparison. Pass `--ffmpeg /path/to/ffmpeg` when FFmpeg is outside PATH. Run one command for the main film or choose an optional study. Output defaults to `design/atmosphere`. Use `--dest` to keep experiments separate.

```sh
python3 -B tools/atmosphere/reel.py
python3 -B tools/atmosphere/reel.py --field
python3 -B tools/atmosphere/reel.py --prints
python3 -B tools/atmosphere/reel.py --rooms
python3 -B tools/atmosphere/reel.py --doorways
python3 -B tools/atmosphere/reel.py --gun-study
python3 -B tools/atmosphere/reel.py --visor
python3 -B tools/atmosphere/reel.py --drying
python3 -B tools/atmosphere/reel.py --sidearm
node tools/atmosphere/check.cjs
```

The film and close-ups use in-engine sound. The drying view is silent at triple speed. The eight interactive clips store two views in one 1152 × 1296 video at 30 fps. The canvas crops both halves from a single decoded frame to show the same tick at half speed. Full-frame captures go directly to the encoder. Uncompressed pairs live only in the temporary directory. Historical comparisons with earlier revisions are separate edits.

The page check uses Chrome and the Playwright installation under `tools/site`. It opens the local review at 1440 × 960 and 390 × 844, checks links and images, tests reduced motion, seeks every clip to the last frame and checks the chapter and divider controls.

## Regression tests

- [Wardrobe](../../tests/wardrobe.cpp) projects the actual sleeve end triangles against the fixed vertical weapon projection. The arm must leave the screen before its end cap becomes visible. The hand stays attached to the grip. [Pistol comparison](../../design/atmosphere/sleeves.jpg) · [Five viewports](../../design/atmosphere/sleeve-aspects.png).
- [Field stock](../../tests/field-stock.cpp) compares the moving gate panels and lifting shutters to their closed rest coordinates. [Atmosphere](../../tests/atmosphere.cpp) checks clearances, wake and inlet behaviour, visor coverage and drying, particle scale, smoke and can audio. [Storm](../../tests/storm.cpp) covers the distant fog shared by detection and rendering.
- The private browser check follows a patch of wear through a full gate cycle. In the 1600 × 900 capture the patch moved 30, 107, 166 and 187 pixels, then returned through 166, 107, 30 and 0. A separate continuous rain take checks 420 frames and five canvas sizes, including 3192 × 1742. Two rows 0.5% and 4.5% up from the bottom detect the leading edge of the pearl sleeve in the fixed Blackpine pistol pose. At 3192 × 1742 the edge moved 118 pixels horizontally between those rows. The original fault left it almost vertical. [Measured offsets and lens coverage](../../design/atmosphere/surfaces.json). The browser exports for these cameras and counters exist only in the private build.

```sh
python3 -B tools/wasm/build.py --atmosphere-test
node tools/visibility/browser.cjs build/atmosphere-web/play surfaces
```

Set `DC_STUDY_SHOTS` to an existing directory to save the browser crops or page screenshots. The browser harness listens on loopback and uses a fresh in-memory profile. For the normal site build use `python3 -B tools/wasm/build.py` and verify with `node tests/wasm.cjs`.

## Measure the frame cost

The archived High and Ultra measurements below predate the six presets. They used the previous 1600 and 1920 width limits. Rerun the profile for current costs on your hardware.

Run the browser and native checks separately with no other graphics work. The measurements below come from an Apple M2 Max. They cover two repeatable routes on one machine and cannot predict a full raid on a different GPU.

```sh
out=$(mktemp -d)
python3 -B tools/atmosphere/profile.py "$out" --runs 3
for mask in 31 0 0 31
do
    node tools/visibility/browser.cjs build/atmosphere-web/play "$mask" >> "$out/browser.jsonl"
done
```

[Native results](../../design/atmosphere/atmosphere.csv) time `render` through `glFinish`, including CPU submission and GPU completion. The test excludes actor simulation, audio mixing, video capture, display refresh and presentation. It rotates the order of the cases, discards 45 of 450 frames per run, and records 1,215 measured frames per case. Each delta is the median of the three paired differences in median render time. The 128-site and 512-site rows are probes of scatter cost. The combined run uses the game’s 384-site High and Ultra setting.

| Camera | Quality | Baseline median | All layers median | Paired median change | Paired range | p95 with all layers | Over 16.67 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Blackpine road | High | 5.65 ms | 6.55 ms | +0.79 ms | +0.72 to +0.95 ms | 7.84 ms | 0 / 1,215 |
| Highcross rain | High | 6.02 ms | 7.31 ms | +2.04 ms | +0.77 to +3.07 ms | 11.99 ms | 1 / 1,215 |
| Blackpine road | Ultra | 8.29 ms | 9.19 ms | +0.92 ms | +0.67 to +1.04 ms | 11.62 ms | 0 / 1,215 |
| Highcross rain | Ultra | 7.54 ms | 8.45 ms | +0.71 ms | +0.68 to +1.17 ms | 9.72 ms | 0 / 1,215 |

Each camera exercises a different mix. Blackpine includes the Hollow crossing the mist. Highcross includes head-on rain on the visor. The paired change uses the median within each repetition, so it can differ from subtracting the two pooled medians. Short runs vary with system load. Compare the ranges before drawing conclusions about one layer.

[Chrome results](../../design/atmosphere/webgl.csv) use WebGL 2 through ANGLE Metal at 1600 × 900 High. Two runs per mask and map each keep 645 of 720 frames. The intervals measure animation frame cadence. The step column includes simulation, drawing commands and mixing 800 audio samples. It does not wait for GPU completion. The browser routes use normal raid weather and equipment. Use the dedicated surface check to exercise the wet lens directly.

| Chrome 159 | Mean Hz, both runs | p95 interval, effects on | p95 step and mix, off | p95 step and mix, on | Extra draws per frame | Extra triangles per frame |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Highcross | 60.0 | 16.8 ms | 3.9–4.0 ms | 3.3–4.2 ms | 1.30 | 3,177 |
| Blackpine Works | 60.0 | 16.7 ms | 3.1–3.6 ms | 3.5–4.2 ms | 1.24 | 1,676 |

The two enabled runs bracket the two disabled runs. The spread in step times overlaps. The stable result is a 60 Hz cadence in this test. The native measurements isolate the render cost more closely.

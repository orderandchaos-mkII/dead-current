# Native raid frame pacing

A 40 FPS cap gives a 25 ms budget. We measured the two districts at 1280 × 800 on an Apple M2 Max with 32 GB of shared memory. These are Mac measurements. Steam Deck performance, battery life and physical display timing still need hardware checks.

## What changed

* Native raids use a version of the scene shader without fragment discard when nothing in view needs it. Early depth rejection can save expensive lighting on hidden surfaces. A visible plot marking, a prop with a cutout or an active Echo selects the general shader before any scene uniforms are set. WebGL keeps the general program.
* The lamp shadow atlas retains fixed geometry through a flicker at the same position. A change of district, resolution or bulb position invalidates that tile. Moving actors still cast every lit frame.
* Small previews share a dedicated 144 × 144 colour and depth buffer, about 162 KiB on this GPU. The wardrobe uses the live pose and fitted equipment, with a short shader for supported clothing materials. Standing head crops omit offscreen legs. Full outfits and unsupported materials keep their normal paths.
* A capped foreground raid sleeps through the long part of the wait, checks the clock again and uses SDL's precise delay for at most the last 4 ms. The last wait can briefly spin. The uncapped option, unfocused windows and the lobby keep their previous waiting behaviour.

## The 40 FPS limiter

The same native replay was run with each wait method, using a hidden SDL window, swap interval zero and a GPU completion fence. Both maps produced 1,211 play frames and 189 menu frames after warm-up. The rows show the median and 95th percentile of elapsed milliseconds including the swap and wait. A late frame skips its wait.

| View | Ordinary wait | Precise final wait |
| --- | ---: | ---: |
| Highcross play | 26.009 / 26.017 | 25.001 / 25.005 |
| Blackpine play | 26.010 / 26.019 | 25.001 / 25.005 |
| Highcross inventory | 25.627 / 26.017 | 25.001 / 27.081 |
| Blackpine inventory | 26.010 / 26.018 | 25.001 / 25.004 |

Highcross inventory still had slow frames. The limiter can recover scheduling oversleep only when the work finishes early. In a separate 230-wait test, process CPU time averaged 0.155 ms per wait with the 4 ms tail and 0.012 ms with the ordinary wait.

A final 1,440-step check of the release candidate used Cinematic at 1× and `DC_SURVEY_CAP=40`. The median was 25.001 ms and p95 was 25.002 ms during play on both routes. Highcross inventory p95 was 25.985 ms and Blackpine inventory p95 was 25.001 ms.

## Rendering headroom

The original renderer at `9994f8d3` and this version took turns in blocks of 120 steps, reversing order each block. Both replayed the same camera, AI, inputs, HUD and audio mix, with matching camera logs and occlusion counts. Each frame waited for GPU completion. The table excludes the load, steps 1 to 40, inventory, the frame limiter and display swap. Frame times are in milliseconds. Percentiles use nearest rank and the last column counts play frames strictly over 25 ms.

Long runs reached the end of the Highcross route at 195 m with nine shots and one search, and 218 m in Blackpine Works with two searches. Low, Ultra and standard Cinematic used the first 1,440 steps. Compare each row with its own baseline. Supersampling follows the preset except in the two 1× Cinematic rows.

| Preset | District | Frames | Previous median / p95 / p99 | New median / p95 / p99 | Over 25 ms |
| --- | --- | ---: | ---: | ---: | ---: |
| Eco | Highcross | 2,833 | 8.43 / 13.48 / 16.69 | 9.55 / 12.49 / 15.94 | 9 → 4 |
| Eco | Blackpine | 3,371 | 10.43 / 15.12 / 17.62 | 9.45 / 12.41 / 14.77 | 10 → 5 |
| Low | Highcross | 1,211 | 10.25 / 16.69 / 19.17 | 10.26 / 13.98 / 18.41 | 3 → 0 |
| Low | Blackpine | 1,211 | 9.47 / 15.69 / 18.15 | 8.60 / 12.31 / 14.35 | 3 → 2 |
| Medium | Highcross | 2,833 | 14.01 / 20.76 / 25.72 | 11.00 / 17.48 / 21.34 | 34 → 13 |
| Medium | Blackpine | 3,371 | 14.55 / 20.89 / 24.35 | 11.85 / 18.24 / 21.13 | 28 → 8 |
| High | Highcross | 2,833 | 15.30 / 22.20 / 27.14 | 11.56 / 17.83 / 21.00 | 50 → 15 |
| High | Blackpine | 3,371 | 15.46 / 20.92 / 24.37 | 12.63 / 18.83 / 21.87 | 27 → 13 |
| Ultra | Highcross | 1,211 | 16.79 / 22.71 / 27.42 | 14.89 / 20.80 / 25.27 | 25 → 13 |
| Ultra | Blackpine | 1,211 | 16.61 / 22.08 / 25.85 | 15.89 / 21.25 / 24.34 | 16 → 7 |
| Cinematic 1× | Highcross | 2,833 | 15.88 / 22.59 / 26.96 | 13.13 / 19.42 / 23.78 | 62 → 22 |
| Cinematic 1× | Blackpine | 3,371 | 16.89 / 23.89 / 28.13 | 15.05 / 22.16 / 25.58 | 104 → 44 |
| Cinematic | Highcross | 1,211 | 17.95 / 25.20 / 34.54 | 15.98 / 22.89 / 32.36 | 65 → 39 |
| Cinematic | Blackpine | 1,211 | 18.97 / 23.60 / 25.71 | 17.35 / 21.95 / 24.67 | 22 → 12 |

With Cinematic at 1×, the two routes together went from 166 to 66 play frames over budget out of 6,204. Blackpine’s first Medium recording was interrupted for 236 seconds. The row uses a full rerun.

Highcross Eco had a slower median on the first pass. Two more runs, one starting with the new build and one starting with the old, measured 8.20 → 7.82 ms and 8.76 → 8.30 ms. Across the three runs the p95 moved from 13.42 to 11.54 ms. Treat the median result as inconclusive.

### Inventory during the raid

The same replays include time in the bag and loot screens. The underlying simulation keeps running. Highcross at 1.5× remains the most expensive inventory case. Its p99 went up despite fewer misses overall.

| Preset | District | Frames | Previous median / p95 / p99 | New median / p95 / p99 | Over 25 ms |
| --- | --- | ---: | ---: | ---: | ---: |
| Eco | Highcross | 190 | 10.85 / 17.17 / 18.61 | 10.63 / 15.87 / 19.94 | 0 → 0 |
| Eco | Blackpine | 189 | 11.86 / 16.01 / 20.32 | 9.70 / 11.87 / 14.03 | 1 → 0 |
| Low | Highcross | 189 | 14.13 / 21.27 / 24.27 | 11.75 / 18.37 / 20.86 | 1 → 1 |
| Low | Blackpine | 189 | 9.84 / 15.05 / 20.58 | 9.17 / 12.04 / 15.59 | 0 → 0 |
| Medium | Highcross | 190 | 16.69 / 23.91 / 26.84 | 14.34 / 21.30 / 28.72 | 5 → 3 |
| Medium | Blackpine | 189 | 14.26 / 21.87 / 25.88 | 11.46 / 17.35 / 18.95 | 4 → 1 |
| High | Highcross | 190 | 17.95 / 22.38 / 24.08 | 15.45 / 21.10 / 26.14 | 1 → 2 |
| High | Blackpine | 189 | 16.39 / 21.85 / 24.89 | 11.28 / 17.85 / 20.37 | 1 → 1 |
| Ultra | Highcross | 189 | 20.10 / 26.07 / 30.51 | 16.24 / 23.99 / 32.02 | 13 → 6 |
| Ultra | Blackpine | 189 | 17.64 / 23.41 / 27.84 | 15.18 / 21.64 / 23.85 | 7 → 1 |
| Cinematic 1× | Highcross | 190 | 17.20 / 23.18 / 26.21 | 15.40 / 21.87 / 25.19 | 4 → 2 |
| Cinematic 1× | Blackpine | 189 | 15.90 / 21.61 / 25.09 | 13.54 / 20.61 / 23.25 | 2 → 1 |
| Cinematic | Highcross | 189 | 27.68 / 33.78 / 37.54 | 23.14 / 31.04 / 40.65 | 144 → 56 |
| Cinematic | Blackpine | 189 | 19.45 / 24.93 / 26.52 | 16.30 / 21.45 / 27.44 | 9 → 4 |

## Combat and shadows

Separate instrumented runs recorded 39 fixed sky, 16 overhead lamp, 8 street lamp and 4,797 live tile draws during play in Highcross. Blackpine recorded 54, 17, 13 and 6,133 respectively. Compared with the same renderer before the lamp cache change, Blackpine saved a fixed redraw on steps 665 and 2,391. Both still drew two moving shadow tiles. The live tile counts matched frame by frame on both maps.

All nine Highcross trigger frames finished within 25 ms in this trace. The Blackpine runner never fired. The eight slowest play frames in each trace spent most of their time waiting for GPU completion and had no fixed shadow redraw. This sample offers little reason to slow down updates to moving shadows. Use a longer fight before estimating a combat budget.

## Measuring the cost of weather

Using Cinematic at 1×, the film probe sampled every 20th step of 1,200 for three settled daytime weather fronts. It alternated full draws with draws omitting one effect, using the same scene, depth, mipmaps and camera. RGB readback was outside the timed section. Restoring the effect reproduced the full RGBA frame at every probe. The figures are medians over samples where the effect changed visible pixels.

| District and weather | Effect | Visible samples | Image area changed | Time saved by omission |
| --- | --- | ---: | ---: | ---: |
| Highcross rain | Ground mist | 60/60 | 31.28% | 0.453 ms |
| Blackpine rain | Ground mist | 60/60 | 30.36% | 0.490 ms |
| Highcross rain | Wet reflections | 50/60 | 2.39% | 0.046 ms |
| Blackpine sun | Daylight shafts | 39/60 | 17.63% | 0.196 ms |

The reflection delta was close to measurement noise. Shafts can cost time even when they contribute no visible light. These estimates cover the final filter only. They exclude weather simulation, mist field preparation, shadow maps and particles. Both maps retain the original weather effects.

## Visual checks

At Medium and Cinematic, 1,230 comparisons against unculled, fully resident reference and small-cache renders gave 1,215 exact RGB matches. The other 15 differed by at most one 8-bit step. In motion, all 182 additional Cinematic comparisons against the unculled control matched exactly.

A stricter shader comparison forced the complete fragment program on the same 205 Cinematic cameras at 512 × 288 output. All 68,014,080 internal depth samples matched. Five Blackpine mask samples differed by one step, all near the water codes. Of 30,228,480 output pixels, 1,672 changed, including seven single pixels in Highcross beyond the usual one-step RGB tolerance. The largest channel difference was 10/255. The optional forced-program RGB comparison therefore fails at the default threshold on this GPU. The ordinary visibility comparisons above use the same program selection rules in both runs. Another 182 samples in motion gave 60,383,232 matching depths and three one-step mask differences.

In 36 preview captures, the largest change was one lower-right edge pixel on three Eco frames. The separate target clears that pixel instead of sampling the previous scene. All other preview differences were within three steps per channel.

See [replay and profiling commands](../../tools/visibility/README.md) for the offline tools. Use an ordinary uncapped replay for end-to-end timings. Timer queries, readback and additional fences can change GPU scheduling.

# Graphics budget for the next district

[Budget view](index.html#budget) · [Native replays](visibility.csv) · [Chrome runs](webgl-visibility.csv) · [Live allocations](graphics-allocations.csv) · [Repeat the tests](../../../tools/visibility/README.md)

See the [vegetation study](../VEGETATION.md) for the current planting totals, matched sightlines and native frame times for all six presets. The figures below describe earlier builds. Test routes and machine load varied between sessions. Use the [paired camera runs](../VEGETATION.md#dense-planting-at-1280--800) to estimate the cost of drawing vegetation.

## District geometry before planting

The [catalogue](README.md) reads the two packed district meshes. The remaining counts use the 5,592,405 triangle export limit. They describe storage capacity. Frame time depends on the camera, visible instances, shadows and overdraw.

| District | Packed V16 triangles | Remaining | Batches | Shared meshes | Placements |
| --- | ---: | ---: | ---: | ---: | ---: |
| Highcross | 4,414,786 | 1,177,619 | 1,438 | 101 | 2,894 |
| Blackpine Works | 4,221,305 | 1,371,100 | 1,360 | 117 | 2,457 |

The [tree revision](../../../art/streets/README.md#editing-the-street-trees) removed the separate near-camera leaves, needles and bark from High, Ultra and Cinematic. The new street trees saved 1,448 packed triangles in Highcross. The tapered trunks and fuller crowns added 153,855 in Blackpine and increased its compressed download by 2.76 MiB. Both districts kept their existing placements. The packed counts exclude geometry generated per frame, including the old foliage layer.

The [street lighting revision](../LIGHTING.md) added 8,648 packed triangles in Highcross and 4,821 in Blackpine. The totals above include both revisions. For current militia timing, crowd sizes and route samples, use [the district trials](../RAID-FLOW.md#first-contact). The historical baseline below predates the current geometry and 8–15 second arrival window.

## Handheld resolution

The [six presets](../../../README.md#rendering) were measured on 30 December 2026 before planting at 1280 × 800 using the native OpenGL release build on a 32 GB Apple M2 Max. The 40 FPS target gives each frame 25 ms. A Steam Deck still needs a hardware run.

Each range shows the two observed p95 times, one from each pass. The second pass reversed the preset order within each district. Compare the [frame and allocation results](graphics-presets.csv) with the [repeatable survey](../../../tools/visibility/README.md#check-handheld-dimensions-and-browser-switching).

| Preset | Internal scene | Highcross p95, ms | Blackpine p95, ms | Highcross MiB | Blackpine MiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| Eco | 768 × 480 | 8.99–9.07 | 8.90–9.66 | 324.7 | 326.6 |
| Low | 960 × 600 | 8.87–8.98 | 9.06–9.71 | 327.0 | 328.9 |
| Medium | 1280 × 800 | 9.68–9.83 | 9.92–10.57 | 335.5 | 337.4 |
| High | 1280 × 800 | 10.00–10.14 | 10.05–10.71 | 343.0 | 345.0 |
| Ultra | 1422 × 888 | 11.75–11.86 | 11.35–11.75 | 348.9 | 350.8 |
| Cinematic | 1920 × 1200 | 16.66–18.07 | 16.95–17.96 | 366.9 | 368.9 |

The paths matched frame for frame across presets. Highcross covered 191 m, one search and nine shots. Blackpine covered 214 m, two searches and six shots. The 74,220 timed gameplay frames include simulation, rendering through GPU completion, HUD and audio mixing. The first 40 frames and inventory visits are excluded. Timing varied between passes, so a difference of a fraction of a millisecond is inconclusive.

At 1280 × 800, High keeps the Medium scene resolution. It spends about 7.5 MiB more on detailed floors, larger shadows and the street light depth atlas. Ultra and Cinematic also increase the colour and depth buffers. The MiB columns describe tracked GL data after loading the district map. They exclude driver padding, swapchain, CPU geometry and transient weather buffers.

High had 0 of 12,370 gameplay frames over 25 ms. Cinematic had 189 of 12,370 gameplay frames over 25 ms. The 95th percentile can hide short stalls, especially at the larger internal resolution.

The Cinematic visibility check matched all 195 static frames against each of the unculled, fully resident and 32-slot cache runs. Both moving passes also matched all 182 sampled frames with occlusion disabled. These checks compare the same camera within one preset. Added detail intentionally changes the image between presets.

### Earlier comparison of Medium shaders

Before the street lighting revision, a separate check used a single build at Medium, exchanging only `scene.frag` and `tape.frag` with the pair from `e1fb9391`. Each pair ran twice for 1,800 ticks per district, alternating which pair went first. That yielded 3,142 timed gameplay frames per pair in each district.

| District | Previous median, ms | Revised median, ms | Previous p95, ms | Revised p95, ms |
| --- | ---: | ---: | ---: | ---: |
| Highcross | 6.92 | 6.95 | 9.68 | 9.44 |
| Blackpine Works | 7.49 | 7.58 | 9.42 | 9.51 |

The median shifted by less than 0.1 ms in each district. These shorter runs cover only the opening routes and isolate the two shader files. They cannot establish a whole-game speed change or predict another GPU’s performance.

## Rendering baseline

Measured on 26 December 2026 using the local release build on top of `b5acc90`. The [project targets](../../../RESEARCH.md) are 60 Hz at 1600 × 900, a 16.7 ms 95th percentile frame time, 512 MiB in tracked graphics allocations and 2 GiB native resident memory.

**Both large districts can now accommodate over a million additional V16 triangles.** The most immediate constraint for new art is the full wall texture array. Another constraint is how much of the district can be seen down a single avenue.

| District | Packed V16 triangles | Left to limit | Static batches | Shared meshes | Placements | High total | Ultra total |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Highcross | 4,191,629 | 1,400,776 | 1,326 | 83 | 2,743 | 331.09 MiB | 346.86 MiB |
| Blackpine Works | 3,732,451 | 1,859,954 | 1,209 | 96 | 2,453 | 332.79 MiB | 348.56 MiB |

The [V16 exporter](../../../tools/studio-rs/src/game_export.rs) uses float draw offsets and permits up to 4,096 batches and 5,592,405 triangles including one sky triangle. Each unindexed V16 triangle costs 48 bytes. The [shared mesh pass](../../../tools/studio-rs/src/instances.rs) stores matching models separately. A source vertex uses 24 bytes and each placement uses 32 bytes. Collision, loot and traversal data remain individual.

| District | Previous V16 triangles | Previous buffer | New cache | Shared vertices and transforms¹ | Previous High total |
| --- | ---: | ---: | ---: | ---: | ---: |
| Highcross | 5,454,949 | 249.71 MiB | 96 MiB | 3.80 MiB | 481.09 MiB |
| Blackpine Works | 5,397,878 | 247.10 MiB | 96 MiB | 5.30 MiB | 478.66 MiB |

¹ These figures include all placement records on the CPU. Only visible transforms stream to the GPU. The allocation snapshot records the buffers at the time the map screen opened.

The [earlier allocation survey](graphics-before.csv) used fully resident geometry. The new cache preloads nearby pages and acquires missing ones synchronously. In these replays both maps had **zero** synchronous misses after preparation, including the return to the menu. Fast jumps, new routes and smaller caches can still miss. The new memory figures cover the GPU payload. Loading still decompresses the district and builds CPU indexes.

The two larger maps share a fully occupied 256-layer `wallInk` array. Twenty layers supply common finishes and interior art. Highcross has 145 layers and Blackpine has 91. At 384 × 384 with RGB8 mip levels this occupies 144 MiB on either map. That is the size of the current array. A district-specific array would need remapping and testing for cross-district references, including indirect shader lookups.

The [browser manifest](../../../docs/play/manifest.json) totals 246,482,759 bytes after the atmosphere pass, up 2,009,366 bytes from the visibility survey. The three smaller district meshes and map images account for 43,972,211 bytes before any repack. Only the current district mesh is uploaded. Removing those downloads leaves the geometry limits and the common texture allocations unchanged.

The [atmosphere measurements](../../../tools/atmosphere/README.md) use separate runs. A shared RGBA8 scrap array adds 3.33 MiB including mip levels. The 800 × 450 visor height map takes 360,000 bytes when allocated. The local fog field takes 128 KiB on native and 64 KiB on WebGL. These figures cover texture contents and exclude allocator overhead, CPU copies and streamed vertices. The replay tables below describe the earlier visibility pass.

## Reusing the smaller maps

One copy of each of the [55 small-map models](index.html#models?scope=small) adds up to 32,936 source triangles, or 1.51 MiB at the current vertex size. That is 2.35% of Highcross’s remaining capacity or 1.77% of Blackpine’s before sharing. The [full list](small-map-assets.csv) also covers 14 building recipes, 18 wall and gate types and eight ground brushes. Their cost depends on how the new district uses them.

The following source counts motivated the sharing pass. The packed cost depends on finish, visibility and how many copies remain intact after export.

| District | Three models to test | Copies | Duplicate source triangles | Equivalent V16 storage |
| --- | --- | ---: | ---: | ---: |
| Highcross | [Bookshelves](index.html#models?item=review:paperbacks) × 269, [office chair](index.html#models?item=prop:office-chair) × 359, [workstation](index.html#models?item=review:type-86) × 447 | 1,075 | 483,930 | 22.15 MiB |
| Blackpine Works | [Truck](index.html#models?item=prop:truck) × 110, [saloon](index.html#models?item=street:saloon-86) × 62, [parts rack](index.html#models?item=prop:parts-rack) × 141 | 313 | 374,876 | 17.16 MiB |

These estimates keep one copy of each source mesh. Actual savings depend on export culling, baked shading, transforms and material variation. A visible instance still costs triangles to draw. Keep the existing spatial culling boundaries and measure the busiest street before extending this to other assets.

## Replays with instancing, visibility and staggered militia

The Apple M2 Max test machine has a 38-core GPU and 32 GB of unified memory. A local release harness used the [Field Notes controller](../../../tools/reel/field-notes/runner.hpp), built with all five districts. Highcross used seed 772 and preset 2 with rain at entry. Blackpine used seed 5119 and preset 1 with clear weather at entry. Both runs included firefights and three searches. The controller reacts to other actors. After the timing change it died at 675 m in Highcross where it had previously extracted after 904 m. It extracted in Blackpine on both builds. Whole-raid timings measure different encounters. The short window around ten seconds gives a closer comparison of the two schedules.

| Map | Preset | Gameplay frames | Median | P95 | P99 | Worst | Frames over 16.67 ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Highcross | High · 1600 × 900 | 12,448 | 5.72 ms | 7.79 ms | 9.49 ms | 30.25 ms | 3 |
| Highcross | Ultra · 1920 × 1080 | 12,448 | 7.20 ms | 9.93 ms | 11.75 ms | 23.52 ms | 4 |
| Blackpine Works | High · 1600 × 900 | 12,140 | 5.49 ms | 7.24 ms | 8.12 ms | 11.95 ms | 0 |
| Blackpine Works | Ultra · 1920 × 1080 | 12,140 | 7.00 ms | 9.49 ms | 10.43 ms | 12.65 ms | 0 |

Seven of 49,176 measured frames ran long, all in Highcross. Peak resident memory stayed below 1,210 MiB. The [prior matched replays](frame-times.csv) are the staggered rows. High P95 was 8.77 and 7.66 ms respectively. Ultra was 9.91 and 9.42 ms. The small increases on Ultra merit a retest before claiming a speedup. P95 submitted triangles fell from 302,331 to 245,062 and 307,111 to 253,378 while P95 draw counts rose from 131 to 156 and 101 to 148 on High.

The [matched Chrome probe](webgl-visibility.csv) on High averaged 60 Hz on both maps before and after. Mean submitted triangles fell from 107,943 to 80,414 in Highcross and from 102,606 to 76,693 in Blackpine. P95 CPU time in the step and mix calls rose from 3.8 to 4.0 ms and 3.4 to 3.7 ms. The short test includes draw counting. Frame intervals are display paced and cannot measure GPU headroom.

Every 60 Hz simulation tick ran the controller, game, presentation, renderer, HUD, `glFinish` and one stereo audio block. The hidden SDL OpenGL 4.1 window ran without display sync. The measured interval covers that work and excludes window presentation and network latency. Percentiles use nearest ranks and omit the first 40 ticks, inventory screens and the end screen. Loading and initial shader work are outside the table. The runs describe this hardware and these routes.

For allocations, the test queried live GL buffer sizes and texture dimensions, channel bits and mip levels in each district after opening the map screen. The CSV includes the live dynamic and HUD buffers, colour and depth targets, shadow texture, art arrays and map image. Driver padding, the default framebuffer and transient storage are outside the payload sum. The final column models a possible cost if all RGB24 textures occupy four bytes per texel. That estimate reaches 400.02 MiB in Highcross and 401.73 MiB in Blackpine on Ultra. Physical GPU use depends on the driver. Resident process memory can overlap graphics pages.

## Earlier experiment isolating militia arrival at ten seconds

On the original build, 51 guards entered Highcross and 50 entered Blackpine on tick 600. Delaying the opening by two seconds in a diagnostic run moved the stall by two seconds. The [new schedule](../../../src/relief.cpp) starts at the same ten-second mark. Each 60 Hz tick admits at most one original guard and one extra circuit guard. The first pass finishes on tick 631, about 0.52 s later. Every arrival still checks occupancy, doors and player sightlines on its own tick. Blocked guards retry two seconds later.

**Longest frame between 9.5 and 11.25 seconds on High at 1600 × 900**

| Map | Native before | Native after | Chrome before | Chrome after | Simulation alone before | Simulation alone after |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Highcross | 30.35 ms | 11.19 ms | 66.7 ms | 16.8 ms | 27.35 ms | 2.05 ms |
| Blackpine Works | 27.57 ms | 6.10 ms | 66.6 ms | 16.8 ms | 24.59 ms | 1.77 ms |

Native measures work through GPU completion. Chrome measures the interval between animation frames. The last two columns time only the game step in separate runs without rendering.

The [browser runs](browser-times.csv) used Chrome 159, WebGL2 through ANGLE Metal, movement, gunfire and audio. Each run lasted 12 seconds with the first 1.25 seconds excluded. Both maps averaged 60.0 Hz after the change. P95 frame intervals were 16.8 ms for Highcross and 16.7 ms for Blackpine. P95 time inside the game step plus mixing fell from 3.4 to 1.5 ms and from 3.1 to 0.9 ms respectively. The Wasm heap reached 345.4 MiB on each. It cannot be added to the graphics payload as a measure of GPU use.

**Checks beyond the first watch.** The changed encounter order exposed stalls during a Hollow replacement and a search for an inaccessible destination. The game now checks occupancy before expensive traces. After 512 expansions, a long [route search](../../../src/navigation.cpp) can rule out a small isolated destination by checking incoming links with the same clearance and door rules. An inconclusive check continues the original search. Across 6,000 route comparisons on all five maps, the old and new searches agreed on success and every corner. Player positions, shot counts and active actor counts matched the staggered build before these two optimisations across 25,426 simulation ticks.

The [district activity test](../../../tests/district-activity.cpp) checks the queue and blocked retries. The [street contact test](../../../tests/street-contact.cpp) covered 48 openings per route, starting from all six insertions. The player followed a route and scanned the street. Each run ended at the first visible and audible contact, raid end or 55 seconds. Tests used the sound propagation calculation to count shots that would reach the player.

| Route | Patrol seen | Militia and rival raiders exchanged fire | Gunfire audible |
| --- | ---: | ---: | ---: |
| Switchyard | 43 | 43 | 43 |
| Breakwater | 48 | 47 | 46 |
| Meridian Ward | 46 | 48 | 48 |
| Highcross | 48 | 44 | 29 |
| Highcross service roads | 10 | 46 | 36 |
| Blackpine Works | 38 | 46 | 27 |
| **All 288 openings** | **233** | **274** | **229** |

The guard count and late relief schedule are unchanged. Individual combat results can change because squadmates join a few ticks apart.

## Earlier six-player checks

The [Highcross party test](../../../tests/highcross.cpp) walks six players from separate starting points for 90 seconds. Each player receives 20 movement updates per second. In this scenario the original fast compression pass produced packets up to 1,378 bytes, above the 1,350-byte target. [The host](../../../src/net.cpp) now retries oversized packets with denser compression, retaining the smaller encoding and all the actor samples.

Four repeats delivered 43,200 updates. Of these, 471 needed a second pass. The largest packet measured 1,349 bytes and every client decoded every update. This tests the movement payload for this route. Unusually dense events can still require fragmentation. Voice, loot contents and transport overhead are separate.

## What to change before increasing density

1. **Measure the busiest sightline.** Instance batches increase draw count. Check both the browser and native devices, including a fast turn at a doorway and a run down the longest street.
2. **Check cache churn.** Log page misses, evictions and long frames. Test lower memory devices before increasing the cache.
3. **Plan texture space early.** Reuse existing sampler layers or share a sheet between several signs. Budget any new layers together with mip levels and render targets.
4. **Recheck slower hardware.** Repeat the opening and a full raid on a lower-power machine. Verify later long-distance patrols as well as the initial watch.

The timing and allocation tables describe this specific build. The catalogue builder refreshes packed map counts, placement counts and art previews. Re-profile after changing a map or renderer before relying on the performance figures.

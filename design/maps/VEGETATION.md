# Vegetation and sightlines

The same grass can hide a prone raider, leave a helmet visible when they crouch and expose their chest when they stand. A scope magnifies the gaps. Dropping to Eco keeps the entire stand, down to the shape, position and bend of each blade.

## Planting the two districts

* **Highcross** has short tufts in pavement seams by trees and walls. Daisies and pink willowherb take root in open verges. Abandoned beds have taller grass and patches of privet. Ivy and autumn creepers climb blank exterior bays beside the shops.
* **Blackpine Works** has broad sweeps of bent grass, sedge and oats along the forest edge. Shade favours ferns and woody thickets. Bracken and moor grass break up the longer slopes and continue through the fence. Keep the haul roads, loading areas and the routes through the trees legible.
* **Both districts** use patches of dark moss in damp seams and pale lichen on stone and bark. The surface shader uses the existing paint grain, exposure and rain. There is no separate transparent surface to flicker against the wall.

The [Studio survey](../../tools/studio-rs/src/undergrowth.rs) samples a jittered point in each half-metre cell against the finished ground triangles. The top surface determines the soil and root height. Areas of shade and overlapping fields of noise determine the mix, tint and size of each colony. Tall plants need soil around the root and a fairly level bed. Positions come from the district export and stay fixed between raids.

Keep doors, entrances, passages, spawn points, extractions, interactive equipment and both ends of a loot search clear. A wall climber needs a whole blank bay. The survey uses the same quantised wall vertices as the game so the service-panel check agrees with the rendered facade. The [district tests](../../tests/streets-detail.cpp) verify the actual exported roots and each large stand's corresponding AI volume.

The woodland used to thin out abruptly five metres past the playable perimeter. The slope also excluded many of the taller, level stands on the playable side. Blackpine now uses lighter, broad sprays on the bank itself. The exporter continues planting up to 88 m beyond the perimeter, within the available terrain. Those distant clumps keep the same roots and wind at every setting. Scenery beyond the playable margin adds no sound or AI volumes.

### Street trees

The [City of London's Public Realm Toolkit, p. 45](https://newsite.cityoflondon.gov.uk/assets/Services-Environment/city-public-realm-toolkit-2024.pdf#page=45) shows a recessed square metal frame with a round opening around the trunk. [Toronto's Green Infrastructure Design Criteria, p. 58](https://www.toronto.ca/wp-content/uploads/2021/09/965f-ecs-specs-gi-design-criteria-manual-Sep2021.pdf#page=58) distinguish flush openings in constrained pedestrian space from raised planting areas where there is room. We adapted those details to the game's mature trees and existing pavements.

The [tree survey](../../tools/studio-rs/src/undergrowth/tree_pits.rs) samples the finished paving under each trunk, at the bark and around the proposed rim. It sizes the opening from the flare of the trunk, aligns squares with the local paving and uses circles across changes of grade. A skirt meets the lower side of a kerb. Neighbouring frames lose their corners before their bands narrow. Ordinary forest trees stay in the ground.

* **Through routes** use weathered iron with radial slots, a growth collar and a narrow stone edge. The face sits just above the paving so the two surfaces never compete for the same depth.
* **Open beds** have a low bevelled kerb, soil and irregular patches of small ferns, grass and flowers. The exposed kerb stands 11.2 cm above the base of the bed. The existing trunk remains the collision obstacle.

The surrounds use the normal street batches and materials. Their top faces also feed the footstep grid. There is no extra per-tree render pass.

| District | Square grates | Round grates | Square raised beds | Round raised beds | Total |
| --- | ---: | ---: | ---: | ---: | ---: |
| Highcross | 1 | 40 | 52 | 4 | 97 |
| Blackpine Works | 10 | 73 | 0 | 122 | 205 |

### Plant inventory

The [bush study](BUSHES.md) covers the references, the difference between an open bush and a rigid border, and how to verify the result in play.

| Shared [models](../../tools/studio-rs/src/undergrowth/art.rs) | Triangles per model | Highcross roots | Blackpine Works roots | AI concealment |
| --- | ---: | ---: | ---: | --- |
| Short tufts and bent grass | 23 / 29 | 7,012 | 31,242 | No |
| Sedge and oats | 277 each | 315 | 2,363 | Yes |
| Ferns | 182 | 357 | 5,166 | No |
| Daisy and willowherb | 104 / 176 | 357 | 1,021 | No |
| Privet and briar | 576 / 585 | 570 | 1,577 | Yes |
| Ivy and creeper | 728 each | 165 | 118 | No |
| Bracken and moor grass | 27 / 18 | 0 | 39,901 | No |
| Hazel and dogwood | 1,012 / 920 | 72 | 275 | Yes |
| **Total** | **15 plant models** | **8,848** | **81,663** | **957 and 4,215 dense stands** |

Of the 957 dense stands in Highcross, 455 are privet growing above the rims of 65 solid hedge beds. They screen sightlines over the walls and stay out of the ground-level sound index. The 347 mature hazel and dogwood bushes across the two maps all have room to enter and at least two clear approaches in the twelve directions tested.

## What stays the same

All six presets draw opaque, two-sided leaves out to the [district draw distance](../../src/district-fog.hpp) of 87 m. The maximum fog visibility is 82 m. An observer can see a lower-resolution edge, but the client never replaces a plant with a transparent sprite or removes a clump based on quality. Plant wind uses the position of the front at the root and the raid clock. Roots hold still while the tips flex. The ink stays attached to the leaf.

For AI, the game traces the line between the two actors' eyes and combines the intervals it crosses inside the dense parts of shrubs and tall grass. Overlaps only count once. Recognition falls with depth and stops at an effective depth of 1.15 m for a prone target, 1.4 m when crouching and 2.1 m when standing. The longest path through a mature crown gets extra weight as the observer gets further away. Within 2.5 m a plant alone cannot hide someone from AI. Solid walls and smoke still count. This is a volume approximation for AI. Players see the actual leaf geometry. The [cover tests](../../tests/world-cover.cpp) also check raised beds, overlapping stands and rays through leaves.

Wild brush offers some resistance but never stops movement, bullets or sound. The game uses the actual chord through a rounded crown to weight recognition at distance. The opening between two crowns remains a clear sightline. A player who fires from concealment can still give away their position. The 65 raised hedge beds on the Highcross frontages have solid walls. They belong to the street geometry.

## Moving through plants

The host [tests the path travelled](../../src/foliage.hpp) against actual stems within reach. The [exporter](../../tools/studio-rs/src/undergrowth/contacts.rs) groups contacts into eight-metre squares. Each contact stores position, radius, height and sound family in four bytes. A 64 KiB index per district lets the simulation check only the squares touched by a movement. Vines, moss and lichen stay silent.

The loudest contact wins when foliage overlaps. Crawling brushes a wider area with longer, lower strokes. Crouch walking is the quietest, ordinary walking sits in between, and a run produces louder, faster hits. The first stroke sounds on entry. Further strokes follow distance travelled in the vegetation, with a short minimum interval. Stopping, leaping over a plant or crossing the floor above it produces no new contacts.

The [sound bank](../../assets/foliage.dca) contains four takes each for grass, stiff stems, leafy fronds and woody brush. The [offline edit](../../tools/atmosphere/vegetation.py) cuts original Sound-generated material into 48 kHz mono clips. Playback uses an independent take sequence and small pitch variations. The host sends the same choice to nearby listeners. A remote stroke stays at the point of contact and uses the footstep system for height, propagation delay, walls and openings. Nearby AI also hear the disturbance through the existing movement noise rules.

The [audio test](../../tests/foliage.cpp) checks both exported maps, tile boundaries, real movement, stance, silence when stopped, multiplayer range and the direction of a sound as the listener turns. It counts 8,228 indexed sound contacts in Highcross and 61,013 in Blackpine Works. Several plants can share one footfall. A dense patch still triggers just one stroke at a time.

At the first 12 m wild bush on each map the test also isolates a single stroke for a militia listener. Crouch walking leaves the guard idle. A sprint by a player or a rival raider sends the guard to investigate the sound without acquiring a visual target. An allied militia member can run through without setting off that response. A live raid also has footsteps, gunfire, other enemies and obstructions, so 12 m is a test position rather than a universal hearing radius.

## Rendering cost

The shared plant meshes add 5,617 source triangles in Highcross and 5,662 in Blackpine Works. The compressed district files grew by 0.70 MiB and 2.83 MiB respectively, including the street tree surrounds. Each root takes 32 bytes on disk before compression. The renderer groups each species into 16 m cells with room for wind movement, then checks the bounds of individual plants in surviving cells. One instanced draw per visible species handles the colour pass. The nearest 6 m of tall growth also write to the existing depth prepass to avoid shading layers of hidden leaves.

The exporter counts every copy of each model, including furniture and other shared props, against a limit of 6,666,666 triangles per district. This is a capacity check for the whole map. The camera only draws nearby visible plants.

| District | New plant triangles across the map | Total shared triangles after expansion | Limit used | Remaining |
| --- | ---: | ---: | ---: | ---: |
| Highcross | 890,826 | 2,371,056 | 35.6% | 4,295,610 |
| Blackpine Works | 4,616,731 | 6,313,416 | 94.7% | 353,250 |

Blackpine is close to the export limit. Use the light bracken and moor grass meshes on distant slopes. If a future prop pass needs more room, saving four triangles per short tuft and twenty per fern would free 201,332 triangles across that district without changing the tall grass or shrubs. Repeat the sightline survey after any such revision.

* **Eco and Low** keep the same geometry, depth and wind. They skip shadow casting from the stands.
* **Medium** adds cached shadows from tall grasses and shrubs.
* **High, Ultra and Cinematic** add finer leaf ink at short range and use the existing preset's lighting, sampling and shadow quality.

The [survey commands](../../tools/visibility/README.md#check-vegetation-at-all-six-presets) repeat the depth and timing checks. The bare-ground switch is restricted to the offline survey executable.

### Dense planting at 1280 × 800

The earlier native OpenGL session tested four close views in each district. The camera pans and the same gust moves through the grass. Each pan plays with plants off, on, on and off. The comparison keeps the same ground shader, moss and lichen throughout. The [10,368 matching frame pairs](catalogue/vegetation-cost.csv) include 864 pairs for each district and preset.

The median increase was 14.5 draws and 81,481 triangles in Highcross and 16 draws and 72,913 triangles in Blackpine. The fractional draw count is the average of the two middle observations. These counts stayed consistent across all six presets. The difference in median render time ranged from 0.75 to 2.62 ms. This is 3.0–10.5% of a 25 ms frame on the test Mac. One run per combination can show the scale of the cost. It cannot reliably rank differences of a fraction of a millisecond. Shading hidden by the plants, shadows and competing work on the GPU can all change the result.

| Preset | Highcross planted p95, ms | Blackpine planted p95, ms |
| --- | ---: | ---: |
| Eco | 23.33 | 23.01 |
| Low | 24.92 | 24.14 |
| Medium | 30.51 | 29.42 |
| High | 30.32 | 31.32 |
| Ultra | 32.89 | 33.95 |
| Cinematic | 38.16 | 39.32 |

### Native raids

For a handheld, try **1280 × 800, Eco, 40 fps**. If pacing is uneven, try the 30 fps cap. Both are estimates for Steam Deck. The test machine was a 32 GB Mac with an M2 Max.

At Eco, 89 of 6,204 gameplay frames (1.4%) exceeded the 25 ms budget for 40 fps in the [earlier session](catalogue/vegetation-raids-earlier.csv). In the [latest session](catalogue/vegetation-raids.csv), 860 frames (13.9%) exceeded it. Only eight Eco frames across both sessions exceeded the 33.3 ms budget for 30 fps.

The Mac changed speed during the second set of raids. Even with the same internal resolution in Highcross, High finished 95% of frames within 11.19 ms while Medium, tested directly afterwards, needed 33.02 ms. The rain crossings also changed speed between sessions on Eco and Low, which both disable ground mist. These samples show the range of observed timings. They cannot establish the cost of the mist fix or rank the presets. Use the paired tests below to compare individual rendering options. Each raid frame includes simulation, HUD, rendering through GPU completion and audio. Display pacing is off.

Paired times are **Highcross / Blackpine Works** in milliseconds. The extra cost is the change in median time in the earlier close views above. The raid columns give the 95th percentile over the full route. The last column counts frames over 25 ms across both maps out of 6,204 per session.

| Preset | Internal scene | Extra planting cost | Latest raid p95 | Earlier raid p95 | Over 25 ms, latest / earlier |
| --- | ---: | ---: | ---: | ---: | ---: |
| Eco | 768 × 480 | 1.18 / 1.27 | 31.27 / 24.91 | 22.68 / 22.63 | 860 / 89 |
| Low | 960 × 600 | 2.48 / 2.48 | 32.17 / 28.54 | 25.88 / 26.31 | 2,004 / 452 |
| Medium | 1280 × 800 | 0.86 / 1.41 | 33.02 / 34.94 | 30.57 / 31.11 | 3,963 / 1,924 |
| High | 1280 × 800 | 0.75 / 2.52 | 11.19 / 35.23 | 31.13 / 31.66 | 2,521 / 2,205 |
| Ultra | 1422 × 888 | 2.62 / 1.01 | 13.54 / 38.72 | 33.48 / 33.82 | 2,869 / 3,312 |
| Cinematic | 1920 × 1200 | 1.24 / 1.61 | 18.80 / 46.63 | 40.09 / 40.82 | 3,341 / 4,826 |

The six presets repeated the same camera path frame for frame within each planted district. The scripted raider covered 195 m in Highcross with one search and nine shots. In Blackpine the raider covered 218 m, searched twice and never fired. Together they yielded 37,224 timed gameplay frames per session after dropping warm-up and inventory visits. Across both raids and rain crossings, camera positions, draw counts, submitted triangle counts, geometry bytes and hidden object counts matched on all 55,854 frame pairs, including loading and turns.

The previous [unplanted build](catalogue/vegetation-baseline.csv) followed the same Highcross route. Blackpine diverged at frame 2,401 and the raider fired 21 shots over 220 m in the old build. The close views above isolate the cost of drawing the planting. Whole-raid results include the different fights and background load.

The additional shared meshes cost 404,424 bytes of GPU storage in Highcross and 407,664 in Blackpine. At the opening camera the transform buffer grew by 64 bytes in each district. The largest tracked allocation total was 369.25 MiB at Cinematic in Blackpine. These are snapshots after loading the map. They omit driver padding, swapchain, CPU data and transient weather buffers.

### Native movement in rain

This test follows a solo raider through the centre of a mature bush on each map. Each crossing includes simulation, the camera, the HUD, the sound mixer and rendering through GPU completion. The routes use the packaged Mac assets. Other actors are disabled. The timer excludes loading, warm-up, turns and display pacing.

The Highcross route includes ground mist. Blackpine uses rain alone. At crawl height, the old mist stopped abruptly across nearby leaves. The [mist shader](../../assets/tape.frag) now fades rays according to camera height and integrates the distance to the leaf from 16 cm onward. Outside the bank it skips the fine noise samples. A separate dense mist run in Blackpine checked the low viewpoint. With mist absent, all 659 Blackpine rain frames after loading matched the earlier build byte for byte.

The [latest passes](catalogue/vegetation-crossings.csv) and [earlier passes](catalogue/vegetation-crossings-earlier.csv) give frame times and contact counts for walking, crouch walking, crawling and sprinting. The raider turns around between passes. Walking and crawling face one direction and the other two passes face the opposite way. Both the viewpoint and the motion change, so these numbers compare presets within a pass. They cannot isolate the cost of a stance.

The 96 passes produced 11,736 movement frames per session. The route, gait and number of brush sounds repeated at every preset and output size. On these particular crossings there were two brush strokes while walking, four while crouch walking, five when crawling and two when sprinting. Each pass came within 3.6 cm of the centre of its bush.

The table gives the 95th percentile in milliseconds for **Highcross / Blackpine Works** over all the movement frames on each route. Slower passages provide more frames. The resolution in the heading is the requested display size. Eco caps the scene at 768 pixels wide and Low at 960 on both outputs.

| Preset | Latest 720p | Earlier 720p | Latest 1080p | Earlier 1080p |
| --- | ---: | ---: | ---: | ---: |
| Eco | 5.82 / 5.63 | 21.56 / 21.87 | 5.32 / 6.16 | 21.49 / 21.95 |
| Low | 7.36 / 6.13 | 22.91 / 23.27 | 5.72 / 6.48 | 22.57 / 22.79 |
| Medium | 8.66 / 8.93 | 28.62 / 27.90 | 11.28 / 10.80 | 32.70 / 32.02 |
| High | 9.08 / 9.08 | 29.77 / 28.45 | 15.40 / 13.61 | 36.90 / 34.73 |
| Ultra | 10.54 / 10.18 | 32.05 / 30.92 | 19.33 / 15.59 | 41.57 / 36.74 |
| Cinematic | 17.04 / 13.64 | 37.42 / 35.04 | 31.03 / 23.63 | 55.98 / 48.61 |

For a 30 fps target in the earlier rain test, High at 720p left more room in both districts than Ultra. Medium at 1080p came close to the 33.3 ms budget. In the latest rain test Cinematic stayed within 33.3 ms at the 95th percentile on both routes at 1080p. These short, quiet crossings leave out fights, indoor transitions and inventory use.

### Sampling and rendering choices

**Settings → Supersampling** starts on. Turn it off to cap Ultra and Cinematic at the output size while keeping their lighting, ink, shadows, filtering and model detail. Both presets remember the same choice. Stems, distant figures and wires can look rougher in motion at 1×. The control is inactive when the scene is already at or below output resolution because of the preset or GPU limit.

The timing trials below predate the menu switch. They changed only the internal scene width cap in a separate release build of the native survey. The shadow atlas retained its original size.

The regular six-preset raid runs took place one after another. To isolate sampling, two copies of the raid each ran 120 ticks at a time while the other waited. They alternated which copy went first. The timer starts after the wait. Both copies follow the same camera, fight and loot sequence. All measured frame pairs match in camera, submitted draws, triangles, hidden objects and geometry allocation. The table shows the 95th percentile in milliseconds at a 1280 × 800 display size. A win means the 1× run had a lower 95th percentile within an interval containing gameplay.

| District | Setting | Internal scene | Preset p95 | Native p95 | Time saved | Intervals won |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Highcross | Cinematic | 1920 × 1200 | 39.18 | 31.53 | 19.5% | 26 of 26 |
| Blackpine Works | Cinematic | 1920 × 1200 | 39.42 | 31.86 | 19.2% | 29 of 29 |
| Highcross | Ultra | 1422 × 888 | 33.13 | 31.30 | 5.5% | 26 of 26 |
| Blackpine Works | Ultra | 1422 × 888 | 33.71 | 31.82 | 5.6% | 29 of 29 |

On Cinematic, 2,511 of 6,204 frames missed the 30 fps budget at the preset resolution and 113 missed it at native 1×. For 40 fps the figures were 5,718 and 3,766. On Ultra, 357 of 6,204 frames missed the 30 fps budget at the preset resolution and 110 missed it at native 1×. For 40 fps the figures were 4,463 and 3,546.

At 1280 × 800, the only allocations that changed in the survey were the scene colour and depth buffers. Native 1× saved 11.39 MiB at Cinematic and 2.12 MiB at Ultra in both districts. These figures exclude driver padding.

The [matched intervals](catalogue/vegetation-sampling-blocks.csv) also give medians and which setting went first. The [sampling comparisons](catalogue/vegetation-sampling.csv) include camera pans across six scenes in each district at a 1920 × 1080 output. Two runs in opposite order with 40 timed frames per view per run gave 480 matched pairs in each district for each trial. The dry pans isolate the renderer. The rain trials include movement and the HUD. The full raids add AI and encounters. These are measurements from this Mac. The absolute timings and the size of each gain may differ on another GPU.

In the clear 1080p pans, native 1× saved 22–27% of Cinematic p95 time and 8–9% on Ultra. Scaling High from 1920 × 1080 down to 1600 × 900 saved 9–11%, at the cost of upscaling the entire scene. The earlier 1080p rain trial saved 31% in Highcross and 27% in Blackpine on Cinematic. The later rain trial saved 43% and 42% respectively. Each comparison used 490 movement frames in Highcross and 488 in Blackpine.

Keep depth prepass distances internal. On High at 1280 × 720 we tested six alternatives to 40 m for district geometry and 6 m for tall plants. All 144 sampled colour and depth comparisons matched byte for byte. The [timing passes](catalogue/vegetation-prepass.csv) showed small, inconsistent gains. Taking plants out to 16 m cut the Highcross p95 by 1.47 ms, while the median in Blackpine rose by 0.41 ms. Skipping both prepasses raised median cost in both districts. There is no consistent reason to change the default or ask players to tune it.

The [native survey](../../tools/visibility/README.md#check-vegetation-at-all-six-presets) repeated the same 192 poses across both districts with supersampling on and off. The [Cinematic pixel counts](catalogue/vegetation-sampling-cover.csv) matched the original trial at both sizes. Guard sight matched in every pair. The last column measures how much the visible share of a silhouette changed in either direction.

| Output | Preset | Fully hidden with sampling on | Stayed hidden at 1× | Largest change in visible area |
| --- | --- | ---: | ---: | ---: |
| 1280 × 800 | Ultra | 41 | 41 | 1.68 percentage points |
| 1280 × 800 | Cinematic | 42 | 42 | 2.29 percentage points |
| 1920 × 1080 | Ultra | 41 | 41 | 1.93 percentage points |
| 1920 × 1080 | Cinematic | 41 | 41 | 2.00 percentage points |

## Sightline results

On 30 December 2026 the native renderer measured 64 fixed sightlines across both districts at 12, 33, 56 and 78 m. Each has a standing, crouching and prone raider at the same position, through all six presets. All 1,152 measurements repeated exactly with the preset order reversed. The hiding places are deliberate choices. These results cannot predict how often a player will be concealed during an ordinary raid.

Each district has two examples per distance in each of four groups. The grass and low shrub cameras look through a root just in front of the target. The wild bush cameras aim at a raider standing on the root itself. The last group includes views past the side of a bush or through several different plants. Mapping the cameras revealed six older approaches where the intended plant had moved. Those views now sit in the last group. The survey checks the other labels against the district's actual plant positions. All 864 original measurements were preserved.

| Median visible share of the uncovered raider | Standing | Crouching | Prone |
| --- | ---: | ---: | ---: |
| Tall grass | 36.56% | 7.70% | 0% |
| Low shrubs | 22.99% | 0.09% | 0% |
| Mature wild bushes | 38.14% | 16.65% | 10.46% |
| Patch edges and mixed cover | 47.98% | 28.93% | 24.17% |

Each [depth comparison](catalogue/vegetation-depth.csv) uses the raider's visible pixels at the preset's real scene resolution with and without the plant geometry. This measures occlusion independently of fog or contrast. At 78 m the target can be difficult to spot even on bare ground.

Of 42 cases with zero visible pixels on Cinematic, 41 remained completely hidden on every setting. The exception was a prone raider at the edge of a bush at 56 m in Highcross, recorded as target 86. Eco resolved one of 259 silhouette pixels. Ultra resolved one of 909. The other four presets returned zero. The widest difference between any two presets was 6.39 percentage points in Highcross and 3.62 in Blackpine. These differences come from sampling the edges of the same foliage at different resolutions.

The survey also placed a guard at the camera after each measurement. Guard sight matched across all six presets. Of the 41 poses hidden at every setting, vegetation broke the guard's sightline in all 31 within recognition range. The other ten were at 78 m, where the atmospheric cutoff already prevented recognition. The guard also lost sight of target 86. Among the 144 poses within range, the 68 that still allowed recognition had a median 34.04% of the silhouette visible on Cinematic. The median for the 76 that broke sight was 2.70%. A visible limb can stick out while the eyes remain obscured, and a guard can catch a glimpse of a head even when the rest of the body is hidden.

The [patrol test](../../tests/street-contact.cpp) separately ran 388 openings on the planted maps. It checks when a moving player could first see militia within 60 m, including glances down side streets. Half of the direct approaches produced a sighting within 25.7 seconds in Highcross and 16.0 seconds in Blackpine. Taking the service roads pushed those medians to 50.4 and 52.8 seconds respectively. These times reflect the whole encounter, including the route and spawn, so they cannot isolate the effect of plants.

| Switching from Cinematic to | Largest gain in visible area, percentage points | Largest gain for a prone raider |
| --- | ---: | ---: |
| Eco | 2.85 | 2.85 |
| Low | 2.41 | 1.95 |
| Medium | 1.69 | 1.44 |
| High | 1.69 | 1.44 |
| Ultra | 1.28 | 0.95 |

At 384 pixels wide, with Cinematic shading, 195 fixed views and 182 movement samples matched renders with culling disabled pixel for pixel. The fixed views also matched with instancing split into individual draws and with a 32-slot geometry cache.

## Browser compatibility

The vegetation update added 4.77 MiB to the browser download, including the game code, shaders, sound bank and both maps. It uses the same instancing path. The colour pass was checked in Chrome on the M2 Max at 1600 × 900, cycling through the presets in both directions with film on and off. At the test starts Highcross submitted 996 plants including 73 dense stands. Blackpine submitted 736 including 68 dense stands. Mesh ranges, materials and every placement matched across settings, including both supersampling choices on Ultra and Cinematic. A second Highcross run with a 2,048-pixel maximum texture size gave the same result.

During development, Ultra's 1,777 × 999 internal buffer let one extra fern into the draw list at the edge of the Blackpine view. The camera now uses the aspect ratio of the output display. The scene, frustum, reflections and mist all use that ratio. Texture sampling still uses the rounded dimensions of the internal image.

### Browser raids at 1600 × 900

The [Chrome runs](catalogue/vegetation-browser.csv) replay 720 ticks of movement, turns and gunfire from each of those starts. Each of the twelve runs uses a fresh page with 75 warm-up ticks and 645 timed frames. Chrome 159 used the Metal backend on a 32 GB Apple M2 Max in a separate session after the native replays. These are display-paced results for a short opening with the new planting enabled.

| Preset | Internal scene | Highcross fps | Blackpine fps | Highcross p95 interval, ms | Blackpine p95 interval, ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| Eco | 768 × 432 | 60.0 | 60.0 | 16.8 | 16.7 |
| Low | 960 × 540 | 60.0 | 60.0 | 16.8 | 16.8 |
| Medium | 1600 × 900 | 55.5 | 53.5 | 33.3 | 33.4 |
| High | 1600 × 900 | 50.9 | 52.0 | 33.4 | 33.4 |
| Ultra | 1777 × 999 | 40.6 | 44.6 | 33.4 | 33.4 |
| Cinematic | 2400 × 1350 | 27.2 | 31.5 | 50.1 | 50.0 |

Low was the highest preset that stayed within the 25 ms target at the 95th percentile on both routes. A 60 Hz browser can deliver a 33 ms interval when it misses one refresh. On Medium the average remained above 53 fps in both districts, but those missed refreshes were frequent enough to show up at the 95th percentile. The 60 fps ceiling also hides how much spare time Eco and Low have.

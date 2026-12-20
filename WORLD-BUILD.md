# Dead Current · Three districts after dark

[Play solo](https://orderandchaos-mkii.github.io/dead-current/play/) · [Field atlas](https://orderandchaos-mkii.github.io/dead-current/atlas/) · [Controls and contracts](README.md#first-raid) · [Build the maps](SITE.md#field-atlas)

The brief was to make three places a raider could learn by sight and sound. Leave a usable way round a wall, put the ammunition where someone would have needed it, and give the player a reason to think twice before crossing a lit street. The setting is a branch of 1986 where the switchboard kept working after the city flooded.

| [Switchyard](https://orderandchaos-mkii.github.io/dead-current/atlas/#map?district=Y) | [Breakwater](https://orderandchaos-mkii.github.io/dead-current/atlas/#map?district=B) | [Meridian Ward](https://orderandchaos-mkii.github.io/dead-current/atlas/#map?district=M) |
|---|---|---|
| ![Tracks and rail buildings](docs/atlas/views/Y-track.webp) | ![Breakwater dock frontage](docs/atlas/views/B-front2.webp) | ![The shopping ward at dusk](docs/atlas/views/M-reverse.webp) |
| Rail and parcel work. Cross the sightline on the tracks or use the yards. | Cold stores, pier and quays. Approach from the working side or the water. | The exchange, press and arcades. Shorter sightlines, more interiors and fewer weapons. |

## What changed

These three plans grew from a comparison of 32 Studio exports. The playable rotation, launcher, host, solo preview and atlas use the same three districts. There is no Classic play option. Fixed-coordinate regression tests still use isolated old scenarios. The native rotation uses a separate save directory. See [save compatibility](README.md#first-raid) before opening an older browser save.

- **Movement.** The player collision diameter is 0.72 m. The minimum free gap for independent walls and buildings is 1.44 m, with 2.16 m preferred. Those dimensions do not apply to deliberate openings or shared masonry. An attached wall must meet a solid face within 25 mm and within 12° of perpendicular. These are the tolerances chosen for this release. The solver trims conflicting runs, protects the approaches to doors and checks circulation around the resulting objects.
- **Dressing.** Work surfaces, seats, storage and yard items follow room use, building faces and available space. A booth comes with its table and a planter with its seat. A failed fit cannot strand half a group in a doorway. The new [low-poly kit](tools/studio-rs/src/fixtures.rs) includes a rubber plant, teak bed, booth, ammunition tin, inspection bench and planted bench.
- **Raid flow.** Each map has three north and three south entries, four named extractions spread along routes and two contracts. Both assigned exits are across the district from the entry. A call or a powered service can add an option. [The field guide](LOOT.md#spoilers--hidden-loot-and-bonus-exits) explains the cues. There are 12 working shutters and two powered gates per map, separate from ordinary openings and fixed boundary details.
- **Militia.** The host keeps the opening watch inactive for the first 600 simulation ticks. At 10 seconds it checks the actual post against every living player, including distance, cover at three heights and both shoulders, current door travel and nearby actors. Positions under 40 m from a player or exposed to view wait another two seconds before retrying. Looking away cannot make someone appear. Rivals and creatures retain their own timing. In a shared raid this is measured from raid start, so a late join does not restart the clock.
- **Light and sound.** Local light follows fixtures, including fluorescent strips, signs and faulty electrics. Flicker, the starter and electrical arcs use a shared clock. The six [ElevenLabs sound effects](https://elevenlabs.io/docs/overview/capabilities/sound-effects) cover leaves, wind in gaps, water against the dock, rain on a roof, a compressor and an idling vehicle. The [runtime mixer](src/ambience.cpp) adds fans, ballasts and short faults. [CRT hiss](src/audio.cpp) follows the actual television receivers. Distance, weather, power and occlusion help a player distinguish distance from danger. The same field bank ships in the browser.
- **Atlas.** The same exported geometry feeds the roof plates, streets, doors, gates and loot anchors. A loot pin is an opportunity. The activity overlay is a sample of 96 seeded raids per district with a stationary player. It shows earlier sightings of rivals and creatures separately from the militia's earliest arrival at +10 s.

## Loot and physical layout

Each column of loot averages uses 512 seeded raids. An occupied site can contain several items. Tins are dedicated fixed searches. Loose weapons and ammunition can vary even where a pin is present.

| District | Enterable / total | Entrances | Loot sites | Mean stocked | Loose weapons | Loose ammo | Tins | Dead drops |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Switchyard | 50 / 67 | 168 | 232 | 166.74 | 1.76 | 15.94 | 6 | 12 |
| Breakwater | 53 / 55 | 167 | 235 | 169.15 | 3.47 | 15.67 | 7 | 12 |
| Meridian Ward | 71 / 78 | 152 | 217 | 167.62 | 0.90 | 5.50 | 3 | 12 |

Breakwater is the more reliable place to hunt for a loose weapon. Meridian puts more of its supplies in searches. The balance question for human sessions is whether those quieter searches repay the time spent behind a counter. The [Customs route reference](https://www.eft-toolset.com/maps/customs) informed alternative crossings, risky workplaces and the walk back with a full bag. Its geometry, assets and loot counts were not used.

## How the generator decisions were made

[Unity GeNa Pro](https://www.procedural-worlds.com/products/professional/gena-pro/) and [Unreal PCG](https://dev.epicgames.com/documentation/en-us/unreal-engine/procedural-content-generation-framework-node-reference-in-unreal-engine) suggested giving roads and building footprints first say over usable ground. [Unreal shape grammar](https://dev.epicgames.com/documentation/unreal-engine/using-shape-grammar-with-pcg-in-unreal-engine) informed fitting wall modules to a measured run. [Tessera](https://www.boristhebrave.com/docs/tessera/6/articles/constraints.html) and [Dungeon Architect](https://docs.dungeonarchitect.dev/unreal/snap-flow/snapflow-connections/) informed reserving openings before dressing a block.

[Wave Function Collapse](https://github.com/mxgmn/WaveFunctionCollapse) handles local compatibility. The useful lesson from [Townscaper](https://www.gamedeveloper.com/game-platforms/how-townscaper-works-a-story-four-games-in-the-making) and [Tiny Glade](https://steamcommunity.com/app/2198150/discussions/0/4844273660400957331/) is that a neighbouring piece should change how a wall ends or a doorway forms. Studio runs separate access and cover tests after fitting those local details. [Furniture layout research](https://graphics.stanford.edu/~pmerrell/furnitureLayout2.pdf) informed grouping, orientation and walk space.

The [UK design code](https://www.gov.uk/government/publications/national-model-design-code/national-model-design-code-part-2-guidance-notes-html-accessible-version), [Ipswich Wet Dock](https://www.ipswich.gov.uk/sites/ipswich/files/m-files/wet_dock.pdf) and [Great Yarmouth's Rows](https://www.greatyarmouthpreservationtrust.org/the-rows) informed setbacks, two-sided dock frontage and short connecting lanes. The [study script](tools/studio-rs/studies/districts.py) measured 12 cached extracts from [© OpenStreetMap contributors](https://www.openstreetmap.org/copyright). It counted closed building outlines of at least 12 m² inside each sample and exact shared edges of at least 1 m. Coverage varies. These are local observations.

| Sample | Outlines | Median footprint | With a shared edge | Useful pattern |
|---|---:|---:|---:|---|
| Ipswich High Street | 304 | 232 m² | 87% | Continuous fronts with intentional passage breaks |
| Ipswich Waterfront | 112 | 364 m² | 32% | Bigger working gaps and a walk along the quay |
| Ipswich Landseer | 616 | 55 m² | 74% | Repeating homes, enclosed back gardens |
| Norwich Tombland | 510 | 108 m² | 81% | Irregular blocks connected by short cuts |

The [three exported databases and their provenance](tools/studio-rs/assets/raids/README.md) are available under ODbL 1.0. They adapt parts of Stowmarket, Lowestoft and Bury St Edmunds into fictional settings.

For sound, [Crytek's work on readability](https://www.huntshowdown.com/news/hunt-audio-readability-realism-and-consistency) informed keeping footsteps and warnings distinct. [Unreal attenuation](https://dev.epicgames.com/documentation/unreal-engine/sound-attenuation-in-unreal-engine) and [Soundscape](https://dev.epicgames.com/documentation/en-us/unreal-engine/soundscape-quick-start) informed source distance and occlusion. The [Ghost of Tsushima sound team](https://www.asoundeffect.com/ghost-of-tsushima-sound/) described giving wind a voice through what it moves. That translates here to foliage and narrow gaps that respond to the same weather.

## Verification and limits

| Check | Measured result |
|---|---|
| Studio sweep | 92 layouts, 1,405 buildings and 7,074 wall runs. No flagged rule violations. The 32 full mesh exports passed 647,766 directional cover probes. |
| Final three districts | 200 buildings, 821 wall runs, 32 wall attachments, 2,728 interior props and 1,279 street props. The three plans passed the same rule checks. |
| Cover and firing | 179,862 directional probes compared sight and projectile blocking in the playable layouts. No disagreements with the expected cover. An additional 3,102 rays through the packed meshes found no obstruction on tested openings. |
| Raid start and objectives | 2,304 start probes recorded no exposed, too-close or obstructed starts. The test collected, extracted and handed in both contracts in every district. The 288 patrol recordings contained no militia before 10 seconds. |
| Atlas | 2,461 pins, 102 plates and 486 photographs including 144 moving subjects. The maximum eave error across 62,424 samples was 1.4 mm. |
| Clients | 86 native checks and 23 browser checks passed. The browser exercised deployment, changing districts, ending a raid, audio, local storage and resizing. Both local Mac bundles passed signature and asset checks. |
| Network simulation | The separate link test exercised 324 simulated raids and 1,296 simulated clients with a 250 ms interruption per run. The 95th percentile correction was 0.12 m. |

These are sampled ground-level geometry, simulation and rendering checks. They cannot reconstruct the reported wall shot without its location or replay. Human squad balance, headphone mix on different systems and performance on target devices still need playtesting. Upper floors visible on the skyline do not imply playable upper floors.

### Repeat the checks

Use the [build and atlas instructions](SITE.md#field-atlas) first. The broader sweep can also include the twelve local imports with `--osm` when the original cache is present.

```sh
cmake --build build/raids --parallel 4
ctest --test-dir build/raids --output-on-failure
build/raids/raid-audit 512
build/raids/field-geometry-tests build/raids/assets/
tools/studio-rs/target/release/dead-current-studio --audit-world build/studio-sweep --rounds 6 --game --details --strict
build/raids/world-cover-tests build/studio-sweep/game/*.rays
node tools/site/check-atlas.cjs --native
node tests/wasm.cjs
python3 tools/site/package.py --check
```

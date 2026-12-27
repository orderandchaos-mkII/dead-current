# Dead Current · Three districts after dark

For the active districts, start with the [street and spawn study](design/maps/RAID-FLOW.md). The studies below cover the original three districts. The [Highcross parcel book](design/maps/highcross/README.md) and [Blackpine factory survey](design/maps/blackpine/README.md) document the two playable districts. Both have an offline guide with player-height views and plans.

[Play solo](https://orderandchaos-mkii.github.io/dead-current/play/) · [Field atlas](https://orderandchaos-mkii.github.io/dead-current/atlas/) · [Controls and contracts](README.md#first-raid) · [Rooms and openings](INTERIORS.md) · [Build the maps](SITE.md#field-atlas)

The brief was to make three places a raider could learn by sight and sound. Leave a usable way round a wall, put the ammunition where someone would have needed it, and give the player a reason to think twice before crossing a lit street. It’s 1991 in Kestrel. Eleven years have passed since the Rip.

| [Switchyard](design/maps/archive/retired/plans/switchyard.json) | [Breakwater](design/maps/archive/retired/plans/breakwater-docks.json) | [Meridian Ward](design/maps/archive/retired/plans/meridian-ward.json) |
|---|---|---|
| ![Container gantry across the west siding and the lorry lane](design/maps/archive/retired/views/Y-track.webp) | ![Tide display beside the customs door at Bonded Stores](design/maps/archive/retired/views/B-front2.webp) | ![The recording desk at Meridian Exchange](design/maps/archive/retired/views/M-reverse.webp) |
| Rail and parcel work. Cross the sightline on the tracks or use the yards. | Cold stores, pier and quays. Approach from the working side or the water. | The exchange, press and arcades. Shorter sightlines, more interiors and fewer weapons. |

Compare the [new concept paintings](art/districts/after-dark/SHIFT.md) with [all 24 landmarks from the street and inside](captures/districts.webp). The photographs come from the game at 1920 × 1080 on Ultra.

- **Switchyard** has eight landmarks. The west gantry spans a flat wagon and a lorry lane. Its spreader grips a 20-foot container. Parcels go to the sorting belt at Parcel Depot. A driver can cross the [15 m weighbridge](captures/raid/weighbridge.webp) in one pass with the ticket office alongside. The spinning frames run [upstairs at Spindle Works](design/maps/archive/retired/views/Y-inside3.webp).
- **Breakwater** has nine. At Bonded Stores the tide display outside pairs with a [pen recorder inside](design/maps/archive/retired/views/B-inside2.webp). Follow the bank to the [twin hydraulic gates](design/maps/archive/retired/views/B-quay.webp) at Red Sluice. The controls are in the building beside the channel.
- **Meridian Ward** has seven. The recording desk divides the Exchange into two routes. Look for the log in the filing cabinet by the west entrance. Farther out, the [resonators at Tide Chapel](design/maps/archive/retired/views/M-front4.webp), [pressure door at Cold Bunker](design/maps/archive/retired/views/M-front5.webp) and [vacancy sign at Pine Lodge](design/maps/archive/retired/views/M-front6.webp) identify the three refuges from the road.

## What changed

These three plans grew from a comparison of 32 Studio exports. The Field Atlas, playable rotation, launcher, host and solo preview now cover Highcross and Blackpine Works. The three earlier districts remain in the [asset catalogue](design/maps/catalogue/README.md). There is no Classic play option. Fixed-coordinate regression tests still use isolated old scenarios. The native rotation uses a separate save directory. See [save compatibility](README.md#first-raid) before opening an older browser save.

- **Movement.** The player collision diameter is 0.72 m. The minimum free gap for independent walls and buildings is 1.44 m, with 2.16 m preferred. Those dimensions do not apply to deliberate openings or shared masonry. An attached wall must meet a solid face within 25 mm and within 12° of perpendicular. These are the tolerances chosen for this release. The solver trims conflicting runs, protects the approaches to doors and checks circulation around the resulting objects.
- **Stairwells and cover.** Walk up the lower flight, turn at the landing and follow the return flight. This works even with a disabled leg. The 86 building stairwells connect 102 upper storeys. Three roadside watchtowers add six staircases. Each has another way down on the far side. Upstairs there are 134 supply locations, including 19 medical searches. The upper floor edges now end inside the [stairwell lining](captures/ui/stair-turn.webp) to prevent flicker at the joint. The steel members of a bridge now stop rounds in both directions. Open space between them still admits a shot.
- **Injuries.** [Seven regions share 600 HP](INJURIES.md). Two bandages or one trauma kit can stop a heavy bleed. A zero head or chest ends the raid immediately. Jumping while limping usually costs health. An open portal supports the jump within 1.43 m of its centre. Stand up and keep 20 stamina for it.
- **Interiors.** [Every floor](INTERIORS.md) has an address, a use and a route from the street or landing. Follow the work surfaces for parts, the clothes racks for laundry and the desk drawers for electronics. Look through the clear panes before you shoot. Breaking glass can draw attention. Boarded windows stay shut.
- **Horrors.** Each pursuer checks clearance along its whole path, including headroom, moving leaves and jump height. A large creature can approach a doorway or route round to another entrance. A smaller one may fit through. Leave enough room for a full walking turn when editing a patrol.
- **Raid flow.** Each map has three north and three south entries, four named extractions spread along routes and two contracts. Both assigned exits are across the district from the entry. A call or a powered service can add an option. [The field guide](LOOT.md#spoilers--hidden-loot-and-bonus-exits) explains the cues. There are 12 working shutters and two powered gates per map, separate from ordinary openings and fixed boundary details.
- **Extraction.** Step inside the 3.6 m radius of an available [Return Array](captures/Thresholds.webp). Stay near the rim while [your portal forms](captures/routes/highcross-charging.webp) for four seconds. The red centre can hit anyone within 1.24 m for 9 chest damage every 0.45 seconds. [Jump through the opening](captures/routes/highcross-leaving.webp) from either side to leave. Walking through or jumping in place keeps you in the raid. Each player charges separately. Leaving the zone resets your charge. The powered lift uses its own platform and a smaller danger zone.
- **Particle strikes in the current source.** The host chooses an outdoor point in any district. Most attempts favour the area around a living player. The rest cover the whole map. A [purple trail](captures/Dead-Current-Particle-Strike.mp4) lands at 1.9 seconds. The tear can admit one Hollow at 3 seconds if the ground is still clear. The first attempt falls between 65 and 105 seconds. Later attempts follow at intervals of 125–190 seconds. One extra live Hollow can occupy this slot. The ordinary nests, visitor territories and reserve waves keep their own schedules. See the [host simulation](src/particles.cpp) and [replication checks](tests/particles.cpp).
- **Surfaces.** Brick, enamel and wired glass carry [material textures](tools/wall-ink.cjs). On Ultra the [renderer](assets/tape.frag) uses scene depth for contact shadows and reflections on wet paving. A reflected sign can disappear when its source leaves the screen.
- **Militia.** The host keeps the opening watch inactive for the first 600 simulation ticks. At 10 seconds it checks the actual post against every living player, including distance, cover at three heights and both shoulders, current door travel and nearby actors. Positions under 40 m from a player or exposed to view wait another two seconds before retrying. Looking away cannot make someone appear. Rivals and creatures retain their own timing. In a shared raid this is measured from raid start, so a late join does not restart the clock.
- **Light and sound.** Local light follows fixtures, including fluorescent strips, signs and faulty electrics. Flicker, the starter and electrical arcs use a shared clock. An amber lamp on the freight lift turns mint for an active extraction and flashes in the last six seconds. The six [ElevenLabs sound effects](https://elevenlabs.io/docs/overview/capabilities/sound-effects) cover leaves, wind in gaps, water against the dock, rain on a roof, a compressor and an idling vehicle. The [runtime mixer](src/ambience.cpp) adds fans, ballasts and short faults. [CRT hiss](src/audio.cpp) follows the actual television receivers. Distance, weather, power and occlusion help a player distinguish distance from danger. The same field bank ships in the browser.
- **Atlas.** The same exported geometry feeds the roof plates, streets, doors, gates and loot anchors. A loot pin is an opportunity. The activity overlay is a sample of 96 seeded raids per district with a stationary player. It shows earlier sightings of rivals and creatures separately from the militia's earliest arrival at +10 s.

## Loot and physical layout

Each column of loot averages uses 512 seeded raids. An occupied site can contain several items. Tins are dedicated fixed searches. Loose weapons and ammunition can vary even where a pin is present.

| District | Enterable / total | Playable entrances | Loot sites | Mean stocked | On racks | Loose weapons | Loose ammo | Tins | Dead drops |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Switchyard | 72 / 72 | 218 | 388 | 242.55 | 43.43 | 2.67 | 9.72 | 8 | 12 |
| Breakwater | 60 / 60 | 185 | 332 | 211.82 | 36.03 | 4.42 | 9.64 | 12 | 12 |
| Meridian Ward | 82 / 82 | 174 | 321 | 206.58 | 9.41 | 0.89 | 3.87 | 3 | 12 |

The **On racks** column counts occupied display points within **Mean stocked**. The 147 red racks have 193 candidate positions. Each raid decides which shelves hold components, electronics or watch supplies. The 79 striped freight cases have their own inventories and opened lids.

| [Switchyard rack](design/maps/archive/retired/views/Y-rack316.webp) | [Breakwater case](design/maps/archive/retired/views/B-freight26.webp) | [Meridian stairs](design/maps/archive/retired/views/M-stairs5.webp) | [Upstairs treatment](design/maps/archive/retired/views/M-aid235.webp) |
|---|---|---|---|
| ![Parts on a red rack](design/maps/archive/retired/views/Y-rack316.webp) | ![Case with paired straps](design/maps/archive/retired/views/B-freight26.webp) | ![First flight below a landing light](design/maps/archive/retired/views/M-stairs5.webp) | ![First-aid kit on a lodging-house sideboard](design/maps/archive/retired/views/M-aid235.webp) |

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
| Earlier Studio sweep | 92 layouts, 1,660 buildings and 7,443 wall runs. No flagged rule violations. All 92 exports passed 1,285,194 directional cover probes. |
| Three playable districts | 214 buildings, 316 floors, 1,016 wall runs, 53 wall attachments, 3,076 interior props and 2,165 street props. All three plans passed the rule checks. |
| Cover and firing | 197,204 directional probes matched the expected sight and projectile blocking. The packed meshes passed 7,757 sightline tests, including 1,388 street prop checks. The geometry test also checks 193 shelf contacts, 378 rail strikes and 378 open gaps. The lift check covers the roof, lintel and 45 positions of the shutter. |
| Road cover | All 5,902 road samples had a torso-width obstruction within 12 m in at least one of 24 directions. The share beyond 8 m was 4.10% in Switchyard, 4.34% in Breakwater and 2.15% in Meridian Ward. The check ignores trees. |
| [Reachable cover](design/maps/STREET-COVER.md) | Against fire along a crossing, 91.1% of 752 trials gave a clear path to crouch cover within 6.4 m, up from 65.4%. All 17 road corridors passed in both directions at two speeds. |
| Shelves and cases | Vertical probes found shelf support at all 193 positions. The aiming test fills them, takes each item once and rejects a second pickup. All 79 cases were tested open and closed. |
| Movement | The [walk test](tests/field-clearance.cpp) reached 5,616 floor bays and the geometry test covered 542 working aisles. Healthy and injured runners made 184 return trips on the stairs and 268 walks to upper-floor supplies. |
| [Traversal](TRAVERSAL.md) | Each service yard has a lowered fence bay. Tests cover both directions, the adjacent tall panels, and the wall and rail animations for all 15 Horrors. |
| Horror clearance | The [door tests](tests/horror-clearance.cpp) check 577 entrances, 102 animated poses at open doors and 507 poses against closed leaves. The [raid survey](tools/site/watch.cpp) found no body overlaps with solids in 188,405 sampled Hollow and visitor positions across 288 two-minute runs. [Entrance widths and results](INTERIORS.md#which-doors-work-as-cover) |
| Extraction | The [return field test](tests/return-field.cpp) covers 12 outdoor arrays and three lifts. It checks charging, cancellation, damage, the jump through the opening and what other players see. |
| Raid start and objectives | 2,304 start probes recorded no exposed, too-close or obstructed starts. The test collected, extracted and handed in both contracts in every district. The 288 patrol recordings contained no militia before 10 seconds. |
| Atlas | 3,827 pins, 102 plates and 542 photographs including 144 moving subjects. The maximum eave error across 61,846 samples was 1.4 mm. |
| Clients | The original Studio and native suites included the three early exports, standalone preview loading, windows and Horror clearance. Current browser checks cover Highcross and Blackpine Works, Ultra rendering, the atlas, audio, local storage, offline deployment and resizing. |
| Network simulation | The [link test](tests/link.cpp) injects a 250 ms interruption in every run. The full matrix covers 324 simulated raids with 1,296 simulated clients. |

These are sampled geometry, simulation and rendering checks. They cannot reconstruct the reported wall shot without its location or replay. Human squad balance, headphone mix on different systems and performance on target devices still need playtesting. Only storeys connected by a staircase are playable. Ground AI still patrols the lower level. Shots, thrown equipment, dropped items and searches are checked against floor height.

### Repeat the checks

Use the [build and atlas instructions](SITE.md#field-atlas) first. The broader sweep can also include the twelve local imports with `--osm` when the original cache is present.

```sh
cmake --build build/raids --parallel 4
ctest --test-dir build/raids --output-on-failure
build/raids/raid-audit 512
build/raids/field-geometry-tests build/raids/assets/ build/raids/districts/
build/raids/field-stairs-tests
build/raids/field-spacing-tests
build/raids/street-routes-tests
build/raids/field-stock-tests build/raids/assets/
build/raids/return-field-tests
build/raids/link-tests --matrix
tools/studio-rs/target/release/dead-current-studio --audit-world build/studio-sweep --rounds 6 --game --details --strict
build/raids/world-cover-tests build/studio-sweep/game/*.rays
node tools/site/check-atlas.cjs --native
node tests/wasm.cjs
python3 tools/site/package.py --check
```

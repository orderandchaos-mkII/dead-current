# Dead Current · District atlas

Open the [map asset catalogue](catalogue/index.html) to inspect models, building recipes, interiors and materials. The [small-map reuse list](catalogue/small-map-assets.csv) identifies pieces unique to Switchyard, Breakwater and Meridian Ward. The [source guide](catalogue/README.md) covers placement, generated scenery and the graphics budget.

[Blackpine Works](blackpine/README.md) links the sawmill and steel line to a fortified depot. The [factory survey](blackpine/README.md#field-guide) covers 15 production halls and 103 floors. The [street detail notes](STREET-DETAIL.md) cover both Blackpine and Highcross, from the scale of a tower to the things someone left on a bus stop bench.

The [vegetation study](VEGETATION.md) covers the forest floor, urban verges, climbing plants and the sightlines through tall grass and shrubs on both maps.

[Highcross](highcross/README.md) has its own guide. It includes 48 routes from the 24 starts, the 274 entrance checks and a photograph paired with each of the 170 floor plans. [Build the guide](highcross/README.md#field-guide) to explore it offline.

The [field atlas](../../docs/atlas/index.html) and [camera review](field.html) cover Highcross and Blackpine Works. Both use plan and aerial tiles from the game mesh. The 294 viewpoints pair dusk with blackout. Another 212 photographs show patrols and horrors moving through the districts.

Start at [Outpatients](../../docs/atlas/index.html#map?district=H&pin=HL004) or [Dispatch Scales](../../docs/atlas/index.html#map?district=P&pin=PL003) to follow a contract upstairs. The [release workflow](../../SITE.md#field-atlas) covers capture settings and checks. The [retired district archive](archive/retired/README.md) preserves the earlier plans, placements and reference photographs for reuse.

The [field study](../../output/pdf/Customs-field-study.pdf) and [interactive edition](../../output/pdf/Customs-field-study.html) explore movement, fights and loot runs in Customs with random starting positions. The [design notes for both districts](RAID-FLOW.md) follow those decisions into the playable streets and show where the measured opening timings differ.

The [stair and lift study](circulation/index.html) shows all 68 rebuilt stairwells in the game. It pairs the furnished floors and search positions with the original and current stair dimensions. The [dimensions and implementation notes](circulation/README.md) explain the space needed for flights, landings, shafts and passenger approaches.

## Earlier planning studies

Open [Street views](index.html) from disk and choose **Kestrel** or **Silt Marsh**. Select a numbered circle to pair its exterior and interior studies.

These are level design materials. The paintings establish landmarks, colour, sightlines and the feel of each place. Geometry takes its dimensions from the survey. The images are discrete views, with no generated angles between them.

| District | Street | Interior | Room plans | Other work |
|---|---|---|---|---|
| Kestrel | [12 views](sheets.html?district=K&side=street) | [12 rooms](sheets.html?district=K&side=inside) | [Plans](sheets.html?district=K&side=plans) | [Aerial](../../art/districts/kestrel-overview.png) |
| Silt Marsh | [12 views](sheets.html?district=S&side=street) | [12 rooms](sheets.html?district=S&side=inside) | [Plans](sheets.html?district=S&side=plans) | [Aerial](../../art/districts/silt-marsh-overview.png) |

The paired [approach studies](../../art/districts/approaches/PROMPTS.md) cover arrival, crossing and exit silhouettes. See the [camera book](../../art/districts/street/PROMPTS.md) for all 48 original eye-level paintings and their prompt directions.

## What to test on foot

* **Kestrel.** Start at the ice sheds and follow the heavy road. Watch for the press roof, then the scales and the channel. Freight has a practical reason to move from the yards through the mills and on to the ferry. The southern fields break the hard edge of the railway. Try escaping the bonded store on the wrong side of the lorry shutter. Decide whether to risk a glance up Line Three or follow the wall to the towpath.
* **Silt Marsh.** Start among the kilns. Where the water rises above the old road, try telling the dry church on the hill from the drowned nave. Take timber through the cut, past the mill, then follow the current to the fish landing. Listen to how far a step on a grated stair should carry. Test the deck hatch at the ferry when somebody is watching the slip.
* **Crossings.** In Routes, select a starting edge and a purpose. Close the most direct span and inspect the diversion. Every starting edge has two regular exits on the far side. Each of six crossings per district has a more exposed line and a quieter alternative. The latter still has to contend with other runners. The boat is an opportunity. No route proof relies on it.
* **Rare finds.** Visit a known case and an appropriate work surface. The relic has a third specific home. No special roll is guaranteed. The remaining ten buildings with interior studies offer ordinary supplies. A rare find is still at least 277 m in a straight line from any regular hold in this plan. The extra 10 and 12 buried drops have a different job. They keep the longer paths worth walking.
* **Fences.** Follow a boundary until it explains why it was built. Look for delivery gates opposite a yard, a smaller wicket on the worker path and a believable breach. The mesh can warn you about a patrol through the diamonds. Brick or a bank can stop the sightline entirely. The road, verge and return must agree about where the opening is.

## How the survey works

The origin is the northwest corner. X points east, Y points south, bearings clockwise from north. Both districts occupy 760 × 418 metres. The 1,000 × 550 drawing uses 0.76 metres per unit. The native survey runs from (120, 66) to (880, 484). The grid uses 2 m intervals in building plans. The interior is rotated to face the camera. Use the small north needle to relate it back to the street. The player stands one metre inside A at an eye height of 1.64 m. The sight fan is 90 degrees. Camera IDs such as K04 remain independent from simulation sites such as K0. A camera at a bridge can face along the deck with its attached building to one side.

| Measured from the compiled layout and route graph | Kestrel | Silt Marsh |
|---|---:|---:|
| Building footprints, including outbuildings | 336 | 278 |
| Shuttered buildings | 148 | 112 |
| Enterable buildings | 188 | 166 |
| Playable floors | 196 | 172 |
| Enterable buildings outside the 12 landmarks | 176 | 154 |
| Ground-level doorways | 401 | 346 |
| Native camera positions | 1,737 | 1,564 |
| Possible search and loose item sites | 942 | 781 |
| Enterable roof area in square metres | 37,497 | 24,097 |
| Fewest enterable buildings in a 76 m strip | 13 | 9 |
| Closest special fixture to any regular exit in metres | 214.9 | 214.0 |
| Conservative route length to any regular exit in metres | 269.8 | 286.3 |
| Median direct spawn to regular exit by network in metres | 851.6 | 837.3 |
| Closest special room approach from a start in metres | 190.8 | 193.3 |
| Last visible portion of an exit hold in the horizontal test, metres | 13.8 | 12.8 |

* [Road graph](routes.js) measures the actual curves. Every one of 84 start and premium room pairs has an alternative way to a different regular exit that shares no route edge with the preferred way out. Having a route on paper cannot prove how a fight on that route will turn out.
* [Parcels](structures.cjs) use separating axes for rotated footprints. Each of the 354 enterable buildings has at least two entrances. The [street plan](../../tools/districts/street-plan.cjs) adds 260 sealed buildings and connected boundary runs. Their footprints block movement and appear in the public overhead survey. Only enterable buildings get door pins. The planning board diagrams the 24 landmarks. The separate [interior survey](../../tools/interiors/README.md) photographs every floor, including the 330 street buildings. Deliberately open ground survives on canal banks, settling ponds, orchards, fields and working yards.
* [Street clearance](access.cjs) uses a 0.5 m lattice, expanded walls and the real bearing of each door. It checks 70 ground openings to lanes and 24 approaches to A. A [separate search](walk.js) on 0.125 m cells tests a 0.35 m radius, 38 floor plates, 83 openings, 15 paired stairs and 62 search positions. A free cell must be within arm’s reach of the object on a counter or rack. In these drawings upper and lower stairs are paired links. Headroom, stair pitches, exact prop collisions and moving leaves need the native test.
* [Sightline audit](eyes.cjs) tests the centre and four corners of the final 1.8 m hold, at 2 m intervals outdoors and 0.25 m intervals near each exit. In this horizontal sample no point sees both the final hold and a special fixture. Elevation, leaning, individual windows and a sniper on a roof can change that result.
* [Traffic](study.cjs) assigns six human-like plans and four staggered rival plans to each of 1,200 trials per district. The comparison counts two people passing the same crossing within an 18 second window. No kills or player behaviour were measured. The mixture and arrival offsets are assumptions.
* [Baseline](routes.cpp) samples the original native maps. Its 860 paths are a useful control when a design that looks compact feels too small. The route study uses the existing simulation and does not load the new layouts by default.

## Scale and sources

The [regular map feed](https://json.tarkov.dev/regular/maps) gave a Customs spawn and extraction span of roughly 985 by 544 m on its coordinate axes. A point span omits unused edges. It cannot measure the playable area or the route around a concrete wall. The same snapshot included 551 container records and 357 loose positions. All ten bands along the long axis had candidates. Some sit on different floors or may be inactive. Those observations motivated end-to-end activity with uneven density. [Customs landmarks](https://playerassist.com/eft-customs-map/) and the [PCGamesN guide](https://www.pcgamesn.com/escape-from-tarkov/customs-map-guide-extracts-stashes) illustrate how gates and a river give a detour an identity.

[Raider Tools](https://raider-tools.app/map-sizes/) gives community estimates between 401 × 279 m for Stella Montis and 1,631 × 1,175 m for Spaceport. Building interiors and traversable boundaries matter greatly. [Embark’s patch notes](https://arcraiders.com/news/cold-snap-patch-notes) are also useful for observing how sightlines and loot change after release. [Real locations behind ARC Raiders](https://www.pcgamer.com/games/action/huh-arc-raiders-maps-are-heavily-based-on-real-world-locations-spaceport-is-tenerife/) suggest starting with existing geography and work.

Sidharth Nair’s [first](https://medium.com/@sidharthnairprd/critical-design-issues-for-extraction-shooter-mobile-maps-a-case-study-part-1-33f024a01277) and [second](https://medium.com/@sidharthnairprd/how-to-make-your-perfect-extraction-looter-shooter-a-case-study-part-2-3eee5bfdccea) map studies informed the exit-angle checks and pressure sketches. Crytek’s [Lawson Delta](https://www.huntshowdown.com/news/the-making-of-the-lawson-delta-map) and [DeSalle](https://www.huntshowdown.com/news/desalle-is-here) accounts, along with [Radu Tănăsie’s level work](https://radutanasie.com/projects/DLl9eo), informed the approach to terrain before compounds, routes through cover and exterior landmarks. Our plots, illustrations and road networks are original. Public map measurements are kept only in aggregate.

## Rebuild locally

```sh
node design/maps/field.cjs
cmake --build build --target route-study
node design/maps/baseline.cjs
node design/maps/study.cjs
node design/maps/check.cjs
node design/maps/access.cjs
node design/maps/export.cjs
```

The field check covers the playable districts. The older baseline and study commands reproduce the original comparison. Only the optional export requires a browser. Pass `--write` to a generator after reviewing an intentional change. The optional export uses the local Playwright setup in `tools/site`. PNGs go to `captures/local/atlas`. For example `node design/maps/export.cjs S inside plans` limits a review to two sheets. Feed an external, privately held map response to `dimensions.cjs` or `density.cjs` only to repeat the comparative analysis. No reference files are required to build Dead Current.

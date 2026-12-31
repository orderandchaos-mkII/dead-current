# Blackpine Works

![The charging floor from the rail road at dusk](../../../art/districts/raids/P-works.png)

A rail works in a pine valley, 1991. Follow the scrap train to the furnace and the logging road to the sawmill. Look for the same 7-61 shipping mark in the case works, the goods vans and the military optics room. Someone is still moving a consignment through a plant that stopped taking orders.

[Play Blackpine Works in the browser](https://orderandchaos-mkii.github.io/dead-current/play/?map=blackpine) or start a native raid with `./play --map blackpine --ultra`. Press **M** for the district sheet. The guide and the game use the same building numbers.

The works occupy **51.6 hectares** across a maximum span of 860 × 900 m. The outer log haul and the scrap yard give the valley its shape. Players and rival raiders draw from 24 starts. There are [15 contracts](../../progression/CONTRACTS.md). See [the routes and supplies](../RAID-FLOW.md#blackpine-works). Two of the four extractions are assigned for each raid. The northern returns are Flume Steps and Scrap Lift. Night Bus and East Sluice are to the south.

## Getting your bearings

See the [street detail notes](../STREET-DETAIL.md) for a closer walk around the charge road and contractors’ yard. Eleven of the standby sets have cables to nearby buildings. Others are parked in reserve. The connections are visible scenery.

| Sector | What to look for | A route to try |
|---|---|---|
| A · North timber | Log deck, suspended saw and roller beds, drying sheds, shipping cases | Follow the cut timber through the mill. The wall openings give you a choice of yards before you reach the rail spur. |
| B · Hot end | Charging floor, caster, cooling beds, wheel forge | Pick up Vale’s circuit in B01, Furnace Control, for **Cold load**. Take the lane between the cooling beds and the siding to leave. |
| C · Contractors | Recovery garage, winding shop, motor works and welding curtains | Recover Vale’s coil for **Both ends** at C01, Kerr’s Toolroom, on the civilian side of the cordon. The recovery bay offers a crossing behind the failed hauler. |
| D · Traffic | Wagon cuts, transfer hall, bonded stores | Cross between groups of wagons. Inside Transfer 04, the loading lanes offer long views and the freight breaks them up. |
| E · Armoured works | Stripped chassis, tracked vehicles and a refit line | Use the hulls to cross the vehicle hall. Check the yard through the side bays before stepping out. |
| F · Instrument group | Optical glass, assembly benches, test gallery | Vale wants the reference Prism in F01, Sight Assembly, for **Proof glass**. There are also military sight fittings here. |
| G · Shift end | Boiler rooms, changing baskets, baths and housing | Follow the lockers to the far end of the baths and listen for activity at the bus queue. |
| H · Garrison | Barracks, mess, drill shed and observation posts | Check the vehicle queue before crossing the checkpoint. The small buildings offer tighter escape routes than the open drill shed. |

The ten perimeter towers are fixed guard posts. The playable interiors are the **15 production halls** and **103 floors at 84 addresses**. The halls have 100 openings between them. A Rasp can use 89 of those. The smaller buildings have 254 exterior doorways and 166 breakable panes. See the [clearance and search tables](../../../INTERIORS.md) for the building survey.

The steel line is shut down. Both furnaces, the casting line and the wheel presses are cold and quiet. The inspection strip runs on the building supply. [Sleeping floors](../../../tools/studio-rs/src/blackpine/dorms.rs) have 16 double bunks in the main bay of H01, 12 above the H02 laundry and 10 in the G04 workers’ lodge. The service rooms have separate beds. The collision tests walk the aisles and crossing at player height.

The department letter follows the job from the road sign to the gatepost. A letter and a number together identify a smaller address, such as **B01** for Furnace Control. On the largest mill gates the stripes turn into the opening. Look up for the production line’s name and number.

The [print shop](../../../tools/districts/blackpine-art.cpp) shares six inks with Highcross. [Weathering](../../../tools/districts/sign-wear.hpp) is baked into each plate before mipmaps are made. The lettering on the cast gateposts uses the concrete’s own seams and stains. Leave the console screens, lens patterns and cladding maps out of the print pass.

## Pine stands and sunlight

The [tree generator](../../../tools/studio-rs/src/blackpine/stand.rs) keeps the foot of each trunk on its collision post. The upper stem leans, and folded branches carry a needle print on both sides. The same gaps appear in the depth pass and in the silhouettes beyond the street draw distance on every preset.

Ultra and Cinematic also pick out shafts of sunlight in the mist. The [canopy bake](../../../tools/districts/canopy.cpp) projects the branches along the [daylight direction](../../../src/daylight.hpp). The film pass compares each patch with the surrounding crowns so that clearings stay clear. Live shadows still block light behind buildings. Lightning uses a different projection.

The district build regenerates `blackpine-canopy.bin.gz` with the mesh. Only Blackpine on the two upper presets needs the texture on the GPU. It uses about 5.33 MiB including mipmaps.

## Field guide

From the repository root, build the trial and capture utility with the [native prerequisites](../../../README.md). The stills also require `cwebp`. For an unillustrated site plan, run the Node command without `--guide`.

```sh
cmake -S . -B build/blackpine -DCMAKE_BUILD_TYPE=Release -DDC_DISTRICT_TRIAL=ON -DDC_HIGHCROSS=ON -DDC_BLACKPINE=ON
cmake --build build/blackpine --target all district-survey -j 6
ctest --test-dir build/blackpine --output-on-failure
node tools/districts/blackpine-plan.cjs build/blackpine --guide
```

Open `build/blackpine/Blackpine.html` offline. Each of the 118 plans points to a view from a position where the player can stand. The 61-stop tour includes the road approaches, interiors, idle machinery and a night view of the works. After changing only the guide layout, add `--reuse` to repack existing photographs. Re-capture after any geometry, lighting, artwork or camera change.

For a free walk, run `build/blackpine/dead-current --map blackpine --ultra`. At the trial briefing, **F5** enters or leaves the walk. **F9** goes to the next survey view and **Shift + F9** goes back. **Enter** from the briefing starts a raid with opponents.

To record the 25 shots in [walk.txt](walk.txt) with the game’s stereo mix, put FFmpeg on the path and run the following command.

```sh
python3 tools/weather-film.py --blackpine --build build/blackpine
```

The film is `build/blackpine/Blackpine.mp4`. The camera follows the same route at 60 simulation ticks per second and records every second tick at 1920 × 1080. The walk omits other actors.

## Movement and encounters

The [clearance test](../../../tests/field-clearance.cpp) samples 4,144 bays in the smaller buildings. The narrowest measured passage is 90.4 cm for a 72 cm player. The [road survey](../../../tests/field-spacing.cpp) samples 22,398 carriageway positions. About 96.2% have torso-wide cover within eight metres. Of the tested lines between clear positions 32 m apart, 42.4% remain open.

In [97 simulated approaches per route type](../../../tests/street-contact.cpp), players saw militia in 63 direct runs and 34 service runs by 35 seconds. By 90 seconds those numbers rose to 84 and 65. Three resident Horrors draw from 15 possible territories. Look for trouble on the saw line, the production floor and the eastern perimeter.

## Editing the site

- [Works plan](works.json) defines the road axes, factory envelopes, cordon, track and sectors. [Freight](freight.json) places the loads, plant traffic and roadside cover.
- [Factory shells](../../../tools/studio-rs/src/blackpine/halls.rs) share their door coordinates with the map and the crossing tests. The steel roof and its inner liner have separate surfaces, including at the ends of each pitch and the vertical monitor windows.
- [Tenants](../../../tools/studio-rs/src/blackpine/tenants.rs) and [fit-out](../../../tools/studio-rs/src/blackpine/fitout.rs) pair a floor plan with its workstations, furnishings and collision. [Signage](../../../tools/districts/blackpine-art.cpp) uses the exported directory.
- [Tour views](frames.cjs) and [floor cameras](floors.txt) generate the illustrated survey. The game builds its tactical map from the exported mesh.
- [Factory tests](../../../tests/blackpine.cpp) cover crossings, routes and shop stock. The [geometry test](../../../tests/field-geometry.cpp) probes the compressed mesh, including the jambs, sills, headers and stair seams. The Studio roof test checks that the outer sheets clear their liners after coordinate rounding.

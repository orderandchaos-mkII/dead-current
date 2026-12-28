# Highcross · Winter 1991

![The southbound stop on Station Avenue in the rain](../../../art/districts/raids/H-avenue.png)

Highcross is a municipal rail interchange, a hospital and a housing estate squeezed up against the heating works. The early eighties building programme left a six-lane road running straight through it. The last bus still has a printed timetable.

The 85 reference images suggested two scales. Seen across a junction, a pair of lift towers can blot out most of the sky. Seen from the pavement, there is just enough amber light to find the coin return on a telephone. The long crossing, covered walks, tiled subway and small inhabited rooms follow that relationship. The street plan, models and printed artwork are original.

## First visit

Choose **Highcross** at deployment or run `./play --map highcross --ultra`. **M** opens the in-game sheet. Try one walk in rain and one in clear daylight. The same geometry, signs and sightlines have to carry both.

The perimeter encloses **48 hectares** across a maximum span of 832 × 840 m. The coach depot projects west and the ash yard extends east. The station narrows the middle of the district. Players and rivals share 24 starts. There are four ways out, [15 contracts](../../progression/CONTRACTS.md) and 105 enterable addresses with 170 accessible floors. See [the routes and supplies](../RAID-FLOW.md#highcross). The upper mass of a tower can be closed. The occupied floors and stairs are marked on the plans.

Start by following Station Avenue north. Its 23 m carriageway runs for 801 m. Look for the link between the concrete towers. The railway crosses the street at a different angle and stays visible from the side roads.

* **West along the piers** leads to D03. Read the clock between the signs, then follow the blue Parcels sign towards the sorting belts at D01. Check the parcel register here for Mara’s *Forwarding*.
* **East along the railway** brings you to the long-distance booths at D12. The two ramps beyond them dip under the tracks. The subway breaks sightlines to the station forecourt and commits you to a climb at the far end.
* **North under the link** puts Public Records and the Control Room on opposite sides of the road. Ion’s *Time base* takes you into C01. Return to C03 for *Paper trail*. Look back across the street before leaving.
* **South past the market** the paired flues and pipe bridges take over from the towers. Follow the freight edge towards Ash Siding or the queue rails to South Turnstile. Check which returns are open in your raid.

The number on each section marker follows you down the street. At Civic Offices the rubine 03 turns around the corner of the fire stair, then repeats at eye level beside Public Records. The electric blue station arrows and acid green market signs pick up the colours on the map.

## Six neighbourhoods

The [street detail notes](../STREET-DETAIL.md) trace the service towers, washing rails, missed collections and the failed cordon south of Public Records. In a raid, roaming horrors draw one territory each from the west, the avenue and the east. Each has five possible starting areas along the length of the city.

| Section | Street character | Look inside |
| --- | --- | --- |
| A · North Steps | Estate galleries, bus loop and the boiler stair | The Tenants' Union at A01, a dressmaker at A04 and a model of the railway on the upstairs bench at A11 |
| B · Infirmary | An ambulance approach, outpatient frontage and quieter service yards | B01 treatment rooms, prosthetic alignment jigs at B07 and the night registrar's quarters at B10 |
| C · Civic Offices | Twin cores, public counters and a back street of trades | C01 control desks, the files at C03 and a station sign on the bed of the press at C13 |
| D · Station | Oblique viaduct, bus stops, ticket barriers and a lower crossing | Sorting cages at D01, the stopped clock at D03 and a row of telephone booths at D12 |
| E · Market | Short retail frontages, an arcade and cold stores | Fish on ice at E01, a pinball club with board repair upstairs at E05, a record player in the E11 coach hotel and a darkroom at E13 |
| F · Heat Works | Pipe runs, sidings, a depot and the last occupied terraces | The plant at F01 and an upright piano in the flat above F17 |

The press, timetable, clock and parcel signs describe one transport service. The station clock stopped one minute before the last bus. The clock above South Turnstile kept going until 02:18. Sign faces are enamel, paint and paper. Fluorescent tubes, street lighting, illuminated instruments and signals do the lighting.

## Playing the trial

The [offline trial](../../../tools/districts/README.md) uses a separate profile. From a checkout with the [native dependencies](../../../README.md), Node and the Rust toolchain installed, run these commands from the project root.

```sh
cmake -S . -B build/highcross -DCMAKE_BUILD_TYPE=Release -DDC_DISTRICT_TRIAL=ON -DDC_HIGHCROSS=ON
cmake --build build/highcross --parallel 4 --target all district-survey
ctest --test-dir build/highcross --output-on-failure
build/highcross/dead-current --map highcross --ultra
```

On macOS, `cmake --build build/highcross --target mac-app` also packages **Dead Current Districts.app**. In the briefing choose Highcross with the arrows. **Enter** starts a raid. **F5** starts a walk without opponents or a clock and returns to the briefing when pressed again. Use **F6** for the 12 landmarks, **F7** to cross the selected entrance, **F8** for car boots and **F9** for 47 survey positions. Hold Shift to step back with F6, F8 or F9. The walk keeps the current lighting and weather.

## Field guide

Build the trial first. Use Node 22 or newer, `cwebp` from libwebp, an OpenGL display and FFmpeg for the film.

```sh
node tools/districts/highcross-guide.cjs build/highcross
python3 tools/weather-film.py --highcross --build build/highcross --ffmpeg ffmpeg
```

* Open **build/highcross/Highcross.html** directly in a browser. The guide works offline. It contains 60 district photographs and a separate view from each of the 170 floors. The survey omits opponents so that the doorways and spaces remain visible.
* **Plan & floors** shows the two tested walks from each start. Choose an address, then a level and **See inside**. Select an entrance on the ground floor to see which Horrors fit with the door fully open. This tests physical clearance. A patrol may choose another route.
* Use `#photo/lights`, `#plan/D01/0` or `#room/A11/1` on the guide URL to open a particular view. The [photographs](frames.cjs) and [floor views](floors.txt) use positions in game metres. Use `--reuse` only for changes to the guide's presentation. Regenerate the photographs after changing a mesh, a texture or a camera.
* **build/highcross/Highcross.mp4** follows [24 short camera moves](walk.txt) at 1080p with the game mixer. It includes a flash of lightning. Each cut starts a new move. It takes considerably longer to cross the district on foot.

## Editing the district

Start with the [street axes](../../../tools/studio-rs/src/highcross/streets.rs), [railway](../../../tools/studio-rs/src/highcross/rail.rs) and [address directory](../../../tools/studio-rs/src/highcross/addresses.rs). The bay dimensions are in three-metre units. The same address key ties the floor programme, door plate, stairs, stock, map and contract together. Keep the footprint clear of the approaches on both sides of the street.

Place [fittings](../../../tools/studio-rs/src/highcross/fittings.rs) against a particular task. Leave a route from the door past the equipment to the rear room, stairs and supplies. The 923 search positions are candidates. A raid stocks a selection. The artwork compiler builds 144 print and material pages plus one shared stencil sheet from the directory, the [print drawings](../../../tools/districts/highcross-art.cpp) and [posters](../../../tools/districts/highcross-posters.hpp). The [weathering pass](../../../tools/districts/sign-wear.hpp) ages each metal plate, paper poster and window transfer at its printed aspect ratio. The last three strips of the address book carry shelf stock and stay outside this pass. Keep material and UV changes in step with the [district shader](../../../assets/highcross.glsl).

The [route checks](../../../tests/highcross.cpp) trace 48 cross-district walks and three lanes through the subway. The same test starts six simulated clients together and checks that each receives the correct district, movement and inventory. A separate vault crosses the limit of the original maps, where the same landing must be accepted in Highcross alone.

[Floor clearance](../../../tests/field-clearance.cpp) covers 7,661 sampled bays with doors open. For the current build the narrowest measured passage is 90.1 cm for a 72 cm player. [Street spacing](../../../tests/field-spacing.cpp) samples 24,829 road positions. About 94.1% have torso-wide cover within eight metres. Of the tested sightlines between clear points 32 m apart, 43.2% remain open.

The [patrol test](../../../tests/street-contact.cpp) tried 96 openings along each route type. By 35 seconds, players saw militia in 59 main-road runs and 33 service runs. By 90 seconds those figures were 83 and 75. Listen before cutting across the station. A quieter road can still put you within earshot of a fight.

# Street cover in Kestrel

In a long street, look for a route from a doorway to the next solid object. Leave the middle of the junction visible so players can watch the crossing. A clear lane along a bridge lets a runner choose between committing to the far bank and breaking for the nearest vehicle.

## Districts

* **Switchyard.** A rail crew has stopped on the northern crossing. The warehouse bridge has flood equipment on one bank and ballast on the other. Farther south, leave the level crossing clear and stack steel, sleepers and containers parallel to the sidings. The stacked wrecks close part of the inspection lane beside the brake shop. At the coach garage, a trestle marks the crash and a field service pickup waits beyond it.
* **Breakwater.** Route 07 is stranded on Red Sluice. A runner can use the bus body and the sandbag positions on the approach. The narrow landing stages have shore power, ballast cages and maintenance bikes. Keep the junctions with the ferry causeway open. The two additional shelters serve the Ferry Shed approach and Tide Quay. The refuse lorry collects behind the market. Fallen trees and rocks stay on land.
* **Meridian Ward.** The Far Star rank shares a stop with Route 07. Small deliveries, soup carts and phone booths belong by the late shops. Bins sit behind the flats and the larger loads go to Night Press, Transit and Despatch. The market retains a long line of fire down the carriageway. The exchange checkpoint has a second descent from the tower.

Inspect the [Switchyard post](../../docs/atlas/index.html#map?district=Y&pin=YD413), [Breakwater post](../../docs/atlas/index.html#map?district=B&pin=BD378) or [Meridian post](../../docs/atlas/index.html#map?district=M&pin=MD514) to follow either staircase.

The [address list](../../tools/studio-rs/src/dressing/addresses.rs) places the checkpoints, stock, forecourts and banks. A fitting can move up to two metres to clear an obstruction. [Traffic](../../tools/studio-rs/src/dressing/traffic.rs) projects specific stops onto a nearby kerb and fills eligible stretches according to neighbouring businesses. It checks the whole vehicle against roads, entrances, corners and other vehicles. [Verges](../../tools/studio-rs/src/dressing/verges.rs) place trees on soil or in a bed when the verge is paved.

## Model list

The [Street Works shelf](../../art/streets/README.md) adds 41 models. The [Blender project](../../art/models/Dead%20Current%20-%20Street%20Works.blend) and [atlas](../../docs/atlas/index.html#props?id=route-bus) use the same geometry.

| Family | Models |
| --- | --- |
| Transport | Route 07 single-decker, short-wheelbase 4×4, harbour pickup, rail crew pickup, field service pickup, fish market truck, linesman's truck, parcel van |
| Accidents | Stripped saloon, crumpled bonnet, three-car barricade, overturned parcel van |
| Roadworks | Corrugated drum screen, trestle and door, pinned sleepers, dented steel drum, concrete-filled drum, chocked I-beams, cracked concrete girders, ballast cage |
| Flood defence | Low sandbag wall, high defence, corner, single tied bag, burst bag, shore power with a rescue ring |
| Freight | Strapped cartons, machine crate, open-ended container, half-unloaded container, stacked containers with a passage |
| Street corners | Soup cart, metal dustbin, tipped bin with sacks, large trade bin, split tree planter, watchtower with two staircases |
| Banks | Split boulder, exposed cutting, uprooted ash, lightning-split stump |

Existing assets supply the bus shelters, telephone booths, refuse lorries, rubble, closed freight boxes, steel drums and street trees. The passenger door at one stop in each district lines up with its shelter. Only marked freight cases offer a search prompt.

The [sightline checks](../../tools/studio-rs/src/cover.rs) distinguish protection, penetrable material and open air. The lower body of a vehicle can stop a round. Rounds can pass through glass and thin corrugated steel. An open gap between girders, an empty container doorway or the space beneath a watchtower stays open.

## Placement counts

The starting point is the [tree release](https://github.com/orderandchaos-mkII/dead-current/commit/f8c5b5625546ba4cdb4f861dde917732b5d4c538). Each number counts a placement in the exported district. A wreck stack or a group of sandbags is one placement. Road vehicles include bridge traffic and exclude parking lots. Street trees exclude gardens and woodland.

| Placement | Switchyard | Breakwater | Meridian Ward |
| --- | ---: | ---: | ---: |
| Exterior props | 497 → 720 | 394 → 645 | 586 → 805 |
| Road and bridge vehicles | 39 → 80 | 28 → 80 | 50 → 91 |
| Street trees | 11 → 47 | 9 → 45 | 20 → 56 |
| Shelters | 1 → 1 | 0 → 2 | 1 → 1 |
| Route 07 buses | 2 | 3 | 2 |
| Telephone booths | 3 | 3 | 9 |
| Freight containers and stacks | 12 | 15 | 3 |
| Uprooted trees | 4 | 4 | 4 |
| Boulders and outcrops | 8 | 5 | 9 |
| Watchtowers | 1 | 1 | 1 |
| Three-car barricades | 1 | 1 | 1 |
| Refuse lorries | 1 | 1 | 1 |

## Can a player reach cover?

[Run the route test](../../tests/street-routes.cpp) to check movement along 17 corridors. It finds a continuous route inside the painted road, then moves through the actual collision in both directions at walking and sprint speeds. This covers the four canal crossings, five dock crossings, long streets and service roads.

The [directional survey](../../tools/districts/cover-access.cjs) compares 22,662 positions and axes walkable in both builds, looking each way for 45,324 trials. A pass requires a clear path to a position with solid protection against fire from the tested direction.

| Area | Trials | Crouched within 4 m | Crouched within 6.4 m | Prone within 6.4 m |
| --- | ---: | ---: | ---: | ---: |
| Crossings | 752 | 42.6% → 72.5% | 65.4% → 91.1% | 65.4% → 92.3% |
| Main roads | 9,744 | 34.0% → 43.1% | 66.4% → 76.9% | 67.9% → 85.2% |
| Lanes | 7,736 | 20.1% → 33.1% | 69.6% → 79.8% | 72.9% → 85.3% |
| Yards and aprons | 22,256 | 68.1% → 71.7% | 84.2% → 87.7% | 88.9% → 92.5% |
| Plazas | 4,836 | 63.2% → 65.6% | 81.3% → 82.7% | 85.1% → 87.9% |

Sample the centre and both lanes every two metres, then test both axes of a three-metre grid on open yards and plazas. The [game probe](../../tools/districts/cover-access.cpp) searches a 30 cm grid within 6.4 m. It tests a direct walk with normal player clearance and three rays across the head. Crouching also requires a blocked chest ray. The rays look four metres towards the threat. Penetrable surfaces give no credit. The distance budget is one second at full sprint speed. Acceleration, injury, load and enemy movement change the time available in play.

With testing enabled, build the probe and pass the old export directory containing the three `.layout.bin` files. Omit that directory to measure the current build alone.

```sh
cmake --build build --target street-routes-tests field-spacing-tests district-cover-access
ctest --test-dir build -R 'street-routes|field-spacing' --output-on-failure
node tools/districts/cover-access.cjs build /path/to/previous/districts
```

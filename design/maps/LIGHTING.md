# Street and yard lighting

Street lights lead the eye through the junctions in Highcross. In Blackpine Works, the service roads lead to brighter working areas. The verges, back routes and tree line still offer a darker way round. A light should make sense from the ground. Look for the physical fitting, where its arm points, what it lights and what cuts off the beam.

## Where the poles belong

* **Highcross** uses staggered runs on through roads and shorter one-sided runs where a loading bay, gate or projecting upper floor breaks the pavement. Leave the coach bays clear. Aim a junction lamp along the street it serves, even if the cross street is slightly closer. The market, freight yards and tram depot have separate work lights.
* **Blackpine Works** keeps the sodium runs along the haul roads. Cooler lamps identify parts of the works. Taller, hooded fittings throw light across the winch road, slag tip, shift court and loading aprons. A forest track can run into darkness between these sites.
* Check both legs of each turn on foot. A bank of evenly spaced dots can hide a blocked pavement, a door behind the pole or a fixture facing a wall. The [FHWA overview of roadway lighting](https://highways.dot.gov/safety/other/visibility/roadway-visibility-research-needs-assessment/appendix-roadway-lighting) illustrates common arrangements. The game uses its own distances for the scale of the streets and the sight lines of a raid.

## Survey on 30 December 2026

| District | Before | Current | Sodium | Mercury | Yard floods | Bases moved | Bases in roadway, before → current |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Highcross | 219 | 280 | 181 | 89 | 10 | 45 | 0 → 0 |
| Blackpine Works | 318 | 337 | 252 | 61 | 24 | 28 | 16 → 0 |

A moved base is an earlier pole with no new base within 1 cm. The two districts gained 80 poles in total. The 34 work lights include existing poles that received a different head.

| District | Median nearest pole | Closest pair | Minimum setback | Centreline samples | Within 15 m, before → current | Over 30 m, before → current |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Highcross | 24.0 m | 15.33 m | 0.515 m | 9,638 | 38.2% → 56.9% | 2,021 → 538 |
| Blackpine Works | 22.9 m | 10.96 m | 0.518 m | 9,753 | 87.3% → 90.0% | 176 → 77 |

Sample each tarmac centreline at one-metre intervals. Measure the horizontal distance to the nearest lens. For setback, measure from the base to the nearest tarmac edge, treating each road segment as a strip with rounded ends. A base more than 5 cm inside that strip fails the survey. Shared junctions contribute samples from each road. The figures measure proximity. They do not predict lux, shadow, sign spill, windows or power failures.

After building the full districts, run the [placement check](../../tools/visibility/lamps.py) from the repository root.

```sh
python3 -B tools/visibility/lamps.py
```

Edit [Highcross lighting](highcross/lighting.json) as rows of x, z, yaw in degrees and fitting type. Use `Sodium`, `Mercury` or `Apron`. In [Blackpine freight](blackpine/freight.json), use `Light` or `Flood` followed by x, z and yaw. Zero degrees points along +z and 90° along +x. The lens sits 1.40 m out from the pole. Street heads sit 5.24 m above their base, floods 5.96 m. The Rust exporter links each arm to its matching bulb. The optional `BEAM` table follows the gameplay indices in `SLMP`. Recheck the Transformer Moth encounters after moving or removing poles.

## What changes at each preset

Every preset shares the physical fixtures, outages and gameplay. Eco through Medium use the existing local lights. High and above add a directional footprint, cached shadows and scattering in the mist. Amber and cooler heads have different colours. Floods reach farther forward and have a squarer footprint. Wet surfaces pick up the reflected colour.

| Preset | Maximum nearby poles | Selection radius | Depth atlas | Mist samples per intersected beam |
| --- | ---: | ---: | ---: | ---: |
| High | 8 | 45 m | 512 × 512 | 6 |
| Ultra | 10 | 52 m | 768 × 768 | 8 |
| Cinematic | 12 | 59 m | 1024 × 1024 | 11 |

* [Light selection](../../src/pole-lights.hpp) ranks bulbs by distance. The next candidate sets a soft limit in a busy junction. A 4 × 4 tile cache retains static depth through turns. The renderer tests the lit surface and the volume of air separately, so an off-screen fitting can cast visible light.
* [Moving shadows](../../src/cast-shadows.cpp) share one live local projection. Actors and doors can cut into a pool. The projection fades out and back in over about 0.14 seconds on each side of a change. Static depth stays available during the handover.
* [Mist](../../assets/tape.frag) stops at the closest visible surface and tests the same depth atlas as the street. Rain and fog change the scatter. [John Chapman’s spotlight breakdown](https://john-chapman-graphics.blogspot.com/2013/01/good-enough-volumetrics-for-spotlights.html) explains the role of the camera ray and surface depth.
* [Windows](../../assets/scene.frag) use the viewing direction to reveal a shallow room, blind and furnishings behind sealed panes. The effect fades with distance and pixel size. Real openings retain their interiors. Rain runs on the glass and goes with it when it breaks. See [Joost van Dongen’s interior mapping paper](https://www.proun-game.com/Oogst3D/CODING/InteriorMapping/InteriorMapping.pdf) for the underlying technique.

For changes to shadow selection, repeat the [visibility and WebGL checks](../../tools/visibility/README.md) and the [handheld survey](catalogue/BUDGET.md#handheld-resolution). Walk past a lit doorway in both directions, turn with the lens behind the camera, open the door, break a pane and check a power outage. Static comparisons alone can miss a one-frame brightness change.

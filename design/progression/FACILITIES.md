# Safehouse facilities

At home, **Esc** closes an open inventory panel and returns to the Safehouse. **F** opens [Facilities](../../captures/ui/facilities.webp). **B** opens the weapon workbench for fitting and saving builds. **Tab** opens the stash and **T** opens Traders.

## First shift

1. Select **Service table → Bandage**. The starting sailcloth makes two bandages by hand in three minutes. Start the order before a run and pick it up from **Orders** afterwards.
2. Look for a bench vice, three fixing strips and a roll of tape in tool chests, service kits and freight cases. Install the **Hand crimper**. It takes four minutes with no power or fee.
3. Make two wiring looms from cable and tape. Add a motor, circuit, five fixing strips and 30 CR to build the **Six-pole dynamo**.
4. Use the hand crimper with one common organ, one brine cake and one fixing strip to make a Marrow cell. Choose a Split jaw, Venin gall, Halo eye or Sump mucus. Each cell supplies six charge. A battery for field electronics and a weapon’s energy pack serve different purposes.

## Station upgrades

Each upgrade depends on the previous tier. The station card lists its materials, any fee, required discoveries and other stations that must be operational. Follow a job or station button to the missing prerequisite. The short codes refer to the [trader jobs](CONTRACTS.md#story-gates).

| Station | Purpose | Tier 1 | Tier 2 | Tier 3 |
|---|---|---|---|---|
| Service table | Wiring, utilities, generator fuel | Hand crimper | Cable jig | Recovery cabinet · I3 |
| Cutting table | Gaskets, packs and rigs | Treadle machine | Walking foot | Sail loft |
| Medical bench | Sterile supplies and medicine | Steam kettle | Pressure pot · M2 | Sterile hood · M4 |
| Generator | Storage and concurrent powered orders | Six-pole dynamo | Twin bus | Isolated supply · I3 |
| Galley | Clean water and food | Rain filter | Ferry stove | Cold store · M3 |
| Weapons bench | Energy packs and weapon frames | Frame vice | Feed mill · V2 | Pulse lathe · V4 |
| Mod bench | Optics, modules and lights | Test lamp | Scope rail · I2 | Dark cabinet · I4 |
| Armour press | Protection and repairs | Plate form | Hot press | Sealed die · V4 |
| Dry room | Storage for components and tools | Issued | Storm shutters · V2 | Flood rack · V3 |

- A station holds one order until collected. Hand assembly has a separate slot. A generator at tiers 1, 2 and 3 stores 12, 24 and 48 charge and supports one, two and three powered orders at once. A finished order frees its power line.
- Solo timers use elapsed time even while the game is closed. A shared raid uses the host’s clock and guest profile for that session. Install a finished upgrade or collect the result at home. A full stash leaves the entire order available to collect later.
- The Dry room starts at tier 1. Tiers 2 and 3 provide 32 and 96 dedicated cells for loose components and tools. Choose **Store loose parts** to move them out of the main stash. Production draws from those shelves first.
- Extracted supply requirements measure the net amount brought home from raids. Carrying your own stock out and back earns no extra credit. Each order marked for recovered supplies spends that credit and the materials.
- Only loose stash items and Dry room stock count. Unpack bags first. For conversions, supply empty packs or unloaded, unfitted spare weapons. For repairs, choose the damaged copy in the station card. The result shows the condition after the repair.

## Reusable tools

Find a physical tool or finish its trader job to secure a loan. The loan becomes available again when an order finishes. A second tool can run another station while the first is busy. Collect your own tools with the finished order.

| Tool | Where to look | Loan |
|---|---|---|
| Cable snips | Tool chests and service kits | I1 · Time base |
| Slide gauge | Tool chests and service kits | V1 · Both ends |
| Needle meter | Recorder cases and service kits | I2 · Clock drift |
| Locking forceps | Medical stores and first aid kits | M2 · On reserve |
| Sail shears | Duffels and travel cases | V2 · Cold load |
| Lens spanner | Recorder cases and service kits | I3 · Paper trail |
| Dispensing scale | Medical stores and first aid kits | M3 · Roll call |
| Curved awl | Duffels and travel cases | V3 · Proof glass |
| Frame mandrel | Tool chests and freight cases | V3 · Proof glass |
| Rivet setter | Tool chests and freight cases | V4 · Misfire |

The separate [Trader tools](CONTRACTS.md#facilities-and-trader-tools) tab has five instant recipes for the medical tray, shell press and charge jig.

## Timed recipes

These 66 orders use the same [plans as the game](../../src/facility-plans.inc). Energy pack outputs are units of energy. The [stash index](../../captures/stash-items.webp) shows the size, weight and stack limit for each item.

### Service table

| Tier | Output | Materials | Reusable tools | Power | Minutes | Job |
|---|---|---|---|---:|---:|---|
| Hand | 2 × Bandage | Sailcloth | — | 0 | 3 | — |
| 1 | Marrow cell | Common organ, Brine cake, Fixing strip | — | 0 | 9 | — |
| 1 | Wiring loom | Cable, Tape | — | 0 | 6 | — |
| 1 | 4 × Glow stick | Brine cake, Filter paper, Fixing strip | — | 0 | 9 | — |
| 2 | 2 × Cable | Relay coil, Fixing strip | Cable snips | 1 | 12 | — |
| 2 | 4 × Echo lure | Cassette, Circuit | Cable snips | 1 | 16 | — |
| 2 | 2 × Tangle pad | Gasket set, Steel shuttle | Curved awl | 1 | 14 | — |
| 2 | 3 × Flare | Sailcloth, Tape, Brine cake, Fixing strip | — | 1 | 17 | — |
| 3 | Circuit | Cassette, Fixing strip | Cable snips, Needle meter | 1 | 22 | — |
| 3 | 3 × Marrow cell | Nerve whorl, 2 × Brine cake, 2 × Fixing strip | Needle meter | 0 | 30 | — |

### Cutting table

| Tier | Output | Materials | Reusable tools | Power | Minutes | Job |
|---|---|---|---|---:|---:|---|
| 1 | Gasket set | Sailcloth, Tape | — | 0 | 6 | — |
| 1 | Satchel | Sailcloth | — | 0 | 8 | — |
| 1 | Courier | 2 × Sailcloth | Sail shears | 0 | 18 | — |
| 1 | Sailcloth | Courier | Sail shears | 0 | 6 | — |
| 2 | Web rig | 2 × Sailcloth, Fixing strip | Cable snips, Sail shears | 0 | 26 | — |
| 2 | Survey | 3 × Sailcloth, Gasket set, Steel shuttle | Sail shears, Curved awl | 1 | 44 | — |
| 2 | Survey | Courier, Gasket set, Sailcloth | Sail shears, Curved awl | 1 | 30 | — |
| 3 | Hauler | Ballistic braid, 5 × Sailcloth, Gasket set, 3 × Fixing strip | Sail shears, Curved awl, Rivet setter | 4 | 92 | V4 |
| 3 | Hauler | Survey, Gasket set, 2 × Sailcloth, Ballistic braid | Sail shears, Curved awl, Rivet setter | 2 | 51 | V4 |

### Medical bench

| Tier | Output | Materials | Reusable tools | Power | Minutes | Job |
|---|---|---|---|---:|---:|---|
| 1 | Sterile pack | Filter paper, Brine cake | — | 0 | 6 | — |
| 1 | 2 × Patch | Sterile pack, Sailcloth | — | 0 | 12 | — |
| 2 | 4 × Antiserum | Venin gall, Sterile pack, Filter paper | Locking forceps, Dispensing scale | 1 | 19 | — |
| 2 | Trauma kit | Sterile pack, 2 × Bandage, Gasket set | Locking forceps | 1 | 33 | — |
| 2 | 4 × Fog capsule | Sump mucus, Filter paper, Gasket set | Dispensing scale | 1 | 20 | — |
| 3 | 9 × Stimulant | Nerve whorl, 2 × Sterile pack, Salts | Locking forceps, Dispensing scale | 2 | 41 | M4 |
| 3 | 3 × Filter paper | Sailcloth, Brine cake | — | 1 | 19 | — |
| 3 | 4 × Trauma kit | Split jaw, 3 × Sterile pack, 2 × Gasket set, 4 × Bandage | Locking forceps | 3 | 76 | M5 |

### Galley

| Tier | Output | Materials | Reusable tools | Power | Minutes | Job |
|---|---|---|---|---:|---:|---|
| 1 | 2 × Water | Filter paper, Brine cake | — | 0 | 7 | — |
| 2 | 2 × Salts | Brine cake, 2 × Filter paper | Dispensing scale | 0 | 8 | — |
| 2 | 4 × Ration | Pressed kelp, Water, Brine cake | — | 1 | 22 | — |
| 3 | 9 × Ration | 3 × Pressed kelp, Filter paper, Water, Brine cake | Dispensing scale | 2 | 65 | M4 |

### Weapons bench

| Tier | Output | Materials | Reusable tools | Power | Minutes | Job |
|---|---|---|---|---:|---:|---|
| 1 | Spindle bush | 2 × Fixing strip | — | 1 | 9 | — |
| 1 | Kite | Spindle bush, Fixing strip, Circuit | Slide gauge | 1 | 22 | — |
| 1 | 96 × Spark pack | Fixing strip, Relay coil | Slide gauge | 1 | 24 | — |
| 1 | 36 × Shard pack | Fixing strip, Circuit | Slide gauge | 1 | 18 | — |
| 1 | 36 × Ribbon pack | Tape, Cable | Slide gauge | 1 | 16 | — |
| 2 | Lumen | 2 × Spindle bush, Wiring loom, Fixing strip | Slide gauge, Frame mandrel | 2 | 72 | — |
| 2 | 8 × Wisp pack | 8 × Spark pack, Sump mucus, Filter paper | Frame mandrel | 1 | 23 | — |
| 2 | 36 × Ribbon pack | Cell, Tape | Needle meter | 1 | 16 | — |
| 3 | Vesper | Matched die, Spindle bush, Pulse board, Fixing strip | Slide gauge, Frame mandrel | 6 | 120 | V5 |
| 3 | 6 × Cinder pack | 6 × Shard pack, Split jaw, Kiln tile | Frame mandrel | 2 | 38 | — |
| 3 | 9 × Lace pack | 9 × Ribbon pack, Venin gall, Sterile pack | Dispensing scale, Frame mandrel | 2 | 40 | — |
| 3 | Vesper | Lumen, Pulse board, Spindle bush, Fixing strip | Slide gauge, Frame mandrel | 3 | 71 | V5 |

### Mod bench

| Tier | Output | Materials | Reusable tools | Power | Minutes | Job |
|---|---|---|---|---:|---:|---|
| 1 | Pulse board | Circuit, Cable | — | 1 | 11 | — |
| 1 | Torch | Optical blank, Fixing strip | Cable snips | 0 | 16 | — |
| 1 | Prism | 2 × Optical blank, Fixing strip, Sterile pack | Slide gauge, Lens spanner | 1 | 26 | — |
| 1 | Optical blank | Glass | Lens spanner | 0 | 13 | — |
| 2 | Reservoir | Relay coil, Pulse board, Gasket set | Needle meter | 2 | 36 | — |
| 2 | Flux | Relay coil, Pulse board, Spindle bush | Cable snips, Needle meter | 2 | 47 | — |
| 2 | Hush | Gasket set, 2 × Spindle bush, Filter paper | Frame mandrel, Rivet setter | 2 | 43 | — |
| 2 | Glass | 2 × Optical blank, Sterile pack | Slide gauge, Lens spanner | 1 | 26 | — |
| 2 | 4 × Flare bulb | Halo eye, Optical blank, Fixing strip | Lens spanner | 1 | 27 | — |
| 3 | Oracle | Delay crystal, 3 × Optical blank, Pulse board, Halo eye | Locking forceps, Lens spanner | 4 | 87 | I4 |
| 3 | Surge | Dry rotor, 2 × Relay coil, Pulse board | Needle meter, Rivet setter | 4 | 68 | — |
| 3 | Echo | Delay crystal, Cassette | Cable snips, Needle meter | 3 | 68 | — |
| 3 | Night vision | Cold cathode, Delay crystal, 3 × Optical blank, Halo eye | Needle meter, Locking forceps, Lens spanner | 5 | 115 | I5 |
| 3 | Oracle | Prism, Delay crystal, Pulse board | Locking forceps, Lens spanner | 3 | 54 | I4 |

### Armour press

| Tier | Output | Materials | Reusable tools | Power | Minutes | Job |
|---|---|---|---|---:|---:|---|
| 1 | Press panel | Kiln tile, Fixing strip | — | 1 | 13 | — |
| 1 | Shell | Kiln tile, Sailcloth, Fixing strip | — | 0 | 29 | — |
| 1 | Weave | Kiln tile, 2 × Sailcloth, Fixing strip | Sail shears, Curved awl | 1 | 38 | — |
| 1 | Weave repair +30% to 85% | Sailcloth, Fixing strip | Sail shears, Curved awl | 0 | 18 | — |
| 2 | Liner | Press panel, 2 × Sailcloth | Sail shears, Rivet setter | 1 | 25 | — |
| 2 | Sentinel | 2 × Press panel, Optical blank, 2 × Gasket set | Slide gauge, Rivet setter | 3 | 56 | — |
| 2 | Sentinel repair +40% to 90% | Optical blank, Gasket set | Slide gauge, Rivet setter | 1 | 24 | — |
| 3 | Carapace | 4 × Press panel, Ballistic braid, 2 × Gasket set, 2 × Sailcloth | Curved awl, Rivet setter | 5 | 119 | V4 |
| 3 | Carapace repair +45% to 90% | Press panel, Gasket set | Curved awl, Rivet setter | 2 | 49 | — |

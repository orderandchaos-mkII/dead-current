# Dead Current · Map asset catalogue

[Open the catalogue](index.html) directly from the checkout in a modern browser. The viewer works offline. Source links, photographs and fonts use their original paths in the repository. The game loads none of these catalogue files.

[![Studio models with district filters and triangle counts](preview.png)](index.html)

## Start with the smaller maps

[94 assets unique to the three smaller maps](small-map-assets.csv) lists 55 models, 14 building recipes, 17 wall or gate types and eight ground brushes. Each row gives the stable key, the unit being counted, one column per district and the files to keep. A building can appear in more than one district.

| District | Useful starting points | Recipe examples |
| --- | --- | --- |
| Switchyard | [Inspection post](index.html#kits?item=kit:gate), [telephone exchange](index.html#kits?item=kit:relay), [rail yard](index.html#kits?item=kit:rail) | Relay 09, spindle works, tithe barn, pump house, weighbridge, lumber mill |
| Breakwater | [Customs quay](index.html#kits?item=kit:harbour), [mill yard](index.html#kits?item=kit:sawmill), [ferry landing](index.html#kits?item=kit:ferry) | Bonded stores, drain works, ferry shed, red sluice, saw mill, lumber mill |
| Meridian Ward | [Chapel garden](index.html#kits?item=kit:chapel), [overnight high street](index.html#kits?item=kit:night) | Cold bunker, pine lodge, tide chapel |

**Try the [observation post](index.html#models?item=street:watchtower).** Turn on its cover overlay, inspect both stair runs and download the locations. Add four to the shortlist to budget 8,192 source triangles. Alternatively, start with [183 unplaced models](index.html#models?scope=unused) or [10 unused building recipes](index.html#buildings?scope=unused). Unplaced means this survey observed no matching Studio placement or fixed loot site. Runtime substitutions and procedural scenery can still use related art.

## What the numbers mean

The [full model CSV](models.csv) has 553 stable keys. It combines the first three rows below. The other sections describe assemblies, textures and plans.

| Section | Coverage | How to reuse it |
| --- | --- | --- |
| [Models](index.html#models) | 398 Studio entries. 151 District Props, 156 Street Works, 12 review models, 59 Studio fittings and 20 container types | **Copy Studio JSON** creates a new `PlacedProp` at the origin with a fresh ID. Set its position, angle and scale in the new scene. |
| [Fittings](index.html#fitted) | 80 custom fittings across 698 placements in Highcross and Blackpine | Adapt the drawing routine and its footprint together. A sampled fitting can vary by address. |
| [Other meshes](index.html#workshop) | 27 frontages, 16 crossing pieces and 32 loose finds | Adapt the older Blender parts for Studio. Loose finds are rolled in play. The viewer includes near and far pickup meshes and open states where available. |
| [Buildings](index.html#buildings) | 42 recipes across 403 sites | The example mesh shows a shell. The cost varies with the lot, storey count and finish. Select **Visit floor** to see that exact example or **Browse its floors** to compare tenants. |
| [Interiors](index.html#rooms) | 589 floor plans with furniture and loot | Export a floor as a reference for a new layout. Check entrances, stairs, furniture clearance and loot approaches in the new space. |
| [Walls & ground](index.html#brushes) | 24 wall or gate types, 11 ground brushes and a separate table of 20 generated features | Counts use resolved wall segments and authored ground strokes. Wall studies are four metres long. Open **Generated street details** to export the generator counts. |
| [Materials](index.html#materials) | 256 wall layers, 24 paper prints and two Ultra floor detail layers | Use the sampler and layer number. A sheet can contain several signs. Direct print triangle counts exclude indirect shader lookups. |
| [Kits](index.html#kits) | 16 suggested combinations | The photograph provides context. The proposed parts can come from several maps. |

There are 157 Studio models across both map sizes, 55 specific to small maps, four specific to large maps and 182 unplaced. The 711 mesh previews include variants. Avoid adding these figures together as a count of unique assets.

| Survey | Sites | Floors | Studio placements | Fitted placements | Loot sites |
| --- | ---: | ---: | ---: | ---: | ---: |
| Switchyard | 72 | 99 | 2,187 | 0 | 431 |
| Breakwater | 60 | 79 | 1,857 | 0 | 361 |
| Meridian Ward | 82 | 138 | 2,812 | 0 | 351 |
| Highcross | 105 | 170 | 5,672 | 560 | 925 |
| Blackpine Works | 84 | 103 | 3,758 | 138 | 765 |
| **All five** | **403** | **589** | **16,286** | **698** | **2,833** |

Studio placements include proxies. Container cards count searchable game sites, including sites without a Studio proxy. Freight has its own assembly. Blank usage columns indicate an untracked source. A zero indicates an observed count of zero.

## Working from a card

- Press `/` to search. Open a card, drag to rotate and use the wheel to zoom. Arrow buttons step through the current results. `Esc` closes the viewer. Copy a link from the address bar to return to an item.
- The **+** button saves to a [shortlist](index.html#saved) in this browser when local storage is available. Set quantities and use **Export CSV** to keep a portable copy. Exports include all filtered pages.
- The 56 authored cover sets show boxes and stairs. A model without this overlay can still have collision. The 16 [pipe pieces](../../../art/PIPEWORK.md) have mating sockets. Twelve models expose shelf centres. Test collision, approach and traversal at the final scale.
- [Interior cutaways](index.html#rooms?item=room:P-G04/1) mark exterior doorways in green, glazing in blue, boards in brown and stairs in amber. The loot overlay pairs each numbered site with a pink approach dot.
- **Export arrangement** gives geometry and placement references. Floor numbers start at zero. Parts are in metres relative to the building centre at ground-floor elevation, on world axes with Y up. Yaw is in radians. Plan cells are in local XZ from the slab corner. Loot and approach positions are absolute. The export retains the original corner, angle and storey height so these transforms can be reapplied. It does not change the game or create a complete importable scene.

## Source guide

| Work | Start here |
| --- | --- |
| Short and tall vegetation | [Species geometry](../../../tools/studio-rs/src/undergrowth/art.rs), [root placement](../../../tools/studio-rs/src/undergrowth.rs), [concealment and cost](../VEGETATION.md), [native movement in rain](vegetation-crossings.csv). Studio generates these plants from the finished plots. |
| Editable props and placement | [GLB library](../../../art/models/props/README.md), [Street Works](../../../art/streets/library.js), [review props](../../../art/streets/new-props.js), [Studio fittings](../../../tools/studio-rs/src/fixtures.rs), [pack builder](../../../tools/editor/export-for-rust.cjs) |
| Streets and bridges | [Road joins](../../../tools/studio-rs/src/road_solver.rs), [lamps, wires, paths and parking](../../../tools/studio-rs/src/urban_wfc.rs), [bridge members](../../../tools/studio-rs/src/bridges.rs), [mesh construction](../../../tools/studio-rs/src/mesh_builder.rs) |
| Landscape and skyline | [Playable forest](../../../tools/studio-rs/src/blackpine/forest.rs), [verges](../../../tools/studio-rs/src/dressing/verges.rs), [distant trees](../../../tools/studio-rs/src/vista_builder/forest.rs), [viaducts and mills](../../../tools/studio-rs/src/vista_builder/architecture.rs), [harbour](../../../tools/studio-rs/src/vista_builder/harbour.rs). Distant scenery needs a collision pass if brought into play. |
| Buildings and interiors | [Brush specs](../../../tools/studio-rs/src/catalogue.rs), [landmarks](../../../tools/studio-rs/src/landmarks.rs), [rooms](../../../tools/studio-rs/src/rooms/layout.rs), [upper floors](../../../tools/studio-rs/src/upper.rs), [Highcross joinery](../../../tools/studio-rs/src/highcross/joinery.rs), [Blackpine fittings](../../../tools/studio-rs/src/blackpine/fitout.rs) |
| Loot and street furniture | [Find bank](../../../src/loot-art.cpp), [containers](../../../art/containers/catalogue.json), [stock](../../../tools/studio-rs/src/stock.rs), [placement rules](../../../tools/studio-rs/src/dressing.rs), [cover](../../../tools/studio-rs/src/cover.rs) |
| Signs and finishes | [Shared surfaces](../../../tools/wall-ink.cjs), [interior prints](../../../tools/interior-prints.cjs), [Highcross art](../../../tools/districts/highcross-art.cpp), [Blackpine art](../../../tools/districts/blackpine-art.cpp), [shader](../../../assets/scene.frag) |

## Graphics and upkeep

See the [graphics budget](index.html#budget) for measured frame times, geometry, repeated props and graphics allocations. [Measurement notes](BUDGET.md) explain the limits. The shortlist estimates static copies before packing. The final exporter can share identical models. Material and geometry differences can leave a copy in the static batches. Check the packed district before committing to a layout.

Run from the repository root with Python 3.10+, `cwebp`, the Studio Rust toolchain and cached Cargo dependencies. The browser test uses the Chromium build from Playwright when installed and otherwise uses Chrome. The dependency lives in `tools/site`.

```sh
python3 -B tools/catalogue/build.py
python3 -B tools/catalogue/build.py --check
python3 -B tools/catalogue/build.py --check-retirement
node tools/catalogue/check.cjs
```

The [builder](../../../tools/catalogue/build.py) runs Studio’s [survey](../../../tools/studio-rs/src/inventory.rs) in a temporary directory. It reads the current Studio pack, game finds, packed district geometry and material files in the checkout. The last shipped surveys for retired districts stay under data/. Only the two live meshes come from the web build. Refresh those inputs after an art change. `--check` fails if the checked-in CSV or data files differ from the rebuilt results. Benchmarks are a dated measurement and need a fresh run when performance changes.

**Before retiring a map**, regenerate the survey while the recipe and game mesh are present. Keep its `data/<district>.js` file and `data/geometry.js`. A district absent from `raids::ROTATION` uses its saved survey, including the old floor plans, example shells and placements. Run `--check-retirement` to verify the same catalogue can be built with archived data for all three smaller maps. Keep the Studio library, source files and reference photographs. The compressed previews are for inspection and cannot replace the originals. Continue to keep the [street import credits](../../../tools/studio-rs/assets/raids/README.md) with the source plans.

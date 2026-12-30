# Street Works

Open [the offline catalogue](index.html) in a desktop browser. Pick a model and drag it, or focus it and use the arrow keys. R resets the view. Open the [works saloon](index.html#saloon-86) to check both boot positions. The inspection camera uses the Blender geometry with neutral lighting. District lighting, wind, wear and distance detail run in the native game.

## Changing a street front

Choose a lot in [street-plan.cjs](../../tools/districts/street-plan.cjs). Its first six fields set the building form, east and south coordinates in metres, width, depth and bearing. Local +Z faces the street. The seventh field names the tenant and the eighth accepts individual overrides. This example changes the Silt market sign while keeping the same address and collision.

```js
['parade',685.41,242.02,12.9,5,-81.35,'MARKET',{mount:'blade',tube:'blue',canopy:'rail'}]
```

* Pick a tenant from [street-kit.cjs](../../tools/districts/street-kit.cjs) for a tenement or parade. Each comes with a bracket, pictogram, tube colour, contrasting trim and canopy. Swap any one of those in the last field. [Neon](../../tools/districts/neon.cjs) draws the tubes.
* Use `null` for the tenant on a workshop or other closed building. The same last field controls windows, cabinet, cable feed, gate, paint and left or right mounting. Defaults derive from the address and the fitting. A new meter leaves the windows alone.
* Keep the cable connected to a termination. [Service fittings](../../tools/districts/street-fittings.cjs) handle the wall runs. The [clearance check](../../tools/districts/cable-clearance.cjs) measures outdoor spans in three dimensions, so lines can pass over each other at different heights.
* Run `node tests/street-kit.cjs`, rebuild the district and use the [capture instructions](../../SITE.md) to update the survey. Inspect both approaches at player height. Sealed buildings stay out of the interior and loot registers.

## Art and source

The nineteen original sheets in [concepts](concepts) cover [public transport](concepts/transit.png), [yard perimeters](concepts/boundaries.png), [vehicles](concepts/fleet.png), [roadworks](concepts/works.png), [vegetation](concepts/green.png), [joining pieces](concepts/links.png), [utilities](concepts/utilities.png), [power distribution](concepts/grid.png), [flood defences](concepts/flood.png), [shopfronts](concepts/alley.png), [freight](concepts/freight.png), [smallholdings](concepts/holdings.png), [façade details](concepts/elevation.png), [quay equipment](concepts/harbour.png), [the rail spur](concepts/siding.png), [the parish](concepts/parish.png), [live equipment](concepts/signal.png), [street cleaning](concepts/kerb.png) and [curfew posts](concepts/check.png). Developed for the coastal industrial districts of Dead Current with the built-in image generator. No third-party models or paid conversion service are needed.

Open [Dead Current - Street Works](../models/Dead%20Current%20-%20Street%20Works.blend) for the editable meshes. Each mesh has one metre per Blender unit and faces −Y. The saloon shows its rear in this direction. Make a copy before editing. The build replaces the generated shelf. Regenerate the Blender file, optional individual binary glTFs and portable mesh library from the project root.

```sh
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P tools/streets/build.py -- --glb captures/local/blender/street-glb
```

The command saves a new shelf at `captures/local/blender/Street Works.blend`. If the separate review pack is available, add `--review art/streets/new-props.js` to include its 12 meshes. Their `dc_review` property keeps them outside the 156-model street export.

Use the full path to Blender if it is outside your shell path. To export a saved copy with edits, pass `--import-file path/to/copy.blend` after the separator. Keep the original names and apply scale and rotation. Materials are named in [form.py](../../tools/streets/form.py). The integer face attribute `dc_section` selects body, close trim, boot lining, hinged lid, crown, near foliage or an interactive part. The `live` pieces appear in the catalogue. The running game supplies the animated equivalent from the same sockets. Set this attribute on new faces. The object property `dc_street` stores collision dimensions and optional lamp, foliage and hinge information. Coordinates in the property use [right, up, front]. Each collision box uses [right, front, width, depth, height, base, penetration flag].

Blender validates and triangulates each evaluated mesh. [library.js](library.js) contains indexed vertices in millimetres, palette indices, surface groups and the authoring metadata. Both the local viewer and the native offline district bake use this file. Rebuild the district trial after exporting. Neither Blender nor the viewer is required to run the game.

## Editing the street trees

[green.py](../../tools/streets/green.py) builds the salt pine in five tiers. The ash, apple and pollard willow use tapered forks with two offset rings for each mass of foliage. The willow has separate hanging folds. Keep the main silhouette in `leaf` and the smaller masses in `shoot`. Both are part of the same opaque model at all graphics settings. `Crown.fit` preserves the plot dimensions and walking clearance. Run `node tests/street-library.cjs` after export to check those dimensions, trunk collision and triangle budgets.

Blackpine's standing conifers and snags come from [stand.rs](../../tools/studio-rs/src/blackpine/stand.rs). The survey fixes the trunk location. Three overlapping whorls fill the space around the central stem. The outer boughs give each species its outline. The exporter uses the same wind weight on both faces of each folded bough so the edges stay together in a gust.

Run `cargo test --manifest-path tools/studio-rs/Cargo.toml fir_folds_clear` to check 128 variations each of fir, spruce and pine. Keep the lowest foliage at least 2.18 m above the foot of the tree and the complete mesh within 316 triangles. The native `streets-detail` test checks that the nearby detail pass only adds building fittings. A second layer of leaves at the camera makes the silhouette change as you walk.

The [district exporter](../../tools/studio-rs/src/mesh_builder/finishes.rs) assigns the canopy finish to the street trees. The [scene shader](../../assets/scene.frag) paints cool shadow and warm edges on the crown. Reeds and hedges use some of the same inks and keep their own lighting.

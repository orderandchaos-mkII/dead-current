# Street Works

Open [the offline catalogue](index.html) in a desktop browser. Pick a model and drag it, or focus it and use the arrow keys. R resets the view. Open the [works saloon](index.html#saloon-86) to check both boot positions. The inspection camera uses the Blender geometry with neutral lighting. District lighting, wind, wear and distance detail run in the native game.

## Art and source

The nineteen original sheets in [concepts](concepts) cover [public transport](concepts/transit.png), [yard perimeters](concepts/boundaries.png), [vehicles](concepts/fleet.png), [roadworks](concepts/works.png), [vegetation](concepts/green.png), [joining pieces](concepts/links.png), [utilities](concepts/utilities.png), [power distribution](concepts/grid.png), [flood defences](concepts/flood.png), [shopfronts](concepts/alley.png), [freight](concepts/freight.png), [smallholdings](concepts/holdings.png), [façade details](concepts/elevation.png), [quay equipment](concepts/harbour.png), [the rail spur](concepts/siding.png), [the parish](concepts/parish.png), [live equipment](concepts/signal.png), [street cleaning](concepts/kerb.png) and [curfew posts](concepts/check.png). Developed for the coastal industrial districts of Dead Current with the built-in image generator. No third-party models or paid conversion service are needed.

The editable local shelf is `captures/local/blender/Street Works.blend`. Each mesh has one metre per Blender unit and faces −Y. The saloon shows its rear in this direction. Make a copy before editing. The build replaces the generated shelf. Regenerate the Blender file, optional individual binary glTFs and portable mesh library from the project root.

```sh
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P tools/streets/build.py -- --glb captures/local/blender/street-glb
```

Use the full path to Blender if it is outside your shell path. To export a saved copy with edits, pass `--import-file path/to/copy.blend` after the separator. Keep the original names and apply scale and rotation. Materials are named in [form.py](../../tools/streets/form.py). The integer face attribute `dc_section` selects body, close trim, boot lining, hinged lid, crown, near foliage or an interactive part. The `live` pieces appear in the catalogue. The running game supplies the animated equivalent from the same sockets. Set this attribute on new faces. The object property `dc_street` stores collision dimensions and optional lamp, foliage and hinge information. Coordinates in the property use [right, up, front]. Each collision box uses [right, front, width, depth, height, base, penetration flag].

Blender validates and triangulates each evaluated mesh. [library.js](library.js) contains indexed vertices in millimetres, palette indices, surface groups and the authoring metadata. Both the local viewer and the native offline district bake use this file. Rebuild the district trial after exporting. Neither Blender nor the viewer is required to run the game.

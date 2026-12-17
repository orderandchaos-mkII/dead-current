# Models for Dead Current

Open one of the three local Blender projects below. Use **File → Save As** before editing. All three files have been checked in Blender 5.3.1. All authoring, validation and baking run locally. The game loads packed assets and draws its live characters in C++.

| Project | Contents | In-game check |
| --- | --- | --- |
| [District Props](art/models/Dead%20Current%20-%20District%20Props.blend) | 151 editable objects with named pigments, pipe sockets and loot markers | [Kestrel and Silt Marsh patrol posts](captures/squads/squads.png) |
| [Characters](art/models/Dead%20Current%20-%20Characters.blend) | Eight fitted outfits, a fitting mannequin, four shared actions, 16 packed illustrations and 24 static comparison meshes | Safehouse → Field Archive → Motion Study |
| [Crossings](art/models/Dead%20Current%20-%20Crossings.blend) | Sixteen location pieces for gates, ferry landings, the service lift and district details | [Eight exits](captures/Thresholds.png) |
| [Stash](art/models/Dead%20Current%20-%20Stash.blend) | 70 editable items and two removable silhouette details. Each module supplies both loose and fitted views. | [Modular builds](captures/ui/modular-icons.png) · [All items](captures/stash-items.png) |
| [Hollow studies](captures/hollows/pack.png) | Four live creature forms built by [the native renderer](src/apparitions.cpp) | Safehouse → Field Archive → The Hollow → Field Recordings |

For district props and characters, one Blender unit is one metre. The [icon studio](art/icons/README.md) frames each illustration separately and shares a fixed projection across fitted parts. Blender uses +Z up and −Y forward. The game and GLBs use +Y up and +Z forward. Keep the origin fixed when changing an asset. Check colours and silhouettes in the game, where the ink pass, emissive lighting, rain and fog are applied.

## District props

The [prop catalogue](art/models/props/README.md) lists triangle ceilings, dimensions and GLB links for all 151 meshes. One copy of each totals 66,021 triangles. The shelf includes six vehicles, eight workshop machines, a boiler set, domestic and street furniture, electronics, service cabinets and Flood Authority field gear. The [16 pipe modules](art/PIPEWORK.md) have 34 sockets. Twelve furniture meshes have 19 marked support surfaces.

| District | Named prop types | Placements including pipe pieces | Full district bake |
| --- | ---: | ---: | ---: |
| Kestrel | 126 | 336 | 382,472 triangles in 375 batches |
| Silt Marsh | 104 | 270 | 366,288 triangles in 365 batches |

The two bakes use 147 distinct library meshes. `shelves`, `pipe-offset`, `pipe-return` and `pipe-riser` are available for future placements. The totals for the full districts also include terrain, foliage and architecture. The [district baker](tools/geometry.cjs) builds walkable structures, doors and collision from map data. The shelf's `relay-shell` is a small closed building. Wall art uses 24 prints from [four illustrated sheets](art/prints/) packed in `assets/prints.bin.gz`.

The [crossing kit](tools/thresholds.py) is a separate Blender library. [Placement](tools/thresholds.cjs) uses the same district coordinates as [the exit volumes](src/game.hpp). The native baker reads [the mesh export](art/models/native/crossings.json.gz). Regenerate both districts after changing it. Blender stays out of the executable.

### Walls, doors and the floodwall

[Dead Current - Frontages.blend](art/models/Dead%20Current%20-%20Frontages.blend) contains 27 editable pieces. There are 23 architectural details, three shapes of [salt growth](captures/Floodwall.png) and a braced signal mast. The projections on the floodwall have broad bases that cross the top of their supporting slab. The masts stand on roofs. [Sliding leaves](src/gates.hpp) and their catches follow the host's door travel.

Edit the marked meshes in local space. Preserve their origins, `dc_facade` metadata, palette materials and the existing object names. The exporter evaluates modifiers and limits each mesh to 800 non-degenerate triangles. [Site finishes](tools/facades.cjs) select different interior and exterior surfaces. [Wall ink](tools/wall-ink.cjs) draws six repeating plates for tile, formwork, steel, timber, brick and wired glass. Run the following from the project root after saving edits.

```sh
blender -b "art/models/Dead Current - Frontages.blend" --python-exit-code 1 --python tools/frontages.py -- --export
node tools/wall-ink.cjs
node tools/geometry.cjs
node tools/geometry.cjs silt
cmake --build build --target dead-current
ctest --test-dir build --output-on-failure -R 'facade|arrival|gate|navigation'
```

The Blender export writes `art/models/native/frontages.json.gz`. Keep it together with the edited source and both district bakes. The decorative trim has no separate collision. Changes to the walkable envelope also require a change to the [district geometry](tools/geometry.cjs).

### Change a prop

In a copy such as `art/my-workshop.blend`, edit a named mesh in Edit Mode. Preserve its local floor, material names and any child markers. Return to Object Mode and save. Run the following from the project root with Node.js and Blender installed.

```sh
node tools/blender-props.cjs --dry-run art/my-workshop.blend saloon
node tools/blender-props.cjs art/my-workshop.blend saloon
node tools/blender-props.cjs --check
```

The second command installs a validated override at `art/overrides/props/saloon.json`. Existing conflicting edits require explicit replacement. See [the Blender prop workflow](art/BLENDER-PROPS.md) for backups, multiple objects and recovery. All placements of the same name inherit the edit. The importer keeps flat faces and palette materials. Custom shaders, textures and collision changes require separate work.

After reviewing the override, rebuild the GLBs, packed districts and native executable. These commands replace generated files. Use your configured CMake build directory.

```sh
node tools/export-props.cjs
node tools/geometry.cjs
node tools/geometry.cjs silt
cmake --build build --target dead-current --parallel 2
```

Restart the rebuilt game and visit an existing placement. Check clearance, ground contact, sight lines and interaction distance. The packed worlds are `assets/kestrel.bin.gz` and `assets/silt.bin.gz`. Rendering uses the packed triangles, so saving a Blender project alone leaves the game unchanged.

The [prop registry](tools/prop-kit.cjs) checks local overrides first. Its base library includes 135 code-built meshes and 16 Blender exports in [life](art/life/), [hides](art/hides/), [circuit](art/circuit/) and [watch](art/watch/). Adding a new prop name needs a registry entry and a map placement. An override replaces an existing name.

## Characters

The **Motion Lab** scene opens with Lamplighter visible for review. In **Skins**, enable one outfit at a time for both viewport and render. The other scenes show Rival scavengers, Courier and Authority, and Native LODs. The **Ink references** collection holds a face and full-body study for each outfit. The timeline plays at 30 fps with Idle at frame 1, Walk at 97, Crouch at 157 and Search at 217.

| Role | Archive name and GLB stem |
| --- | --- |
| Courier | Wire Runner (`courier`) |
| Flood Authority | Flood Warden (`warden`), Canal Constable (`constable`), Marsh Patrol (`marsh-patrol`) |
| Rival scavengers | Lamplighter (`lamplighter`), Mire Runner (`mire-runner`), Switchback (`switchback`), Linekeeper (`linekeeper`) |

The [standing meshes](art/models/native/README.md) are snapshots of the live C++ outfits at 2, 14 and 36 metres. The renderer changes detail at 10 and 24 metres. The [fitted meshes](art/models/skinned/README.md) are empty-handed, weighted outfits sharing the [26-joint Courier rig](art/models/rig/README.md). The motion bank in `assets/motions.bin.gz` supplies archive playback, nearby rival search animations and close-up human ragdoll skins. Ordinary live poses and equipment still come from [figures.cpp](src/figures.cpp).

**Character edits currently need a separate integration step.** The Blender project is a fitting and animation workspace. The prop importer handles static district meshes only. The [motion baker](tools/motions.py) expects all eight generated skins to share the exact joint hierarchy, bind data, animation channels and clip timing. A general Blender glTF export can change that layout. Keep custom rig work in a separate project. The current rig has no garment simulation or dedicated finger controls beyond the thumb and grouped fingers. Check elbows, knees and coat panels in extreme poses.

Rasp, Venin, Halo and Canker use a separate six-legged body and [articulated fall simulation](src/ragdoll.cpp). The human Blender project contains no Hollow rigs. See the [native encounter captures](captures/encounters/) for creature effects.

## Verify or rebuild the libraries

These checks leave the source art intact. Run them from the project root. The character checks require a configured native build, Python 3 and the development dependencies described in the [fitted outfit guide](art/models/skinned/README.md).

```sh
node tools/export-props.cjs --check
node tests/pipe-network.cjs
node tests/blender-props.cjs "art/models/Dead Current - District Props.blend"
cmake --build build --target export-figures
build/export-figures --check
python3 -B tools/rig-reference.py --check
python3 -B tools/bind-outfits.py --check
python3 -B tools/motions.py --check
```

To verify the character project, use `blender` on PATH or set `BLENDER` to the executable. On macOS it is usually `/Applications/Blender.app/Contents/MacOS/Blender`.

```sh
"${BLENDER:-blender}" --background --factory-startup --disable-autoexec --python-exit-code 1 \
  --python tools/characters-blender.py -- --verify --output "art/models/Dead Current - Characters.blend"
```

To build fresh workspaces from the local GLBs, choose unused output names. This recreates the library scenes and does not merge handmade changes.

```sh
"${BLENDER:-blender}" --background --factory-startup --disable-autoexec --python-exit-code 1 \
  --python tools/props-blender.py -- --output captures/local/blender/new-district-props.blend
"${BLENDER:-blender}" --background --factory-startup --disable-autoexec --python-exit-code 1 \
  --python tools/characters-blender.py -- --output captures/local/blender/new-characters.blend
```

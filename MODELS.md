# Models for Dead Current

Open any project in Blender 5.3.1 and use **File → Save As** for a working copy. The eight libraries contain **818 editable meshes**. Choose **Current File** in the Asset Browser to find a model, then use Edit Mode to inspect its edges. The [wireframe comparison](captures/Retopology.webp) shows the same poses before and after retopology. The [mesh report](art/models/topology.csv) gives counts for every asset.

On macOS, double-click [Generate Models.command](Generate%20Models.command) to open District Props. From the project root, run `./"Generate Models.command" creatures` to open Creatures. The launcher accepts `props`, `characters`, `creatures`, `streets`, `stash`, `finds`, `frontages` and `crossings`. It opens the saved library without rebuilding it.

![Eight Blender libraries with each example split between surface colour and editable edges](captures/Model-Libraries.webp)

| Project | Meshes | Quads | Contents |
| --- | ---: | ---: | --- |
| [Characters](art/models/Dead%20Current%20-%20Characters.blend) | 33 | 26,397 | Eight fitted outfits, a mannequin and 24 native poses. Nine actions share the 26-joint rig. |
| [Creatures](art/models/Dead%20Current%20-%20Creatures.blend) | 82 | 35,704 | 18 [Throughborn](art/models/throughborn/README.md) poses, 12 [Hollow](captures/hollows/pack.webp) poses, Choir, Undertide and 50 modular anatomy meshes. |
| [District Props](art/models/Dead%20Current%20-%20District%20Props.blend) | 151 | 26,715 | Vehicles, equipment, furniture and pipework with pigment names, sockets and loot markers. |
| [Street Works](art/models/Dead%20Current%20-%20Street%20Works.blend) | 168 | 51,560 | 156 [street models](art/streets/README.md) plus 12 separate review models. Only the first 156 enter the street export. |
| [Stash](art/models/Dead%20Current%20-%20Stash.blend) | 142 | 71,355 | [134 items](captures/stash-items.webp) and eight removable iron sights drive 338 [inventory views](art/icons/README.md). |
| [Finds](art/models/Dead%20Current%20-%20Finds.blend) | 199 | 47,264 | Five textured originals, 50 workshop models and 144 near and far meshes for pickups and searchable containers. |
| [Frontages](art/models/Dead%20Current%20-%20Frontages.blend) | 27 | 2,239 | [Walls, doorways, salt growth and a mast](#walls-doors-and-the-floodwall). |
| [Crossings](art/models/Dead%20Current%20-%20Crossings.blend) | 16 | 3,936 | Gates, landings and lift parts from the original eight exits. See the [12 current outdoor exits](captures/Thresholds.webp). |

## Compare every mesh

Open [Topology in the Field Atlas](docs/atlas/index.html#topology) or choose **Compare topology** in the Prop viewer or Turntables. The [gallery](captures/Topology-Viewer.webp) starts with the three examples from the comparison image. Search by model name, part, pose or detail level. Filtering by library updates the totals at the top.

Each row shows the painted surface, the original face boundaries in orange and the rebuilt boundaries in mint. The same points, pose and camera drive all three. Original quads and larger polygons keep their outlines. Dividing a large face into quads can increase the editable face count while leaving the rendered surface unchanged.

Drag any view to turn the whole row. Select a mesh to see both vertex, face and quad counts. **Compare** enlarges the two wire views. **Save PNG** includes all three views at the current angle. **Share** copies the selection, filters and camera into a link. A local link works only where the same site is available.

## Editing the mesh

The [Blender tools](tools/retopology.py) join matching edges, keep moving sections and incompatible skin weights separate, and preserve colour, UVs and normals at face corners. Quad strips follow the existing surface. Triangles remain at bends, seams and detail where joining would change the surface. Some flat-shaded meshes have a **Render facets** modifier. Leave it off in the viewport to edit the quads and on for the final render.

Across the eight projects, **716,649 input vertices became 431,688 editable vertices**. Face counts went from 519,943 to 381,906, including 265,170 quads. These totals count each mesh once, including separate detail levels, states and studies. They exclude linked previews and the studio scenery. The inputs come from the current generators, GLBs and game data. Counts start after import and removal of hidden mating faces. Splitting surfaces that touch only at a point can increase the vertex count of an individual mesh.

GLBs and the engine still use triangles. The reduction in Blender vertices measures editing complexity. Frame costs depend on the live pose, detail level and visible scenery. The new crossing export removes 52 internal triangles from the windmill and sluice. The other surfaces retain their render triangles through the topology pass.

For district props and characters, one Blender unit is one metre. The [icon studio](art/icons/README.md) frames each illustration separately and shares a fixed projection across fitted parts. Blender uses +Z up and −Y forward. The game and GLBs use +Y up and +Z forward. Keep the origin fixed when changing an asset. Check colours and silhouettes in the game, where the ink pass, emissive lighting, rain and fog are applied.

## Coverage check

Run `python3 -B tools/check-art.py` from the repository root to check the native icon atlas against the rendered plates, the loose loot table and relic exceptions against the near and far meshes, both states of each container, the field archive, its web copy and the model libraries. The check reports individual concept drawings separately. Props that went straight to Blender have no requirement for an inventory icon. A drawing alone cannot pass the pickup check.

The Field Archive groups Rasp, Venin, Halo and Canker under The Hollow. All four now have a separate body and headshot. To rebuild the archive after changing a drawing, compile `tools/folio.cpp` with the command at the top of that file and run `build/folio art assets/folio.bin`. Refresh the browser build before running the coverage check.

## District props

The [prop catalogue](art/models/props/README.md) lists triangle ceilings, dimensions and GLB links for all 151 meshes. One copy of each totals 61,103 triangles. The shelf includes six vehicles, eight workshop machines, a boiler set, domestic and street furniture, electronics, service cabinets and Flood Authority field gear. The [16 pipe modules](art/PIPEWORK.md) have 34 sockets. Twelve furniture meshes have 19 marked support surfaces.

| District | Named prop types | Placements including pipe pieces | Fixed-coordinate test bake |
| --- | ---: | ---: | ---: |
| Kestrel | 126 | 336 | 359,309 triangles in 375 batches |
| Silt Marsh | 104 | 270 | 354,994 triangles in 365 batches |

The two bakes use 147 distinct library meshes. `shelves`, `pipe-offset`, `pipe-return` and `pipe-riser` are available for future placements. The totals include terrain, foliage and architecture. CMake builds the larger live districts separately with [the district baker](tools/districts/bake.cjs). The [district baker](tools/geometry.cjs) builds walkable structures, doors and collision from map data. The shelf's `relay-shell` is a small closed building. Wall art uses 24 prints from [four illustrated sheets](art/prints/) packed in `assets/prints.bin.gz`.

The current game builds the [Return Array](src/portal-fx.hpp) at each outdoor exit and service lift from the [live portal state](src/game.hpp). The [crossing kit](tools/thresholds.py) is a separate Blender library for the original two layouts. [Placement](tools/thresholds.cjs) uses the same district coordinates as [the exit volumes](src/game.hpp). The native baker reads [the mesh export](art/models/native/crossings.json.gz). After changing it, run both geometry commands below. Keep the generated `src/world.inc` and `src/silt.inc` with their matching packed districts. Hidden cache lids use vertex offsets into those files.

### Walls, doors and the floodwall

[Dead Current - Frontages.blend](art/models/Dead%20Current%20-%20Frontages.blend) contains 27 editable pieces. There are 23 architectural details, three shapes of [salt growth](captures/Floodwall.webp) and a braced signal mast. The projections on the floodwall have broad bases that cross the top of their supporting slab. The masts stand on roofs. [Sliding leaves](src/gates.hpp) and their catches follow the host's door travel.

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

## Finds and containers

Open **Finds** and switch scenes with the Scene selector. **Workshop** holds the textured sources, reconstructed containers and local alternatives. **Containers** holds 20 designs in closed and open states, each at two distances. **Pickups** holds both detail levels for 32 loose items. The last two scenes are editable copies of the game bank.

Edit the meshes in local space. Keep the lowest point on the floor, retain the UV map and preserve the `dc_index`, `dc_lod` and `dc_searched` properties. The shelf position has no effect on placement in a raid. Export a working copy to a new file and inspect it before replacing the bank. An untouched project reproduces the bank exactly.

```sh
"${BLENDER:-blender}" -b "art/models/Dead Current - Finds.blend" --disable-autoexec --python-exit-code 1 \
  -P tools/loot-meshes.py -- --export-bank build/finds.bin.gz
cmp assets/finds.bin.gz build/finds.bin.gz
```

Use `--from-bank --studio` to rebuild the library from shipped data. Running the generator without these flags regenerates the bank from the detailed recipes and Stash. Blender's simplifier can choose different edges when the editable topology changes.

## Characters

[Review all 23 characters](captures/Cast-Studies.webp) · [Render the split-screen studies](tools/reel/turntables/README.md) · [Throughborn snapshots](art/models/throughborn/README.md)

### Geometry review

These figures compare earlier game builds and animation costs. The [editable mesh counts](art/models/topology.csv) measure the separate Blender pass.

| Meshes measured | Earlier triangles | Current triangles | Method |
| --- | ---: | ---: | --- |
| Six original Horrors | 48,376 | 32,149 | Sum of close-up peaks |
| Nine visitors | 70,637 | 44,300 | Sum of close-up peaks |
| Three militia and five raiders | 29,176 | 20,354 | Sum of close-up peaks |
| 32 loose items | 38,732 | 20,838 | Both detail levels |
| 20 searchable containers | 47,960 | 39,503 | Both detail levels, sealed and opened |
| District prop library | 66,021 | 61,103 | One per design |
| Kestrel | 381,970 | 359,309 | Whole district file |
| Silt Marsh | 365,954 | 354,994 | Whole district file |

The 23 close-up sequences use **34.7% fewer triangles**. The comparison already includes the streamlined Kiln Ox on both sides. Separately, the detailed Ox went from 10,906 to 5,324 triangles up close and 2,917 to 2,206 at distance. The original rigid body used 4,281 up close. The game selects a detail level and discards unseen scenery, so district totals exceed the work in a typical frame.

The [per-character measurements](art/models/pose-costs.csv) cover 82 sequences. On the development Mac, the sum of the 23 close-up median CPU times fell from 3.74 ms to 1.95 ms (47.9%). Each entry gives the median across five paired runs with alternating order. These figures describe [pose construction](#measure-the-cost-of-a-pose). A timing for one of every character in isolation cannot predict frame rate in a raid. Attack and rest counts differ as mouths, eyes and bags open.

The exporter now rejects collapsed triangles. Motion checks cover the visitor limits at two distances and the human stride at three distances. For a visual check, watch the front of the Operator’s apron at full stride, the straps on the luggage creature, the edges of the moth wings and the knee under each long coat. Fitted clothing still permits some overlap in extreme ragdoll poses.

### Fitting and motion

The **Motion Lab** scene opens with Lamplighter visible for review. In **Skins**, enable one outfit at a time for both viewport and render. The other scenes show Rival scavengers, Courier and Authority, and Native LODs. The **Ink references** collection holds a face and full-body study for each outfit. The 30 fps timeline runs for 528 frames. Jump to Idle at frame 1, Walk at 97, Crouch at 157, Search at 217, Run at 301, Prone at 349, Crawl at 409, TurnL at 481 or TurnR at 505.

| Role | Archive name and GLB stem |
| --- | --- |
| Courier | Wire Runner (`courier`) |
| Flood Authority | Flood Warden (`warden`), Canal Constable (`constable`), Marsh Patrol (`marsh-patrol`) |
| Rival scavengers | Lamplighter (`lamplighter`), Mire Runner (`mire-runner`), Switchback (`switchback`), Linekeeper (`linekeeper`) |

The [standing meshes](art/models/native/README.md) are snapshots of the live C++ outfits at 2, 14 and 36 metres. The renderer changes detail at 10 and 24 metres. The [fitted meshes](art/models/skinned/README.md) are empty-handed, weighted outfits sharing the [26-joint Courier rig](art/models/rig/README.md). The motion bank in `assets/motions.bin.gz` supplies archive playback, nearby rival search animations and close-up human ragdoll skins. Ordinary live poses and equipment still come from [figures.cpp](src/figures.cpp).

**Character edits currently need a separate integration step.** The Blender project is a fitting and animation workspace. The prop importer handles static district meshes only. The [motion baker](tools/motions.py) expects all eight generated skins to share the exact joint hierarchy, bind data, animation channels and clip timing. A general Blender glTF export can change that layout. Keep custom rig work in a separate project. The current rig has no garment simulation or dedicated finger controls beyond the thumb and grouped fingers. Check elbows, knees and coat panels in extreme poses.

Rasp, Venin, Halo and Canker use a separate six-legged body and [articulated fall simulation](src/ragdoll.cpp). The **Creatures** library has static samples of those forms at 2, 20 and 36 metres. The game animates them in C++. The Anatomy scene contains editable ring meshes for 25 parts at two detail levels. See the [native encounter captures](captures/encounters/) for creature effects.

To revise an anatomy part, edit its mesh in local space and keep its `dc_part` and `dc_lod` properties. Keep the surface closed and apply any modifiers, rotation and scale. Use the existing material names to assign colours. The exporter uses the original triangle order to bake the shading. An untouched library reproduces the creature bank exactly.

```sh
"${BLENDER:-blender}" -b "art/models/Dead Current - Creatures.blend" --disable-autoexec --python-exit-code 1 \
  -P tools/horror-meshes.py -- --export-bank build/horrors.bin.gz
cmp assets/horrors.bin.gz build/horrors.bin.gz
```

## Measure the cost of a pose

Build the optional CPU benchmark in Release mode. Run on an idle machine with the same power settings and compare the same animation, distance and asset set between revisions.

```sh
cmake --build build --target posebench
build/posebench assets > build/poses.csv
```

Each row has 64 warm-up frames and eight repeats of a 64-frame sequence. Counts cover the vertices emitted for one model. Times measure CPU generation of that geometry, excluding level traversal, GPU upload and drawing. The Choir and Undertide use the close archive study. Other rows exercise live construction at 4, 20 or 36 metres, visitor strikes or a separate fitted walk. Use a full raid on the target hardware to measure frame rate.

## Verify or rebuild the libraries

These checks leave the source art intact. Run them from the project root. The character checks require a configured native build, Python 3 and the development dependencies described in the [fitted outfit guide](art/models/skinned/README.md).

```sh
node tools/export-props.cjs --check
node tests/pipe-network.cjs
node tests/blender-props.cjs "art/models/Dead Current - District Props.blend"
cmake --build build --target export-figures
build/export-figures --check
build/export-figures --check --throughborn
python3 -B tools/rig-reference.py --check
python3 -B tools/bind-outfits.py --check
python3 -B tools/motions.py --check
```

To verify the eight libraries and the character timeline, use `blender` on PATH or set `BLENDER` to the executable. On macOS it is usually `/Applications/Blender.app/Contents/MacOS/Blender`.

```sh
"${BLENDER:-blender}" -b --factory-startup --disable-autoexec --python-exit-code 1 -P tests/blender-topology.py
"${BLENDER:-blender}" -b --factory-startup --disable-autoexec --python-exit-code 1 -P tools/site/topology.py -- --check
python3 -B tools/render-icons.py --check --blend "art/models/Dead Current - Stash.blend"
"${BLENDER:-blender}" --background --factory-startup --disable-autoexec --python-exit-code 1 \
  --python tools/characters-blender.py -- --verify --output "art/models/Dead Current - Characters.blend"
```

The [topology test](tests/blender-topology.py) opens the eight saved projects and compares their surfaces with fresh imports of all 207 GLBs. It checks the mesh structure, materials, corner normals, UVs, colours and skin weights, then compares deformations at 30 frames across nine actions. It also rebuilds the pickup and creature banks in a temporary directory and compares the decoded bytes with the game data. Add `-- --write` to update the CSV after a deliberate rebuild.

To build fresh workspaces from the local GLBs and banks, choose unused output names. This recreates the library scenes and does not merge handmade changes.

```sh
"${BLENDER:-blender}" --background --factory-startup --disable-autoexec --python-exit-code 1 \
  --python tools/props-blender.py -- --output captures/local/blender/new-district-props.blend
"${BLENDER:-blender}" --background --factory-startup --disable-autoexec --python-exit-code 1 \
  --python tools/characters-blender.py -- --output captures/local/blender/new-characters.blend
build/export-figures --horrors captures/local/blender/horrors
"${BLENDER:-blender}" -b --factory-startup --disable-autoexec --python-exit-code 1 \
  -P tools/horror-meshes.py -- --check --studies captures/local/blender/horrors --studio captures/local/blender/new-creatures.blend
"${BLENDER:-blender}" -b --factory-startup --disable-autoexec --python-exit-code 1 \
  -P tools/loot-meshes.py -- --from-bank --studio captures/local/blender/new-finds.blend
```

See the [street](art/streets/README.md#art-and-source) and [inventory](art/icons/README.md) tools for those libraries. The architecture generators `tools/frontages.py` and `tools/thresholds.py` accept `--create` for a missing project. Keep your working copies separate from generated files.

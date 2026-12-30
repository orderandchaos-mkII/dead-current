# Dead Current · Stash illustration studio

[Editable Blender shelf](../models/Dead%20Current%20-%20Stash.blend) · [Batch tool](../../tools/render-icons.py) · [All 173 items](../../captures/stash-items.webp) · [Lighting comparison](../../captures/ui/stash-lighting.webp)

[![Eight weapon frames with five modules each](../../captures/ui/modular-icons.webp)](../../captures/ui/fitted-stash.webp)

## Render just what changed

Run these commands from the project root. The batch tool uses Python 3.9+ and a local Blender installation. It looks for `BLENDER`, then `blender` on PATH, then the standard macOS app. The shelf was made and checked with Blender 5.3.1. The game only loads the packed atlas.

```sh
python3 tools/render-icons.py --list
python3 tools/render-icons.py --items Torch --dry-run
python3 tools/render-icons.py --items Lumen Torch
python3 tools/render-icons.py --group medical ammo
python3 tools/render-icons.py --changed
python3 tools/render-icons.py --check
```

| Selection | What renders |
|---|---|
| `--items Torch` | One loose Torch and a fitted view for each of the eight frames. |
| `--items Lumen Torch` | The Lumen, its alternate body, its fitted views and the other Torch views. 41 images including the loose Torch. |
| `--items QuickMag` | The Pull tab magazine and its six fitted views. The two shotguns have no magazine socket. |
| `--items Glass` | The loose Glass and eight combined window variants. |
| `--group medical ammo` | Six medical items and all sixteen ammunition stacks. |
| `--group paper` | Eight folded, illustrated scraps from the districts. |
| `--group research` | All 29 specimens, including both possible finds for each of the 14 killable forms and the shared Nerve whorl. |
| `--group weapons mods` | Eight frames, 32 weapon modules, NightGlass, Liner and all 204 fitted layers. |
| `--group packs --changed` | Only missing, changed or damaged pack icons. |
| `--all` | All 377 images, even when the cache is current. |

Names are case insensitive. Catalogue keys, quoted display names, numeric IDs and comma-separated lists work. Multiple selectors form a union. With no filters the default is `--changed`. Explicit selections force those renders unless you add `--changed`. A normal batch then repacks all cached images into [the runtime atlas](../../assets/items.bin.gz). Unchanged PNGs retain their original bytes and timestamps.

**Refresh the installed asset copy** after a bake. Use the first command for the executable or the second for the Finder bundle. Relaunch the game to pick up the atlas.

```sh
cmake --build build --target dead-current
cmake --build build --target mac-app
```

## Edit a model

1. Open [Dead Current - Stash.blend](../models/Dead%20Current%20-%20Stash.blend) and save a working copy. Choose a named item in the Outliner. Use **Frame Selected** to focus on it. The shelf contains one master per item and separate iron sights for each weapon.
2. Edit the mesh in place. Keep the object name, `dc_item` and `dc_origin`. Preserve the placement of fitted parts relative to the shelf origin. Transforms, evaluated mesh modifiers, material viewport colours and the material property `dc_glow` feed the renderer. A shared material can change multiple items. Duplicate a material before making a local colour edit.
3. Save the file and pass its path to `--blend`. Use `--changed` to check each evaluated mesh, the palette slots it uses and the objects under its contact shadow. A save or camera move in the Blender editor alone does not invalidate other items.

```sh
shelf="art/models/Dead Current - Stash.blend"
python3 tools/render-icons.py --blend "$shelf" --changed --dry-run
python3 tools/render-icons.py --blend "$shelf" --changed
python3 tools/render-icons.py --blend "$shelf" --items Torch
python3 tools/render-icons.py --blend "$shelf" --check
```

Use the same `--blend` when re-rendering your edits. Omitting it builds the selected images from the project recipes and the exported native geometry. The icon shelf affects inventory illustrations. Edits there do not change gameplay or the live 3D workbench meshes.

Each weapon uses its own body mesh for bare and fitted drawings. The `.irons` objects appear on the bare silhouette. The Prism, Oracle and Glass masters are combined at bake time when silhouettes overlap. Lance moves the mounted muzzle forward, so those variants have their own placements. All fitted views are registered to the host camera. A single edited Torch therefore updates its loose illustration and every compatible view.

## Light and ink

[![The same meshes under three light rigs, shown at two scales](../../captures/ui/stash-lighting.webp)](studio.json)

| Preset | Intent |
|---|---|
| [Relay](studio.json) | Production. A warm upper-left key keeps enamel and cloth distinct. Violet shadows, a cyan edge and a soft rose reflection separate dark forms from the category paper. |
| [Sodium](sodium.json) | A lower amber key and restrained teal rim for a lamp-lit interior. |
| [Ultraviolet](ultraviolet.json) | A cyan key and magenta rim for a stronger neon cast. |

Try a treatment without touching the production images. This writes only the selected transparent PNGs and a local index.

```sh
python3 tools/render-icons.py --items Survey Torch Visor Oracle \
  --lighting art/icons/ultraviolet.json --no-pack --cache build/light-test
```

Use `--cache` with `--no-pack` for isolated previews. On its own, `--no-pack` still updates the normal PNG cache. A shared production lighting change invalidates the whole catalogue. Preview a few items first, then bake the final treatment consistently. A mismatched rig between a base and its overlays can make the seams visible.

- The key direction uses camera coordinates. Positive X points right, positive Y points up, positive Z faces the viewer. The rig uses RGB multipliers, apart from the 8-bit `ink_colour`.
- Set the large forms with `key_colour`, `fill_colour` and `contrast`. Check light cloth and the luminous bulb for clipping. Adjust `rim_strength`, `bounce_strength`, `emission` and `contact_strength` on dark parts.
- `outline` is the ink radius in output pixels. `hatching`, `wear` and `grain` control the print texture. The production setting of three samples per axis gives nine surface samples per pixel.
- Loose items use their own `dc_camera` and `dc_roll`. All fitted pieces use `device_camera` and `device_roll_degrees`. The renderer rejects clipped images. Keep the same projection across layers.

With the [offscreen dependencies](../../captures/README.md#reproduce) installed, compare all three rigs or inspect the native UI with these commands. Proofs appear in `captures/local/native/`. The comparison builds its alternate atlases in temporary directories.

```sh
sh tools/compare-icons.sh
sh tools/capture.sh --items
sh tools/capture.sh --tour --kits
sh tools/capture.sh --tour --supplies
```

## Check the fit

[Frame landmarks](../../src/device-fit.hpp) position the hands, the magazine well and the upper and lower rails. Positive Z points toward the emitter. When moving a fitting, update its shared landmark first. The [socket geometry](../../src/device-sockets.inc), reload pose, fitted illustrations and Armoury pins should all line up.

```sh
cmake --build build --target device-tests device-fit-tests export-icons
ctest --test-dir build --output-on-failure -R '^device(-fit)?$'
./build/device-fit-tests 512
```

The [fit test](../../tests/device-fit.cpp) probes the openings and rail teeth, checks compatible pairs, then samples the actual gloves, sleeves and moving parts during handling. At rest and during movement, leave at least one finger radius between the gloves and adjacent fittings. Intended contact with a held grip or a pack being inserted is checked for intersections. The last command samples reloads and strides more densely. Inspect both sides of the Shrike with Drum, Rake and QuickMag fitted. Its spool should sit under the yellow housing with a visible tail behind it.

## How the pipeline works

[The native exporter](../../tools/export-icons.cpp) writes [the catalogue](catalogue.json), [device geometry](devices.json.gz), [glove poses](hands.json.gz) and [fitting pins, jaw ranges and separation paths](mounts.json) from the same item data and mesh builder as the workbench. The [Blender entry point](../../tools/stash/bake.py) also builds [supplies](../../tools/blender-supplies.py), [ammunition](../../tools/stash/loads.py), [gear](../../tools/stash/wearables.py) [keys and facility parts](../../tools/stash/workshop.py) and [other items](../../tools/stash/objects.py). After changing native art, refresh the source extracts. To generate a new editable shelf, give `--library` a new filename. It stages the file alongside the render and refuses to overwrite an existing project.

```sh
cmake --build build --target export-icons
./build/export-icons art/icons
python3 tools/render-icons.py --changed
python3 tools/render-icons.py --library captures/local/blender/new-shelf.blend --cache captures/local/blender/new-plates --no-pack
```

[The studio renderer](../../tools/stash/studio.py) casts orthographic rays against evaluated Blender triangles. Depth and normals drive banded shading, contact shadows, occlusion and ink contours. The [cache](plates/index.json) records the crop offset, mesh signature, recipe fingerprint and PNG digest for each image. The [packer](../../tools/stash/catalog.py) stages and validates the images before publishing a 1024 × 2048 RGBA sheet with four pixels of padding on each edge.

[The game](../../src/catalogue.hpp) selects registered layers for each kit, fits the combined bounds once and rotates the group around a common centre. Category paper and UI labels stay upright. The runtime combines 173 standalone images and 204 fitted layers into 2,221,344 valid weapon assemblies. Each accepts four ammunition types. The eight coil layers replace the visible winding on the four long arms. The [earlier ink edition](../ink-items/ink-edition.bin.gz) is preserved separately.

The web Armoury uses the same 28 resting glove poses as the game. Each frame has one trigger hand. Each supported foregrip and the bare handguard have their own support hand. The two sidearms use a two-handed brace. The exporter keeps these shapes separate from the icon plates. The fit tests compare both hands across all valid pairs, check the sleeve opening and sample the movement between fitted and exploded views.

## Print the field catalogue

The [nine field plates](../armoury) include one profile for each weapon and an
[index of the modules](../armoury/modules.webp). Each WebP is 2400 × 3000 pixels.
The press renders the editable meshes again at print scale. It uses the game’s
fonts, the site’s local Chromium installation and `cwebp`.

```sh
blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python tools/stash/press.py -- build/press
node tools/stash/armoury.cjs build/press
```

Append frame names such as `Keel Morrow` to the second command to print just
those pages. `Modules` selects the index. To update the homepage workbench,
build the native simulation and run the following commands. The sampler
exports a selection of sockets plus every compatible coil, magazine mod and ammunition type. Its full-size preview layers
use three times the resolution of the in-game cutouts.

```sh
cmake --build build --target sim
node tools/site/media.cjs --gear --press
```

Set `DC_BUILD_DIR` for a separate CMake build or `BLENDER` for a custom
Blender executable. The `--gear` switch leaves other marketing media alone.

Refresh the interactive Armoury after exporting the models, inventory plates and sampler. Set `DC_ARMOURY_BUILD` if the CMake build is outside `build`.

```sh
cmake --build build --target armoury-catalogue
node tools/site/armoury.cjs
node tools/site/check-armoury.cjs
```

## Verify or recover

```sh
python3 tools/render-icons.py --check
python3 tools/render-icons.py --pack-only --output build/items.bin.gz
python3 -B tests/icon_batch.py build/export-icons --blender
ctest --test-dir build -R 'icon-batch|inventory-art|stowed|gear-and-ui' --output-on-failure
```

`--check` verifies the recipe fingerprints, PNG hashes and decompressed runtime bytes. Add `--blend` to verify a saved artist file too. `--pack-only` can rebuild the atlas from a complete cache without starting Blender. Re-render damaged PNGs by item name. The optional Blender test edits a temporary Torch, checks that only nine plates change and restores the original result in a temporary cache. Native tests check the registration of every valid build and render each solo and pair, plus a sample of larger builds, in both orientations.

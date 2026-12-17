# Dead Current · Stash illustration studio

[Editable Blender shelf](../models/Dead%20Current%20-%20Stash.blend) · [Batch tool](../../tools/render-icons.py) · [All 70 items](../../captures/stash-items.png) · [Lighting comparison](../../captures/ui/stash-lighting.png)

[![Eight builds made from the same three frames and their shared modules](../../captures/ui/modular-icons.png)](../../captures/ui/fitted-stash.png)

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
| `--items Torch` | The loose Torch and the Kite, Lumen and Vesper layers. Four images. |
| `--items Lumen Torch` | The Lumen, its alternate body, its fitted views and the other Torch views. Fifteen images including the loose Torch. |
| `--items Glass` | The loose Glass and the three combined window variants. |
| `--group medical ammo` | Six medical items and all six energy stacks. |
| `--group papers` | Eight folded, illustrated scraps from the two districts. |
| `--group research` | Five specimens from the Throughborn. |
| `--group weapons mods` | Three frames, eleven loose gear modules and all 21 fitted layers. |
| `--group packs --changed` | Only missing, changed or damaged pack icons. |
| `--all` | All 91 images, even when the cache is current. |

Names are case insensitive. Catalogue keys, quoted display names, numeric IDs and comma-separated lists work. Multiple selectors form a union. With no filters the default is `--changed`. Explicit selections force those renders unless you add `--changed`. A normal batch then repacks all cached images into [the runtime atlas](../../assets/items.bin.gz). Unchanged PNGs retain their original bytes and timestamps.

**Refresh the installed asset copy** after a bake. Use the first command for the executable or the second for the Finder bundle. Relaunch the game to pick up the atlas.

```sh
cmake --build build --target dead-current
cmake --build build --target mac-app
```

## Edit a model

1. Open [Dead Current - Stash.blend](../models/Dead%20Current%20-%20Stash.blend) and save a working copy. Choose a named item in the Outliner. Use **Frame Selected** to focus on it. The shelf contains one master per item and two separate stock details.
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

Each Lumen and Vesper uses its own body mesh for both bare and fitted drawings. The two `.stock` objects add detail to the bare silhouette. The Prism, Oracle and Glass masters are combined at bake time when silhouettes overlap. All fitted views are registered to the host camera. A single edited Torch therefore updates its loose illustration and every compatible view.

## Light and ink

[![The same meshes under three light rigs, shown at two scales](../../captures/ui/stash-lighting.png)](studio.json)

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

## How the pipeline works

[The native exporter](../../tools/export-icons.cpp) writes [the catalogue](catalogue.json) and [device geometry](devices.json.gz) from the same item data and mesh builder as the workbench. The [Blender entry point](../../tools/stash/bake.py) also builds [supplies](../../tools/blender-supplies.py), [gear](../../tools/stash/wearables.py) and [other items](../../tools/stash/objects.py). After changing native art, refresh the source extracts. To generate a new editable shelf, give `--library` a new filename. It stages the file alongside the render and refuses to overwrite an existing project.

```sh
cmake --build build --target export-icons
./build/export-icons art/icons
python3 tools/render-icons.py --changed
python3 tools/render-icons.py --library captures/local/blender/new-shelf.blend --cache captures/local/blender/new-plates --no-pack
```

[The studio renderer](../../tools/stash/studio.py) casts orthographic rays against evaluated Blender triangles. Depth and normals drive banded shading, contact shadows, occlusion and ink contours. The [cache](plates/index.json) records the crop offset, mesh signature, recipe fingerprint and PNG digest for each image. The [packer](../../tools/stash/catalog.py) stages and validates the images before publishing a 1024 × 1024 RGBA sheet with four pixels of padding on each edge.

[The game](../../src/catalogue.hpp) selects registered layers for each kit, fits the combined bounds once and rotates the group around a common centre. Category paper and UI labels stay upright. The runtime needs 70 standalone images and 21 fitted layers for 150 assemblies. Each assembly holds either charge type for 300 valid combinations. The [earlier ink edition](../ink-items/ink-edition.bin.gz) is preserved separately.

## Verify or recover

```sh
python3 tools/render-icons.py --check
python3 tools/render-icons.py --pack-only --output build/items.bin.gz
python3 -B tests/icon_batch.py build/export-icons --blender
ctest --test-dir build -R 'icon-batch|inventory-art|stowed|gear-and-ui' --output-on-failure
```

`--check` verifies the recipe fingerprints, PNG hashes and decompressed runtime bytes. Add `--blend` to verify a saved artist file too. `--pack-only` can rebuild the atlas from a complete cache without starting Blender. Re-render damaged PNGs by item name. The optional Blender test edits a temporary Torch, checks that only four files change and restores the original result in a temporary cache. Native tests exercise every valid build in both orientations.

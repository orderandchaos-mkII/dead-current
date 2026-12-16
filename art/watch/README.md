# Flood Authority props

The pennant shows a sluice above two waterlines. The duty log has one unsigned row. The open breakfast tin refers to the Flood Warden’s [archive entry](../../src/archive.cpp).

| Blender object | Size in metres (W × H × D) | Triangles | Mount |
| --- | --- | ---: | --- |
| `authority-flag` | 1.136 × 1.552 × 0.229 | 536 | Rear pads against the wall |
| `watch-log` | 0.355 × 0.446 × 0.077 | 200 | Back of the clipboard against the wall |
| `sentry-radio` | 0.507 × 0.778 × 0.398 | 416 | Feet on the bench, allow room for the aerial |
| `ration-tin` | 0.209 × 0.192 × 0.176 | 156 | Base on the bench |

[Placement data](../../tools/watch.cjs) keeps all four objects decorative. Each district adds 3,688 triangles with no new collision or loot sites. The flags identify the approaches even when the patrol has moved on.

| District | Pennant and log | Pennant outside, radio and tin inside |
| --- | --- | --- |
| Kestrel | Relay 09 road container, Bonded store | Spindle works, Cold bunker |
| Silt Marsh | Tide chapel, Tithe barn | Drain works, Red sluice |

Keep the tagged loot space clear when moving objects along a bench. The Red sluice console has a raised worktop 57 mm above its cargo block.

## Extraction cabinets

The [municipal service set](../circuit/) uses a split amber bolt on the `service-panel` (912 triangles) and the `circuit-badge` (104 triangles) above both sides of each gate. [Placement data](../../tools/circuit.cjs) pairs two panels with Farm road in Kestrel and two with Reed ferry in Silt Marsh.

Keep the cabinet origin at the centre of its base. Its black 0.48 × 0.14 m lens sits 1.42 m above grade and 0.268 m forward. The game draws the live indicator 0.282 m forward. Keep [interaction coordinates](../../src/game.hpp) in sync if a panel moves.

## Local Blender review

From the repository root, choose a fresh output path. Substitute `circuit` for `watch` throughout to review the cabinets. Blender uses Z up and −Y forward. The export converts to Y up and +Z forward.

```sh
blender -b --factory-startup --python-exit-code 1 -P tools/blender-watch.py -- --output captures/local/blender/watch.blend
node tools/blender-props.cjs --dry-run --out art/watch captures/local/blender/watch.blend
node tools/blender-props.cjs --check --out art/watch
```

The dry run compares the selected meshes with the checked-in JSON. Use the [district prop workflow](../BLENDER-PROPS.md) to install artist overrides and rebuild the shelf.

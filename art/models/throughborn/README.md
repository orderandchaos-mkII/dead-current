# Throughborn geometry

The [field photographs](../../../captures/Throughborn.webp) show these builds in the game. Each export is a snapshot of the live mesh in a neutral pose. Open the [Creatures library](../Dead%20Current%20-%20Creatures.blend) for editable versions of both detail levels and the 50 anatomy parts. The GLBs contain the render triangles. The game poses its joints, pieces of luggage and appendages at runtime. The exports contain no baked animation.

| Creature | Near triangles | Distant triangles |
| --- | ---: | ---: |
| Night Operator | [2,890](caller-lod0.glb) | [1,252](caller-lod2.glb) |
| Listener | [2,539](listener-lod0.glb) | [1,437](listener-lod2.glb) |
| Relay Hart | [3,761](hart-lod0.glb) | [2,488](hart-lod2.glb) |
| Lost Property Man | [9,765](porter-lod0.glb) | [2,828](porter-lod2.glb) |
| Night Bell | [5,112](bell-lod0.glb) | [2,797](bell-lod2.glb) |
| Transformer Moth | [6,543](moth-lod0.glb) | [3,029](moth-lod2.glb) |
| Toll Collector | [2,401](toll-lod0.glb) | [1,161](toll-lod2.glb) |
| Negative | [5,963](negative-lod0.glb) | [3,256](negative-lod2.glb) |
| Kiln Ox | [5,324](kiln-lod0.glb) | [2,206](kiln-lod2.glb) |

The [encounter notes](../../../THROUGHBORN.md) describe attacks and triggers. The [figure exporter](../../../src/figures.cpp) and [in-game viewer](../../../src/horror-studies.cpp) use the same construction and pose code.

# Native character reference meshes

These 24 self-contained glTF 2.0 files come directly from the C++ character renderer in [figures.cpp](../../../src/figures.cpp). Each shows one procedural outfit in its standing pose. The game computes movement and equipment changes live. These snapshots contain no skeletons, animation clips or external textures. See [the Blender projects and native model workflow](../../../MODELS.md).

Each model uses metres, +Y up and +Z forward. It includes vertex colours, normals, two-sided materials and emissive accents. Its node metadata records faction, equipment bits, level of detail and sample distance. In-game ink shading, weather and lighting are applied by the game and will differ in an external viewer.

| Outfit | Role | LOD 0 at 2 m | LOD 1 at 14 m | LOD 2 at 36 m |
| --- | --- | ---: | ---: | ---: |
| [Courier](courier-lod0.glb) | Player | 3,634 | 388 | 232 |
| [Warden](warden-lod0.glb) | Authority | 3,530 | 334 | 190 |
| [Constable](constable-lod0.glb) | Authority | 3,620 | 396 | 220 |
| [Marsh Patrol](marsh-patrol-lod0.glb) | Authority | 3,515 | 456 | 268 |
| [Lamplighter](lamplighter-lod0.glb) | Scavenger | 3,848 | 600 | 360 |
| [Mire Runner](mire-runner-lod0.glb) | Scavenger | 3,785 | 577 | 276 |
| [Switchback](switchback-lod0.glb) | Scavenger | 3,574 | 622 | 304 |
| [Linekeeper](linekeeper-lod0.glb) | Scavenger | 3,634 | 604 | 324 |

Counts are triangles. Within 10 metres, curved helmets, folded cloth, worn edges and layered optics give each survivor a distinct profile. The renderer switches to simpler geometry at 10 and 24 metres. Each file ends in `-lod0.glb`, `-lod1.glb` or `-lod2.glb`.

## Rival scavengers

![Native renderer view of Lamplighter, Mire Runner, Switchback and Linekeeper against the Silt Marsh chapel](scavengers.png)

The four rivals are staged together here for comparison. Each district gives them separate routes. In faction 3, bits 4 and 5 of `Actor::look` select the outfit. The low four bits encode gear and active lighting. The exported models use the daytime spawn loadouts in [scav.cpp](../../../src/scav.cpp).

| Outfit ID | Daytime look | Character | Visual cues |
| ---: | --- | --- | --- |
| 0 | `0x05` | [Lamplighter](../../characters/lamplighter.png) | Dusty rose hood, green lenses, battery and bedroll |
| 1 | `0x16` | [Mire Runner](../../characters/mire-runner.png) | Ochre rain cape, broad brim, crate and landing net |
| 2 | `0x24` | [Switchback](../../characters/switchback.png) | Indigo jacket, raised mint goggles, rescue poles and a pink rope coil |
| 3 | `0x37` | [Linekeeper](../../characters/linekeeper.png) | Amber goggles, silver plait, wine scarf and copper loop aerial |

## Rebuild and verify

From the project root with a configured build, run the following commands. The first builds the offline tool. The second checks all 24 fixtures against freshly posed geometry without writing files.

```sh
cmake --build build --target export-figures
build/export-figures --check
```

To regenerate the fixtures after an outfit change, run `build/export-figures`. To compare an experiment side by side first, supply a different output directory such as `build/export-figures build/comparison`.

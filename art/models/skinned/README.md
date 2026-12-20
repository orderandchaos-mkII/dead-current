# Eight fitted outfits

Each glTF 2.0 file includes a dressed, empty-handed human in a relaxed A-pose, the [shared 26-joint rig](../rig/README.md), and nine actions named Idle, Walk, Crouch, Search, Run, Prone, Crawl, TurnL and TurnR. The meshes come from the native character generator. The [static LOD fixtures](../native/README.md) separately show the original standing poses and held equipment.

| Outfit | Role | Vertices | Triangles |
| --- | --- | ---: | ---: |
| [Courier](courier.glb) | Player | 5,035 | 3,222 |
| [Warden](warden.glb) | Authority | 4,949 | 3,138 |
| [Constable](constable.glb) | Authority | 4,775 | 3,094 |
| [Marsh Patrol](marsh-patrol.glb) | Authority | 5,119 | 3,221 |
| [Lamplighter](lamplighter.glb) | Scavenger | 5,774 | 3,402 |
| [Mire Runner](mire-runner.glb) | Scavenger | 5,601 | 3,353 |
| [Switchback](switchback.glb) | Scavenger | 5,576 | 3,432 |
| [Linekeeper](linekeeper.glb) | Scavenger | 5,558 | 3,412 |

## Fit and playback

The [character workspace](../Dead%20Current%20-%20Characters.blend) combines the retopologized outfits, the shared mannequin and the packed concept art. The [mesh report](../topology.csv) lists the editable counts. Each fitted outfit and its preview share the same mesh.

Import a GLB and choose **Rest Position** on the armature for fitting. Use **Pose Position** for playback at 30 fps. The raw GLB uses metres, +Y up and +Z forward. The character's left side is +X and uses the `.L` suffix.

All 25 deforming joints have weighted vertices. Each glove uses one hand joint, a separate thumb and a shared joint for four fingers. Packs follow Chest and helmets follow Head. The two front coat panels track their respective legs. The back panel shares weights at its centre seam. Cloth, hose and braid motion uses joint blending. Overlapping garments may intersect in extreme poses.

Materials use vertex colours and separate emissive accents. The files contain no external textures or UV maps. Vertex counts include splits for hard edges, colours and materials.

## Rebuild and check

The [offline exporter](../../../tools/bind-outfits.py) requires Python 3, a C++17 compiler, SDL3 development headers, OpenGL headers and `pkg-config`. It builds a temporary [capture tool](../../../tools/bind-outfits.cpp) that enables garment tags in [figures.cpp](../../../src/figures.cpp). Game builds skip those tags. The source rig supplies the bind transforms, hierarchy and animation samples.

Run these checks from the repository root. They leave the GLBs intact.

```sh
python3 tools/rig-reference.py --check
python3 tools/bind-outfits.py --check
```

To preview an edit, run `python3 tools/bind-outfits.py --out captures/local/blender/outfit-preview`. Running it without options replaces all eight GLBs in this directory. Keep hand-edited files elsewhere. After accepting a revision, rebuild the native motion bank with `python3 tools/motions.py` and verify it with `python3 tools/motions.py --check`.

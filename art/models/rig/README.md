# Courier rig

[courier-rig.glb](courier-rig.glb) is a self-contained glTF 2.0 starter rig for fitting clothes and testing animation. The original rain-suit mannequin has a relaxed A pose, a helmet and visor, gloved hands, a radio, belt pouches and boots.

![Five views of the courier mannequin showing the bind pose and four movement samples](poses.png)

From left to right, the preview shows the A pose, Idle, Walk, Crouch and Search. Each view uses the same scale and floor height. The preview uses its own lighting and flat shading.

## Open in Blender

1. Set the scene to 30 fps. Choose **File → Import → glTF 2.0** and select `courier-rig.glb`.
2. Select the `CourierRig` armature. Use **Rest Position** in its data properties to fit garments to the A pose. The mesh object is `Courier`.
3. Switch back to **Pose Position**. In the **Action Editor**, select an action and set the playback range from the table. The last key duplicates the first, so the playback ranges omit it.

The [Characters project](../Dead%20Current%20-%20Characters.blend) includes the retopologized mannequin and all nine actions. The separate GLB starts with Idle. The raw GLB uses metres, +Y up, +Z forward and +X to the character’s left. Blender displays the imported figure with +Z up and −Y forward. Left and right suffixes follow the character.

| Action | Duration | Playback at 30 fps | Motion |
| --- | ---: | ---: | --- |
| Idle | 3.2 s | 0–95 | Breathing, small weight shift and a glance |
| Walk | 1.0 s | 0–29 | Two steps in place with opposite arm swing and heel-to-toe contact |
| Crouch | 2.0 s | 0–59 | Lower, hold, return to standing with both boots planted |
| Search | 2.8 s | 0–83 | Bend forward, turn the head and alternate reaches |
| Run | 0.8 s | 0–23 | Run in place |
| Prone | 2.0 s | 0–59 | Lower through a crouch to the ground and stand up |
| Crawl | 1.2 s | 0–35 | Alternate low reaches |
| TurnL | 0.8 s | 0–23 | Turn left |
| TurnR | 0.8 s | 0–23 | Turn right |

`Root` stays at the origin. To preview travel, move the armature forward 0.8 m over one Walk cycle. The legs use a two-segment solve baked into local joint rotations. Add separate controls for interactive inverse kinematics.

## Fit another outfit

The starting dimensions follow [Renderer::human](../../../src/figures.cpp) and [Actor::eye](../../../src/game.hpp). Both soles sit at ground level. The helmet crown is 1.781 m high, the pelvis is at 0.900 m and the shoulder joints are 0.372 m apart. Each thigh and shin measures 0.418 m. Standing and crouched eye heights are approximately 1.62 m and 1.04 m.

The skeleton has 26 joints. The 25 weighted bones include a separate thumb and one joint for the four fingers of each hand. The GLB contains 2,718 vertices and 3,736 triangles. Blender uses 2,062 vertices, 1,796 quads and 144 triangles for the same mannequin. Each vertex uses one or two bones. The 12 material slots are editable without external textures. The mesh has no UV layout.

Fit new garments in the rest pose, preserve the bone names and hierarchy, and transfer or paint weights on the new mesh. Check the shoulders, elbows, hip folds and knees through Crouch and Search. The suit consists of overlapping pieces that may intersect in extreme poses. For examples using the same skeleton, see [the fitted outfits](../skinned/) and [their binding tool](../../../tools/bind-outfits.py).

## Verify and rebuild

From the repository root, check the saved file without writing anything.

```sh
python3 tools/rig-reference.py --check
```

The [generator and checker](../../../tools/rig-reference.py) use the Python standard library. The checker reads the saved joint hierarchy, inverse bind matrices, vertex attributes and animation samples. It checks bind drift, triangle winding, weights, orientation, continuity, eye heights, gait and ground contact. It evaluates each key and the midpoint between adjacent keys. The maximum measured ground error in the supplied file is 3.4 mm during the prone transition.

To try a change in a separate file, pass an output path. Running the generator without arguments replaces the reference GLB. Keep custom edits in a separate project.

```sh
python3 tools/rig-reference.py captures/local/blender/courier-test.glb
python3 tools/rig-reference.py --check captures/local/blender/courier-test.glb
```

The checker expects this generator’s layout. The GLB is an interchange asset. Native motion data is built separately from the fitted outfits.

# Dead Current · Native captures

These stills come from the game’s C++ renderer at fixed camera positions and times. The offscreen harness uses ANGLE and SwiftShader. The scenes are staged for repeatability. They do not measure frame rate on an integrated GPU.

## Dead Current in 30 seconds

[Watch the showreel](Dead-Current-Share.mp4) · [The Last Broadcast, music only](audio/The-Last-Broadcast.wav) · [Title art](Dead-Current-Title.png)

[![Dead Current, the eclipse above the relay](Dead-Current-Title.png)](Dead-Current-Share.mp4)

The short follows a scavenger from a flickering lodge monitor to Relay 09, a patrol and the chapel. Its cameras run inside the native renderer. The warehouse patrol uses a seeded raid and the other encounters are staged. The score and game effects were mixed in stereo at 48 kHz. [Rebuild the short locally](../tools/reel/README.md).

## Start here

[Fresh runner](base.png) · [Mara](traders.png) · [Loadout](loadout.png) · [Workbench](bench.png) · [Map selection](briefing.png) · [Settings](settings.png)

![Kit for a new runner](loadout.png)

## Inventory

[![Modular inventory builds, from the bare frame to five fitted parts](ui/modular-icons.png)](ui/fitted-stash.png)

[Main stash](ui/fitted-stash.png) · [Field loot](ui/fitted-raid.png) · [Backpack](ui/fitted-bag.png) · [Exchange preview](ui/fitted-exchange.png) · [Lighting comparison](ui/stash-lighting.png) · [Blender and batch guide](../art/icons/README.md)

[All 53 illustrated items](stash-items.png) · [Energy stacks at four sizes](items/ammo-art.png) · [Stash](ui/ammo-stash.png) · [Independent copies](ui/ammo-copies.png) · [Quick-use supplies](ui/ammo-bandages.png)

| Action | Capture |
|---|---|
| Split and merge | [Drag](ui/ammo-drag.png) · [Quantity picker](ui/ammo-split.png) · [Field loot](ui/ammo-loot.png) |
| Open a backpack | [Outer bag](ui/packed-bag.png) · [Inner bag](ui/nested-bag.png) |
| Restock | [Ion’s lots](ui/ammo-trader.png) · [Exchange](ui/ammo-exchange.png) · [Reserve](ui/ammo-reserve.png) · [Raid HUD](ui/ammo-hud.png) |
| Assess damage | [Equipment condition](ui/armour-kit.png) · [Field health](ui/armour-health.png) · [Stash condition](ui/armour-stash.png) |

## Districts

The five [first](field-1.png), [second](field-2.png), [third](field-3.png), [fourth](field-4.png) and [fifth](field-5.png) contact sheets cover sixty viewpoints across both maps. Each camera position is checked against the district collision geometry before rendering.

- [Kestrel](map.png) · [Spindle Works](factory.png) · [Pines](forest.png) · [Service forecourt](raid/forecourt.png) · [Parts rack](raid/raid-parts-rack.png)
- [Silt Marsh](silt-map.png) · [Chapel](chapel.png) · [Rose window](raid/raid-rose-window.png) · [Ferry](raid/raid-ferry.png)
- [Blackout](night.png) · [Torch](torch.png) · [Flare](flare.png) · [Rival lamps](rival-lights.png)
- [Kestrel crossing](routes/kestrel-route.png) · [Marsh crossing](routes/marsh-route.png) · [Radio pickup](routes/marsh-call.png) · [Extraction](routes/kestrel-leaving.png)

## Movement, clues and encounters

- [Field Archive](archive.png) · [Hoods](blender/heads.png) · [Pose checks](blender/poses.png) · [Mire Runner turntable](blender/mire-runner-orbit.png)
- [Guard groups](squads/squads.png) · [Patrol](squads/squad-patrol.png) · [Guarded interiors](squads/squad-interiors.png)
- [Hollows](hollows/pack.png) · [Warning](encounters/encounter-warning.png) · [Flight](encounters/encounter-flight.png) · [Smoke](encounters/encounter-smoke.png) · [Tangle pad](encounters/encounter-tangle.png) · [Fall](hollows/fall.png)
- [Rasp](audio/recording-rasp.png) · [Venin](audio/recording-venin.png) · [Halo](audio/recording-halo.png) · [Canker](audio/recording-canker.png) · [Stereo listening room](../art/audio/README.md)

## Reproduce

The optional capture tool needs the ANGLE EGL, GLESv2 and SwiftShader libraries plus libpng. The helper finds a local installation on the development Mac or uses `ANGLE_DIR`. The resulting files go to `build/render/`. The installed game uses SDL3 and desktop OpenGL.

```sh
sh tools/capture.sh --tour --kits
sh tools/capture.sh --tour --supplies
sh tools/capture.sh --items
sh tools/capture.sh --bags
sh tools/compare-icons.sh
sh tools/capture.sh --tour --overview
sh tools/capture.sh --tour --squads
sh tools/capture.sh --tour --field
sh tools/capture.sh --tour --encounters
sh tools/capture.sh --tour --recordings
```

For a self-contained resource check on macOS, build the app and pass `--packaged` first. This reads from the signed app’s Resources folder and writes to `build/app-render/`.

```sh
cmake --build build --target mac-app
sh tools/capture.sh --packaged --tour --supplies
sh tools/capture.sh --packaged
```

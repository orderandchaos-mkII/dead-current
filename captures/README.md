# Dead Current · Native captures

These stills come from the game’s C++ renderer at fixed camera positions and times. The offscreen harness uses ANGLE and SwiftShader. The scenes are staged for repeatability. They do not measure frame rate on an integrated GPU.

## Cast studies

[All 23 characters](Cast-Studies.jpg) · [Recording and viewer guide](../tools/reel/turntables/README.md)

Open `captures/local/turntables/final/index.html` after recording. The left figure makes one turn in a fixed pose while the right figure moves in place. The viewer can repeat a single action at quarter speed. The working movies stay local.

[Preview the promo cards](Cast-Films.jpg) · [Make the three scored films](../tools/reel/turntables/README.md#scored-films)

## The Throughborn

[Watch the 30-second promo](Dead-Current-Throughborn.mp4) · [English captions](Dead-Current-Throughborn.vtt) · [Channel Seven, music only](audio/Channel-Seven.wav) · [Title art](Throughborn-Title.png) · [Rebuild the cut](../tools/reel/seven/README.md)

Lost Property Man. Relay Hart. The Listener. Night Bell. The Negative. The Choir. Transformer Moth.

The Choir arrives at 18.33 seconds. Watch the seven masks as the station lights change. The last shot of the Choir, just before the wings fill the frame, is the end of the same grab.

## Dead Current in 30 seconds

[Watch the showreel](Dead-Current-Share.mp4) · [The Last Broadcast, music only](audio/The-Last-Broadcast.wav) · [Title art](Dead-Current-Title.png)

[![Dead Current, the eclipse above the relay](Dead-Current-Title.png)](Dead-Current-Share.mp4)

The short follows Mire from the approach to Relay 09 into the flood channels. The patrol, camera moves and impacts are staged inside the native renderer. Both perspectives of the closing Undertide attack follow a seeded encounter. The score and game effects were mixed in stereo at 48 kHz. [Rebuild the short locally](../tools/reel/README.md).

## Local review files

All new working captures go under `captures/local/`, outside the build tree and ignored by Git. The gallery below contains selected release stills.

| Folder under `local/` | Contents |
| --- | --- |
| `native/`, `packaged/` | Full resolution game frames from the checkout or packaged app |
| `clips/`, `sequences/` | Review movies and source sequences for investigations, Throughborn, falls, melee and the Choir |
| `audio/dialogue/` | Open `review/index.html` for 1,200 performances with dry, gear and room previews. The `#undertide` view compares both sides of a grab |
| `turntables/promos/` | The Horrors, Flood Authority and The Raiders with original synth music. Smaller copies are in `share/` |
| `turntables/final/` | Offline review player, action timings and one movie per Horror, militia uniform and playable raider |
| `seven/` | The Throughborn master, 720p copy, intro cards, native camera rolls, score and decoded review frames |
| `audio/`, `showreel/` | Stems, mixes, title sequences and showreel proofs |
| `blender/`, `review/` | Authoring renders and comparisons |
| `site/` | Browser checks and layouts |

`collection.csv` records the move of the earlier working material. Clearing the build tree leaves the local review files in place.

## Start here

[Choose a raider](roster.png) · [Voice wheel](voice-wheel.png) · [Horror guide](horror-guide.png) · [Fresh runner](base.png) · [Mara](traders.png) · [Loadout](loadout.png) · [Workbench](bench.png) · [Deployment](briefing.png) · [Silt Marsh](silt-briefing.png) · [Settings](settings.png)

![Kit for a new runner](loadout.png)

[Exit landmarks](Thresholds.png) · [Clock and extract list](Raid-Clock.png) · [Recovered papers](Papers.png) · [District prints](Print-Room.png)

[Three melee animations](Melee.png) · [Swing and surface comparison](audio/swings.wav) · [The Choir](choir.png)

## Inventory

[![Modular inventory builds, from the bare frame to five fitted parts](ui/modular-icons.png)](ui/fitted-stash.png)

[Main stash](ui/fitted-stash.png) · [Field loot](ui/fitted-raid.png) · [Backpack](ui/fitted-bag.png) · [Exchange preview](ui/fitted-exchange.png) · [Lighting comparison](ui/stash-lighting.png) · [Blender and batch guide](../art/icons/README.md)

[All 70 illustrated items](stash-items.png) · [Energy stacks at four sizes](items/ammo-art.png) · [Stash](ui/ammo-stash.png) · [Independent copies](ui/ammo-copies.png) · [Quick-use supplies](ui/ammo-bandages.png)

| Action | Capture |
|---|---|
| Split and merge | [Drag](ui/ammo-drag.png) · [Quantity picker](ui/ammo-split.png) · [Field loot](ui/ammo-loot.png) |
| Open a backpack | [Outer bag](ui/packed-bag.png) · [Inner bag](ui/nested-bag.png) |
| Restock | [Ion’s lots](ui/ammo-trader.png) · [Exchange](ui/ammo-exchange.png) · [Reserve](ui/ammo-reserve.png) · [Raid HUD](ui/ammo-hud.png) |
| Assess damage | [Equipment condition](ui/armour-kit.png) · [Field health](ui/armour-health.png) · [Stash condition](ui/armour-stash.png) |

## Injury and recovery

[Wound cues](ui/wounds.png) · [Field Health](ui/triage.png) · [Killed in raid](ui/killed.png) · [Extracted](ui/extracted.png) · [Back at base](ui/post-raid.png)

## Districts

Start with the [twelve views at deployment](First-Steps.png). Compare the [salt formations on the old floodwall](Floodwall.png), the [recessed sliding shutters](gates.png) and the [sound of the motor reversing](audio/gates.wav).

The five [first](field-1.png), [second](field-2.png), [third](field-3.png), [fourth](field-4.png) and [fifth](field-5.png) contact sheets cover sixty viewpoints across both maps. Each camera position is checked against the district collision geometry before rendering.

- [Kestrel](briefing.png) · [Spindle Works](factory.png) · [Pines](forest.png) · [Service forecourt](raid/forecourt.png) · [Parts rack](raid/raid-parts-rack.png)
- [Silt Marsh](silt-briefing.png) · [Chapel](chapel.png) · [Rose window](raid/raid-rose-window.png) · [Ferry](raid/raid-ferry.png)
- [Blackout](night.png) · [Torch](torch.png) · [Flare](flare.png) · [Rival lamps](rival-lights.png)
- [Kestrel crossing](routes/kestrel-route.png) · [Marsh crossing](routes/marsh-route.png) · [Radio pickup](routes/marsh-call.png) · [Extraction](routes/kestrel-leaving.png)

## Movement, clues and encounters

- [Field Archive](archive.png) · [Hoods](blender/heads.png) · [Pose checks](blender/poses.png) · [Mire Runner turntable](blender/mire-runner-orbit.png)
- [Impact sequence](Impacts.png) · Human and Hollow falls. The 24-second motion study is in `local/clips/falls.mp4` on the development machine.
- [Guard groups](squads/squads.png) · [Patrol](squads/squad-patrol.png) · [Guarded interiors](squads/squad-interiors.png)
- [Hollows](hollows/pack.png) · [Warning](encounters/encounter-warning.png) · [Flight](encounters/encounter-flight.png) · [Smoke](encounters/encounter-smoke.png) · [Tangle pad](encounters/encounter-tangle.png) · [Fall](hollows/fall.png)
- [Rasp](audio/recording-rasp.png) · [Venin](audio/recording-venin.png) · [Halo](audio/recording-halo.png) · [Canker](audio/recording-canker.png) · [Stereo listening room](../art/audio/README.md)

## Reproduce

The optional capture tool needs the ANGLE EGL, GLESv2 and SwiftShader libraries plus libpng. The helper finds a local installation on the development Mac or uses `ANGLE_DIR`. The resulting files go to `captures/local/native/`. The installed game uses SDL3 and desktop OpenGL.

```sh
sh tools/capture.sh --tour --kits
sh tools/capture.sh --tour --supplies
sh tools/capture.sh --items
sh tools/capture.sh --bags
sh tools/compare-icons.sh
sh tools/capture.sh --tour --overview
sh tools/capture.sh --tour --openings
sh tools/capture.sh --tour --growths
sh tools/capture.sh --tour --gates
sh tools/capture.sh --tour --falls
sh tools/capture.sh --tour --squads
sh tools/capture.sh --tour --field
sh tools/capture.sh --tour --encounters
sh tools/capture.sh --tour --recordings
sh tools/capture.sh --tour --cast
sh tools/capture.sh --tour --creatures
sh tools/capture.sh --tour --studies
sh tools/capture.sh --tour --falls
sh tools/capture.sh --tour --investigate
sh tools/capture.sh --containers
```

For a self-contained resource check on macOS, build the app and pass `--packaged` first. This reads from the signed app’s Resources folder and writes to `captures/local/packaged/`.

```sh
cmake --build build --target mac-app
sh tools/capture.sh --packaged --tour --supplies
sh tools/capture.sh --packaged
```

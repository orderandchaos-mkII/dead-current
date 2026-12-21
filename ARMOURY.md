# Dead Current armoury

The [eight plates](art/armoury) show each assembled frame and its detachable parts. Compare silhouettes against the [shared module sheet](art/armoury/modules.webp). Native behaviour lives in [gear](src/gear.hpp) and [fire](src/fire.cpp). The [audio notes](design/audio/README.md) cover source design and the listening tests.

A physical build can carry a sight, core, muzzle, circuit, rail device, grip, foregrip, stock, barrel and magazine where the frame supports them. Try the pull tab for a shorter reload at the cost of two shots. Deep well adds six shard rounds, spine adds ten ribbon rounds and heel adds four spark rounds. The two shotguns feed directly. Press U on Lumen, Vesper, Keel or Shrike to cycle Service, Dusk and Redline. Changing the coil setting leaves the installed equipment alone.

## Fitting the models

Use [the Shrike with Drum, Rake and Pull tab](docs/armoury/index.html#v1.72.96.0.80.0.0.0.0.89.0.0.103) as a clearance check. Its silhouette takes a cue from the [British L85A1](https://collection.nam.ac.uk/detail.php?acc=1990-09-116-1). The spool sits behind the firing hand, under the yellow housing, with a length of body behind it. Check the gloved wrist during a stride and the pulling hand during a reload.

In either workbench, select **Hands** and compare the factory handguard with Rake and Post. Watch the support hand move while the firing hand stays in place. Choose **Explode** and rotate underneath to see the open well and the rail teeth. Fit Prism and Rake to see the upper and lower clamps. Both jaws should clear the rail before the module lifts away. The Stub sleeve slides off the front of the housing. The two shotguns feed directly and have no magazine extension.

Drag or use the arrow keys to turn and tilt. Press **+** or **−** to zoom, hold **Shift** while dragging to pan and press **Home** to centre the view. On a phone, pinch to zoom and slide two fingers to pan. The web Armoury lets you try every compatible part. Camera and hand settings stay out of shared links, saved builds and comparisons.

At the safehouse, the workbench shows your installed modules and parts in your stash. Choose **Enlarge** to inspect the model while switching parts. Use the socket tabs below the model to filter the list. **Off** returns a part to the stash. **Esc** or **Stats** brings back the ammunition and comparison panels. The view controls leave your inventory alone.

The [inspection data](src/device-inspection.hpp) supplies the socket pins, factory labels and separation paths to both renderers. Follow the [fit checks and export steps](art/icons/README.md#check-the-fit) when changing the models.

## Handling

Each foot contact sets the phase of the arms. A full stride takes two contacts. The smaller vertical pulse follows each foot. A second, slower swing shifts weight from side to side. Turning, strafing and landing move the hands. The camera stays level and the vertical component fades under aim. Settings default to 35% camera bob and 100% arm movement. Both can reach zero. The visual motion never alters the hit ray. Recoil and injury instability still affect aim.

Use the same path, yaw, frame rate and field of view when judging changes. The [device reel](tests/device-reel.hpp) pairs Walking and Anchored takes for this purpose. Run the comparison through the transition to sights and check the support wrist as the player recovers from landing. The separate controls follow [Xbox motion guidance](https://learn.microsoft.com/en-za/gaming/accessibility/xbox-accessibility-guidelines/117). [Project Killhouse](https://www.devunallocated.com/projects/project-killhouse/procedural-weapon-animations) discusses separating the frequencies of procedural movement.

## Workbench handoff

The [3D builder](docs/armoury/index.html) shares all ten mounts and ammunition with the home sampler. Older nine-mount links open with the standard magazine. The comparison covers 3,030,048 Service builds across eight frames. Switch to Dusk or Redline in a raid with **U** on compatible frames. The builder previews Service only.

Regenerate the catalogue from the native rules and verify the combinations before publishing.

```sh
cmake --build build --target armoury-catalogue armoury-reloads -j 6
node tools/site/armoury.cjs
node tools/site/check-armoury.cjs
```

To refresh the reload samples, use the game mixer and encode its stereo output with LAME.

```sh
mkdir -p build/web-reloads
build/armoury-reloads build/assets/ build/web-reloads/
for f in build/web-reloads/reload-*.pcm; do
  name=$(basename "$f" .pcm)
  lame --silent -r -s 48 --bitwidth 16 --little-endian --signed -m j -b 96 "$f" "docs/armoury/audio/$name.mp3" || exit 1
done
```

[Tarkov preset workflow](https://www.slythergames.com/2020/01/31/escape-from-tarkov-how-to-edit-presets/) informed separating experiments from ownership. [Gearbox on weapon identity](https://www.killscreen.com/interview-gearbox-software-explains-their-love-guns-and-borderlands-2/) informed keeping the frame recognisable even under extreme combinations.

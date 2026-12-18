# Dead Current armoury

The [eight plates](art/armoury) show each assembled frame and its detachable parts. Compare silhouettes against the [shared module sheet](art/armoury/modules.webp). Native behaviour lives in [gear](src/gear.hpp) and [fire](src/fire.cpp). The [audio notes](design/audio/README.md) cover source design and the listening tests.

A physical build can carry a sight, core, muzzle, circuit, rail device, grip, foregrip, stock, barrel and magazine where the frame supports them. Try the pull tab for a shorter reload at the cost of two shots. Deep well adds six shard rounds, spine adds ten ribbon rounds and heel adds four spark rounds. The two shotguns feed directly. Press U on Lumen, Vesper, Keel or Shrike to cycle Service, Dusk and Redline. Changing the coil setting leaves the installed equipment alone.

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

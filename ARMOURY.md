# Dead Current armoury

The [eight plates](art/armoury) show each assembled frame and its detachable parts. Compare silhouettes against the [shared module sheet](art/armoury/modules.webp). Native behaviour lives in [gear](src/gear.hpp) and [fire](src/fire.cpp). The [audio notes](design/audio/README.md) cover source design and the listening tests.

## Fit a gun and save a build

1. Double-click a weapon in **Gear + Stash** or right-click it and choose **Mod weapon**. You can also start at **Workbench → All weapons**, filter by frame and choose an individual copy. The location distinguishes guns of the same model, including guns inside bags.
2. Select a socket. Turn on **Catalogue** to see compatible parts you don’t own, their trader, price and unlock jobs. Hover over a part to compare it against your installed setup. **Output** shows shots, damage, effective rate of fire, report and flash. **Handling** compares time to aim, sway, hip radius, recovery and kick. Fit the part or choose **Off**.
3. Choose **Save build** to record the fitted parts, enter a name of up to 20 characters and press Enter. A profile holds 24 named builds. To revise one, use its name on the same frame and confirm.
4. Pick another copy, open **Builds** and preview a recipe. **Apply** uses only loose parts you own. It preserves the gun’s ammunition type and returns any whole units above the new magazine capacity. **Factory** removes the fittings. If parts or storage space are missing, the whole change waits.

A build records the frame and fitted parts. It survives a lost raid. The equipped gun and its parts are still at risk. The web Armoury is a separate sandbox for experimenting, sharing and comparing hypothetical builds.

Opening an existing DC17 save keeps its gear and resets the old free selector to Standard. Obtain physical coils in raids or from Ion. Native hosts and clients must run the same release.

[Choose a weapon](captures/bench-weapons.webp) · [Open it from inventory](captures/bench-inventory.webp) · [Compare coils](captures/bench.webp) · [Browse the catalogue](captures/bench-catalogue.webp) · [Check handling](captures/bench-preview.webp) · [Apply a saved build](captures/bench-builds.webp)

## Which mods need the workbench?

Fit or remove these **20 parts** in the safehouse. The [illustrated index](art/armoury/modules.webp) groups the parts by where you can change them.

| Assembly | Workbench parts | Work involved |
|---|---|---|
| Main coil | Dusk, Redline | Open the side guard and seat the winding between its contacts |
| Core | Reservoir, Drum, Flux, Flywheel | Open the receiver and reconnect the feed |
| Circuit or lens | Echo, Gyro, Cascade, Glass | Wire the circuit or align the magnifier |
| Barrel | Lance, Stub | Reseat and align the barrel |
| Grip panels | Spur, Walnut | Remove the grip plates |
| Stock | Cradle, Strut | Fit the rear mount |
| Magazine mod | Pull tab, Deep well, Spine, Heel | Rebuild the magazine housing or feed |

**12 field swaps** cover Pinpoint, Prism, Oracle and Horizon sights, Torch and Laser, Rake and Post foregrips, and Hush, Veil, Surge and Choke muzzle attachments. A sight with **Glass** fitted stays locked until you remove the magnifier at the bench. Normal compatibility rules still apply.

A loose part can travel in a bag. A complete weapon can change hands with its build and remaining energy intact. Neither action lets you strip a bench part in a raid. **R** reloads the current pack or shell type. **Shift + R** switches ammunition.

## How many shots?

An energy pack supplies energy units (**E**). The magazine stores them. The main coil sets the cost of a shot. On Lumen, Vesper, Keel and Shrike, the exposed winding changes shape and colour when you fit a replacement. Select **Off** to reinstall the standard coil and return the mod to your stash. The **Relay coil** is contract salvage.

| Coil | Draw | Power | Reach | Recoil | Report gain | Lumen 12 E | Vesper 18 E | Keel 6 E | Shrike 24 E |
|---|---|---|---|---|---|---:|---:|---:|---:|
| Standard · teal | 1 shot per E | Base | Base | Base | Base | 12 | 18 | 6 | 24 |
| Dusk · blue | 3 shots per 2 E | −24% | −19% | −39% | −42% | 18 | 27 | 9 | 36 |
| Redline · red | 2 shots per 3 E | +28% | +15% | +58% | +21% | 8 | 12 | 4 | 16 |

Dusk shortens the base interval between shots by 13% and adds 16% to drop. Redline lengthens it by 35% and reduces drop by 14%. A frame still has to cycle. Look in weapon crates or buy Dusk from Ion at level 2 and Redline at level 4. Kite and Morrow use one E per shot. Breaker and Toll take shells.

Pull tab trades 2 E for a 22% shorter reload. Deep well adds 6 E to Shard magazines, Spine adds 10 E to Ribbon magazines and Heel adds 4 E to Spark magazines. A Lumen with Deep well holds 18 E, enough for [27 shots with Dusk](docs/armoury/index.html#v1.39.50.0.0.0.0.0.0.0.0.0.104.108) or [12 with Redline](docs/armoury/index.html#v1.39.50.0.0.0.0.0.0.0.0.0.104.109).

The counter shows complete shots. A 10 E magazine on Redline gives six shots and leaves 1 E for the next reload. The simulation tracks sixths of a unit across shots, refits, saves and trades. Changing pack type returns whole unused units and discards the fraction in a tapped unit. Normally a top-up keeps that fraction. If a refit leaves a full magazine unable to fire even once, reloading replaces just the tapped unit. This can happen on a 2 E Keel with Flywheel and Pull tab.

## Fitting the models

Use [the Shrike with Drum, Rake and Pull tab](docs/armoury/index.html#v1.72.96.0.80.0.0.0.0.89.0.0.103.0) as a clearance check. Its silhouette takes a cue from the [British L85A1](https://collection.nam.ac.uk/detail.php?acc=1990-09-116-1). The spool sits behind the firing hand, under the yellow housing, with a length of body behind it. Check the gloved wrist during a stride and the pulling hand during a reload.

In either workbench, select **Hands** and compare the factory handguard with Rake and Post. Watch the support hand move while the firing hand stays in place. Choose **Explode** and rotate underneath to see the open well and the rail teeth. Fit Prism and Rake to see the upper and lower clamps. Both jaws should clear the rail before the module lifts away. The Stub sleeve slides off the front of the housing. The two shotguns feed directly and have no magazine extension.

Drag or use the arrow keys to turn and tilt. Press **+** or **−** to zoom, hold **Shift** while dragging to pan and press **Home** to centre the view. On a phone, pinch to zoom and slide two fingers to pan. The web Armoury lets you try every compatible part. Camera and hand settings stay out of shared links, saved builds and comparisons.

At the safehouse, the workbench lists installed modules and loose spares from the stash, sorting table, carried gear and bags. Choose **Enlarge** to inspect the model while switching parts. Use the socket tabs below the model to filter the list. **Off** returns a part to the stash. **Esc** or **Stats** brings back the ammunition and comparison panels. The view controls leave your inventory alone.

The [inspection data](src/device-inspection.hpp) supplies the socket pins, factory labels and separation paths to both renderers. Follow the [fit checks and export steps](art/icons/README.md#check-the-fit) when changing the models.

## Handling

**First shot.** At rest, the hip reticle shows the cone of possible shot centres. A stock Lumen has a 26 cm radius at 10 m. A Laser cuts it to 17 cm and adds visible light and some sight drift. Crouching narrows the cone. Going prone narrows it further. Running and landing widen it briefly.

**Aiming.** The sight takes 180 ms to settle on the Lumen. Fire a rested, fully aimed shot and the pulse follows the moving sight. The simulation uses the same drift you see. A shotgun still scatters individual pellets around that centre.

**Follow-up.** Recoil moves the sight. Bloom widens the next shot around it. Pause between bursts or fit Post to recover sooner. The bench reports the time to clear one shot of bloom. A long burst can take longer.

**Flash and sound.** [Watch and hear the same Lumen with six fittings](docs/armoury/lumen-fittings.mp4). Against the same load, Hush retains 23% of the muzzle light and 38% of report gain. Veil retains 7.5% and 22%. Surge throws 128% of the light with more kick and a slower cycle. Walls, openings, distance and the listener’s position affect the sound. The [design and test notes](design/armoury/README.md) include the full trade-offs.

In native multiplayer, other players can identify a weapon before its first shot. The host sends the frame, fitted parts including the coil, and whether the sights are raised. The model uses the same joints as the workbench, with both wrists following the grips through recoil and reloads. At longer distances a simpler model keeps the weapon silhouette and major fittings. Looking through a scope brings the detailed model back into view.

Each foot contact sets the phase of the arms. A full stride takes two contacts. The smaller vertical pulse follows each foot. A second, slower swing shifts weight from side to side. Turning, strafing and landing move the hands. The camera stays level and the vertical component fades under aim. Settings default to 35% camera bob and 100% arm movement. Both can reach zero. The visual motion never alters the hit ray. Recoil and injury instability still affect aim.

Use the same path, yaw, frame rate and field of view when judging changes. The [device reel](tests/device-reel.hpp) pairs Walking and Anchored takes for this purpose. Run the comparison through the transition to sights and check the support wrist as the player recovers from landing. The separate controls follow [Xbox motion guidance](https://learn.microsoft.com/en-za/gaming/accessibility/xbox-accessibility-guidelines/117). [Project Killhouse](https://www.devunallocated.com/projects/project-killhouse/procedural-weapon-animations) discusses separating the frequencies of procedural movement.

## Firing range

Run `python3 tools/weapon-range/make.py` with the [browser build tools](tools/wasm/build.py) installed. Open `build/weapon-range/index.html` in a WebGL 2 browser. The eight Highcross lanes run locally from that file. It uses a disposable raid with no profile storage. Run `node tests/wasm.cjs --range` to check the eight lanes, all four loads per frame, hit confirmation and reloads.

Choose a weapon with **1–8**. Click or hold **Space** to fire, hold the right mouse button to aim and drag to turn. **V** puts the camera and listener beside the lane. **R** reloads. **X** resets the target, ammunition and starting position. Set a specific target to keep the same surface when switching guns. Press **H** to cycle through compatible muzzle fittings. Try the same Vesper burst on steel with Hush, then Veil. Selecting a different **Coil** restarts the range lane with a freshly fitted weapon. Try Keel at night (**N**) to see the induction ring and the reflection on wet ground.

The [barrel effects](src/device-fire.inc) follow the posed muzzle in both views. [Trails and fragments](src/impacts.cpp) use the shot's original hit point, lift and material. The bright front moves along the afterimage without delaying the hit. The [Vesper and Shrike motors](src/report-audio.hpp) release separately for each shooter. **Reduce flashes** dims the effect in the range. In a raid, use **Lightning and muzzle flashes** in Settings.

For a repeatable capture with ANGLE, run `tools/capture.sh --weapons Vesper`. Replace `Vesper` with `all` to cover every frame. The default output is a contact sheet with ignition, the wake, debris and a shot through the sights. Append `side` for the observer. Append `burst` or `side-film` for two seconds of 1280 × 720 footage at 60 fps, or `film` for six seconds including the reload. The matching `.f32le` files in `captures/local/native/weapons` contain interleaved stereo at 48 kHz.

Run `tools/capture.sh --workbench` for the six native workbench views above. `tools/capture.sh --items` renders the item sheets. Both write to `captures/local/native/workbench` using a disposable profile.

## Workbench handoff

The [3D builder](docs/armoury/index.html) shares all eleven mount IDs and ammunition with the home sampler. Older nine- and ten-mount links use the standard part in each missing socket. The comparison covers 8,885,376 legal builds across eight frames and four loads per frame.

Regenerate the catalogue from the native rules and verify the combinations before publishing.

```sh
cmake --build build --target armoury-catalogue armoury-reloads -j 6
node tools/site/armoury.cjs
node tools/site/check-armoury.cjs
```

The browser Armoury fetches the selected gun’s shot on demand. The 66 report samples use standard ammunition and barrels, with the selected coil and muzzle. The live game also reacts to barrel, ammunition, room and distance. To refresh both the report and reload samples, render with the game mixer and encode with LAME.

```sh
mkdir -p build/web-reloads
build/armoury-reloads build/assets/ build/web-reloads/
build/armoury-reloads build/assets/ build/web-reloads/ --reports
for f in build/web-reloads/*.pcm; do
  name=$(basename "$f" .pcm)
  lame --silent -r -s 48 --bitwidth 16 --little-endian --signed -m j -b 96 "$f" "docs/armoury/audio/$name.mp3" || exit 1
done
```

[Tarkov preset workflow](https://www.slythergames.com/2020/01/31/escape-from-tarkov-how-to-edit-presets/) informed separating experiments from ownership. [Gearbox on weapon identity](https://www.killscreen.com/interview-gearbox-software-explains-their-love-guns-and-borderlands-2/) informed keeping the frame recognisable even under extreme combinations.

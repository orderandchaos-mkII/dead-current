# Dead Current

[**Visit Dead Current on GitHub Pages**](https://orderandchaos-mkii.github.io/dead-current/) · [**Explore the field atlas**](https://orderandchaos-mkii.github.io/dead-current/atlas/) · [**Play the solo preview**](https://orderandchaos-mkii.github.io/dead-current/play/)

The [**47 events in TIMELINE.md**](TIMELINE.md) are the sole canon for the opening. Keep the game, website and campaign materials aligned with this timeline. Do not restore plot or dialogue from earlier drafts, captures or build archives.

![The West ticket concourse in Highcross, captured in game on Ultra](docs/atlas/views/H-feature27.webp)

[**Watch Storm Raids**](https://orderandchaos-mkii.github.io/dead-current/storm-raids/) · [Highlights and four full raids in 1080p60](https://github.com/orderandchaos-mkII/dead-current/releases/tag/storm-raids-2026-12-28)

[**Media pack**](https://orderandchaos-mkii.github.io/dead-current/field-notes/) · [Full-resolution press kit and MP4s](https://github.com/orderandchaos-mkII/dead-current/releases/tag/field-notes-2026-12-27) · [Capture guide](tools/reel/field-notes/README.md)

[Watch Four Seconds](docs/media/four-seconds.mp4) · [Particle strikes in game](captures/Dead-Current-Particle-Strike.mp4)

[Blackpine Works](design/maps/blackpine/README.md) · [Highcross, winter 1991](design/maps/highcross/README.md) · [World Studio and raid audit](WORLD-BUILD.md) · [Rooms, windows and Horror clearance](INTERIORS.md) · [Earlier landmark and concept studies](art/districts/after-dark/SHIFT.md) · [Early location studies](art/districts/after-dark/PROMPTS.md) · [District sources](tools/studio-rs/assets/raids/README.md)

[Early showreel](captures/Dead-Current-Share.mp4) · [Safehouse](captures/base.webp) · [Gear and loot guide](LOOT.md) · [Item illustrations](captures/stash-items.webp) · [14-second sound demo](captures/audio/contact.m4a) · [Screenshots](captures/README.md)

[Watch the horror introductions](captures/Dead-Current-Throughborn.mp4) · [All 15 Horrors](captures/Dead-Current-The-Horrors.mp4) · [Lose the Moth](captures/Dead-Current-Moth-Escape.mp4) · [More cuts and captions](captures/README.md#the-throughborn)

[The Throughborn](THROUGHBORN.md) · [All 23 characters](captures/Cast-Studies.webp) · [Render a character study](tools/reel/turntables/README.md)

## Website and solo preview

[Campaign source](docs/index.html) · [3D armoury](https://orderandchaos-mkii.github.io/dead-current/armoury/) · [Local field atlas](docs/atlas/index.html) · [Preview source](docs/play/index.html) · [Publishing and tests](SITE.md)

Highcross and Blackpine Works share their geometry with the [field atlas](docs/atlas/index.html). Use **Compare** to blend or split the plan and overhead view. Select **Enemy spawns** below the map to see patrols and Horrors in motion. The atlas distinguishes shuttered frontages from buildings you can enter. It stays outside the game.

Open [Topology](docs/atlas/index.html#topology) in the Field Atlas to compare all 857 meshes. Each row shows the coloured surface, original edges in orange and rebuilt edges in mint. Drag to turn all three views together. Select a mesh to zoom in or save the comparison as a PNG.

For the Parcel Exchange, approach from the north and vault the low rail in the mesh fence. At Blackpine, the low span south of Sight Assembly gives you another way out of the military compound. Watch for movement through the wire.

The [asset catalogue](design/maps/catalogue/index.html) keeps the retired districts’ building kits, props and street studies available for new maps.

**[Highcross](design/maps/highcross/README.md)** is the default district. Start with `./play --map highcross` or choose Highcross at deployment. Use the railway to get your bearings. Head west from Station Avenue for the ticket concourse and Parcel Exchange. Head east for the long-distance booths and the subway ramps. The [Highcross field guide](design/maps/highcross/README.md#field-guide) pairs every floor plan with a view from inside.

**[Blackpine Works](design/maps/blackpine/README.md)** sits inside a forest perimeter. Take the logging road to the sawmill, follow the spur into the melt shop or slip through the drainage works behind the military checkpoint. The long workshops connect the streets. Some are wide enough for a Hollow to follow. Start with `./play --map blackpine` or [play in the browser](https://orderandchaos-mkii.github.io/dead-current/play/?map=blackpine).

The [street detail notes](design/maps/STREET-DETAIL.md) follow the fire stairs at Public Records, the cable runs outside Blackpine’s workshops and the things people left behind on Route 06.

The native game is the primary build. The optional WebAssembly client uses the same C++ gameplay and both districts. The online host, proximity microphone chat and shared exchange run in the desktop build. On a local checkout, run `python3 tools/site/package.py` once before opening the site directly from disk. A static HTTP server can serve `docs/` as it stands.

The [solo preview](https://orderandchaos-mkii.github.io/dead-current/play/) saves your stash and progress in the browser’s local storage. To start over, close the game and reopen the preview. Choose **Reset progress** beside **Start game**, then confirm. This erases only `dead-current:solo:profile.bin`. Your browser settings and native save are separate.

From the safehouse, open **Relay Log** for the event timeline. Each story hand-in unlocks a record. Complete the 15 story jobs for the final entry. The other 15 are optional. See [trader levels, mission gates and workbench recipes](design/progression/CONTRACTS.md). The **Field Archive** has 15 illustrated Horror reports and five future characters marked **Coming soon**. Open **Motion + Sound** on the [Night Operator](captures/guide-operator.webp) for his [animated study](captures/operator-motion.webp). Switch between the sound of him nearby and the warning before he strikes. Select **The Hollow** and use **← / →** to switch between Rasp, [Venin](captures/ui/venin.webp), Halo and Canker. **1 / 2 / 3** keep that selection across the illustration, headshot and recording.

## First raid

1. Open **[Dead Current.app](build/Dead%20Current.app)** on the development Mac or run `./build/dead-current --eco` from a graphical session.
2. At the safehouse, press **T** for Traders. Choose **Mara / Supplies**, select *Cold chain* and click **Accept contract**. Mara encloses a ward slip. Double-click it in the stash to unfold it. Your [first loadout](captures/ui/first-raid.webp) is ready to deploy with a loaded Lumen and Kite, full ammo and supply stacks, armour, a helmet, a Web rig and a Courier. Your first **200 CR** are in the top-left stash square. Open **Gear + Stash** with **Tab** and scroll below the supplies for [another Courier, four Satchels and five Web rigs](captures/ui/spare-packs.webp).
3. Click **Deployment** on Mara’s card to select Highcross in solo play. From the stash or safehouse, press **Enter** to open [deployment](captures/briefing.webp) and use the arrow keys to choose Highcross. **N** switches between dusk and blackout. Try dusk for your first run. Press **M** to plan your route, **M** again to return, then **Enter** to deploy.
4. Search the east treatment trolley upstairs at [B01 · Outpatients](docs/atlas/index.html#map?district=H&pin=HL004) for the sample. Tap **O** to check the clock or **double-tap O** for the names of your extracts and the time left at each. Step onto a lit pad and stay outside the [red ring](captures/routes/highcross-charging.webp) for four seconds. When the [portal opens](captures/routes/highcross-leaving.webp), face through it, move forward and press **Space** to jump across. The clock stays visible for the final two minutes. Hand the sample to Mara for 155 CR.

Your normal carry limit is **60 kg**. [Strength](HUNTS.md#carry-a-haul) doubles it temporarily. Each of your four pockets holds any **1 × 1 item or stack**, even without a backpack. An extracted runner keeps worn gear, pocket contents and rig supplies. Cargo moves to the stash if it fits. Packed bags keep their contents. Leaving mid-raid loses the kit you took in.

**Development saves are disposable.** This rotation uses SDL’s `Kestrel/DeadCurrentAfterDark` preference folder, leaving earlier native profiles in place. The browser retains the same storage key. On a missing, incompatible or corrupt `profile.bin`, the game creates a fresh runner and replaces that file. This build uses `DC17`. Existing runners start the new trader tracks at level 1. Retired jobs close and any secured hand-ins pay out once. Earlier cash balances move into stash slots as space becomes available. Older wardrobe saves import the last active outfit. Inactive raider presets and retired equipment skins disappear on the next save. Back up any development save you want to retain before updating. Display, audio and input preferences live separately in `preferences.ini`. The dedicated host resets guest equipment and raid progress on disconnect. The [guest wardrobe, personal Horror kills, tolerance and residual scent](WARDROBE.md#shared-playtests) stay with that host.

## Controls

The [movement guide](TRAVERSAL.md) covers vaulting, climbing, Horror leaps and a place to try them in each district. The [character guide](WARDROBE.md) covers faces, voices, six clothing collections and how to inspect equipped gear.

| Input | Action |
|---|---|
| WASD, mouse | Move and look |
| Shift, Space | Sprint and jump. Approach cover standing and press Space while moving forward to vault a low wall or climb onto a wide obstacle. Release forward to stop on landing. |
| C, Z, Q / E | Crouch, prone, lean left or right |
| Double-tap Z | Drop your backpack with everything inside. The sound carries. |
| Left / right mouse | Fire or punch, hold to aim when equipped |
| B, wheel while aiming, − / = | Switch sights, adjust magnification |
| 1 / 2 / 3 | Holster, sling, back |
| 4–9, 0 | Use one bound supply. Hover over a pocket or rig supply and press a number to bind it. |
| Middle click or Y | [Quick melee](MELEE.md) with the active frame or empty hands |
| J | Holster or draw. Left click also punches when unarmed. |
| R, Shift + R | Reload the magazine or change energy pack or shell type |
| L, G | Toggle a mounted light or night vision |
| F, Tab, X | Interact, inventory, field health |
| F over loot | Search the container, stash or body under the crosshair. Ctrl-click or drag each revealed item. |
| Ctrl + click, Alt + click | Quick-transfer, equip or fit |
| Ctrl + drag | Choose a quantity with digits, arrows, wheel or slider. Enter confirms. Esc or right-click cancels. |
| Shift + drag, wheel | Start at half a stack and adjust during the drag |
| Drag, R | Place or merge, rotate an item |
| Right-click, middle-click | Item actions, inspect |
| Double-click | Open a bag or rig, unfold a paper or inspect an item. Esc goes up one layer. |
| Shift + click with Table open | Move between the sorting table and stash |
| M | Open the district map from the safehouse, deployment screen, controls or a raid. Press M or Esc to return. |
| On the map | Scroll or press + / − to zoom, drag or use WASD to pan. Click a contract or exit to locate it. F finds you in a raid. Home fits the district. |
| O, double-tap O in a raid | Clock, then [extract names and closing times](captures/extracts.webp) |
| H, Esc | Controls, back or resume |
| W at home, before deployment or at debrief | Open the [character editor](captures/roster.webp). Arrows browse, U uncovers your face, C dyes a piece and F tries a set. Tab switches between coats and jackets in Outerwear. Enter saves. Esc cancels. |
| R outside a raid | Open the voice row. Use arrows to browse and 1–3 to listen. Enter saves your choice. |
| Hover over your inventory portrait | Check your [equipped gear](WARDROBE.md#equipped-gear) from the front and back. |
| Hold T in a raid | [Voice wheel](captures/voice-wheel.webp). Point or press 1–3, then release T. Centre, right-click or Esc cancels. A whisper, call or yell can give you away. |
| V, N in shared raids | Hold to speak, toggle incoming proximity chat |
| Esc from stash at home | Close an open menu or return to Safehouse |
| T, O at base | Recommended trader, settings |
| B, F at base | Weapon workbench, [Facilities](captures/ui/facilities.webp) |
| F at a locked door | Use the matching key from your kit to open both entrances |
| F8, F11, P | Film pass, fullscreen, frame and latency overlay |

[Weapon mods](ARMOURY.md#which-mods-need-the-workbench) include 20 workbench parts and 12 field swaps. Choose your coil before deploying. A 12 E Lumen magazine gives 12 shots on Standard, 18 on Dusk or 8 on Redline.

The [Horror guide](HUNTS.md) tracks lifetime kills across fourteen forms. Each has two possible body parts and can leave nothing usable. A part can earn CR or grant a temporary advantage if you risk eating it. The [mission study](design/progression/missions/README.md) separates the playable features from proposed jobs.

The [inventory](LOOT.md) has 173 item types with individual footprints and weights. Sixty stack. Look for CR in tills, cash boxes and the pockets of fallen militia and raiders. Each stack holds up to 500 CR. Extract to move it into the stash. Click the CR total in **Gear + Stash** to find each stack. Traders spend loose CR directly from the stash. Shard, Ribbon and Spark packs stack to **24 E, 54 E and 32 E** respectively. Ion sells them in lots of 12 E, 18 E and 8 E. Keep loose energy accessible in the main bag, rig or pockets. Equipment copies keep separate positions, rotations, contents and wear. Each [fitted frame](captures/ui/modular-icons.webp) keeps its own modules and remaining charge in the [stash](captures/ui/fitted-stash.webp), [field containers](captures/ui/fitted-raid.webp), bags and trades. Bags can nest as long as each fits and there is no cycle.

Double-click any gun at home or open **Workbench → All weapons**. **Catalogue** previews missing parts and shows which trader jobs unlock them. Save up to 24 named builds and apply them to another copy with your loose parts. The [workbench](captures/bench-preview.webp) compares four loads per frame and updates the readings as you change modules. Choose **Hands** to check the grip, **Explode** to see the mounts and **Enlarge** for a closer look. **90% range** is where a pulse still carries nine tenths of its initial power. Try the [interactive comparison](https://orderandchaos-mkii.github.io/dead-current/#gear) or inspect [the 36-round Shrike](https://orderandchaos-mkii.github.io/dead-current/armoury/index.html#v1.72.96.0.80.0.0.0.0.89.0.0.103).

Walk onto the first flight of a stairwell and turn at the landing. You can still climb with a disabled leg. Check the [red warehouse racks](captures/ui/rack.webp) for loose gear on all three levels. Aim at the item and press **F**. Use **F** on the [striped freight cases](captures/ui/freight.webp) to search them.

Check tills, desks, laundry bags and bedside storage as you move through the [485 floors](INTERIORS.md). You can fire through clear panes or break one in melee. The noise carries. The sill still blocks movement. A narrow door can shake a large Horror, but watch the loading bay and other entrances.

Open **X** to [inspect injuries](captures/ui/triage.webp). Your [600 HP](INJURIES.md) are spread across seven regions. A zero head or chest ends the raid. Use two bandages or one trauma kit to stop a heavy bleed. Jumping while limping costs HP. The [raid report](captures/ui/killed.webp) records the harm to each region, including blood loss. [Successful runs](captures/ui/extracted.webp) get a report too.

## Districts and contracts

[Watch the weather roll in](captures/Dead-Current-Weather.mp4) · [Hear the same strike before and after the remix](captures/audio/weather-comparison.m4a) · [Compare the light before and after the storm](WEATHER.md)

Each raid has its own weather. You might arrive in a thunderstorm or see the sky cloud over and clear without rain. Conditions often last five to ten minutes, but a squall can build in seconds, pass in a few minutes or leave steady rain behind.

Watch the road as the clouds swallow the eclipse. The office lights stay warm, wind hits the wires and the first drops follow. Rubine lightning can travel sideways under the cloud. Listen for the delay before the thunder. The film contains three lightning flashes.

| District | Opening jobs | Other jobs | Exit landmarks |
|---|---|---|---|
| [Highcross](docs/atlas/index.html#map?district=H) | Mara · [Cold chain](docs/atlas/index.html#map?district=H&pin=HL004) · 155 CR<br>Ion · [Time base](docs/atlas/index.html#map?district=H&pin=HL001) · 145 CR | 5 story, 8 optional | Boiler Steps, Ambulance Ramp, South Turnstile, Ash Siding |
| [Blackpine Works](docs/atlas/index.html#map?district=P) | Vale · [Both ends](docs/atlas/index.html#map?district=P&pin=PL005) · 170 CR | 7 story, 7 optional | Flume Steps, Scrap Lift, Night Bus, East Sluice |

All three traders start at level 1. Select a locked offer to see who needs what. Finish [the story jobs](design/progression/CONTRACTS.md#story-gates) together or interleave optional jobs for extra cash, gear and tools. Fitting your own gear remains free.

**Facilities** has [nine stations](design/progression/FACILITIES.md), 26 upgrades and 66 timed production and repair recipes. Open the Service table and use your starting sailcloth to make two bandages. Check Orders after three minutes. Solo orders continue while the game is closed. Visit Trader tools for the five instant recipes earned on optional jobs.

**Locked rooms** have two entrances each. Highcross has the radio shop, photo lab and payments office. Blackpine Works has quarry rescue, test records and plant security. The [key routes](design/progression/CONTRACTS.md#key-routes) cover which areas to search and where to take each key. Each type rolls once per raid and can be absent.

**Militia** leave their own weapon, fittings and remaining magazine charge. Check a rig for a reserve pack and look in bags for supplies. The odds of a well-equipped gun improve from Constable to Marsh Patrol to Warden.

Try the [coach depot approach in Highcross](docs/atlas/index.html#map?district=H&pin=HP07&routes=1) or [the mill approach in Blackpine](docs/atlas/index.html#map?district=P&pin=PP01&routes=1). Select any start and choose **Compare routes** to see two ways through the same area. The [district notes](design/maps/RAID-FLOW.md) explain the sights, supplies and risks along the way.

**Press M for the district map.** Preview [Highcross](captures/ui/highcross-plan.webp) and [Blackpine Works](captures/ui/blackpine-plan.webp) with the left and right arrows in solo planning. This also selects where you'll deploy. In a [live raid](captures/ui/highcross-map.webp), the cyan arrow shows your position and facing. Gold diamonds mark active contracts. Dashed circles show where a combat target must fall. Green gates show your assigned exits and any active pickup you've called. The range is a straight-line distance. The clock and enemies keep moving while the map is open.

Players and the seven rival raiders draw from the same 24 starts in each district. The game shuffles the choices, checking for cover and separation. Your two assigned exits lie on the far side of the district. Double-tap **O** to check them. Look for the paired projectors. Each runner charges their own portal. The outdoor pad starts charging within 3.6 m of the centre. The live red core deals repeated damage while it forms. Leaving the pad collapses the field and resets the timer. You can jump through from either side. Walking through, standing still or jumping in place keeps you in the raid.

Raiders compete for loot and can fight each other. Militia take up posts **8–15 seconds into a raid**. Rush a checkpoint and they can walk in from behind a building or wait until the route clears. A busy post can draw six guards. A nearby shot might bring a guard through a door, or leave one waiting on the far side. Wardens can post someone at a second exit, send a patrol around your flank or call for cover while reloading.

Horrors and patrols hunt each other. Lead a Hollow across a checkpoint and a guard might switch targets, keep firing at you or run for cover with a partner. Crossfire casualties can be replaced **60–120 seconds** later once a hidden entry is available. A body and its loot stay where they fell.

Thirteen Hollows start at nests and twelve more roam the district. Two nest slots stay in reserve. Up to three other Horrors hold separate territories. A phone can bring the Night Operator. The [Horror guide](captures/horror-guide.webp) pairs each of the 15 threats with two recordings.

In the current source, a [purple streak](captures/Dead-Current-Particle-Strike.mp4) can cross the sky in any district. Watch where it lands. A Hollow can step through three seconds after the streak begins. A purple tear never extracts a player.

Watch the Relay Hart's skull. Break sideways as it drops. If the Transformer Moth takes flight, lead it under a different working streetlight. You get five seconds to slip out of sight while it settles at the new lamp. Dodge first if it's already diving.

The Choir and Undertide can throw a raider into a wall. The body takes the impact, falls and pushes back up. Your gun stays down until you're on your feet. Wounds keep bleeding and a shot can still hit you on the ground. See the [route study](RAID-DESIGN.md), [loot guide](LOOT.md) and [encounter notes with spoilers](THROUGHBORN.md).

## Shared playtest

Use matching builds on a trusted private network. The default is UDP 29786. The server chooses the district and light. Each player launches a client using the server’s address.

```sh
./build/dead-current --server --map blackpine --night
./build/dead-current --connect 127.0.0.1
```

Keep the host and clients on the same build. Players joining mid-raid see everyone's clothing, worn gear and drawn weapons, including attachments. They can spot a weapon change before the first shot. They also see which panes have shattered and where each runner or Horror is in a vault or leap.

The host simulates at 60 Hz for up to six players. Active clients receive 30 movement updates per second, with local prediction and input replay. A separate reliable channel carries inventory changes and the exchange. Other players receive only a container’s occupied flag until they open it. Voice uses 20 ms Opus frames within 23 metres. The exchange lists a particular stack or equipment copy at a total price. Completed trades influence trader prices.

This is a private playtest protocol. There is no account service, persistent exchange, public matchmaking or recovery of an active raid. A returning guest can recover their wardrobe and [Horror records](HUNTS.md) on the same host.

## Build and test

This is a native C++17 game using SDL3 3.2+, OpenGL 3.3 core on Linux, FreeType, zlib, ENet and Opus. It ships Inter and Overpass Mono. The local Mac app uses the workstation’s Homebrew libraries and an ad hoc signature. Rebuild it with `cmake --build build --target mac-app`. Launch `open "$PWD/build/Dead Current.app"` from the project root. Packaging checks for the native OpenGL executable, verifies the resources and signature, and tests the dialogue bank with a clean launch environment. Keep the optional ANGLE capture tools separate. The [launcher](Play%20Dead%20Current.command) also runs the local binary.

On Linux, use a fresh build folder. The Debian-family packages below depend on distribution availability. See the [SDL Linux build guide](https://wiki.libsdl.org/SDL3/README-linux) if SDL3 is unavailable.

```sh
sudo apt install build-essential cmake nodejs pkg-config libsdl3-dev libgl-dev libfreetype-dev zlib1g-dev libenet-dev libopus-dev
./play --eco
```

For a manual release build, keep the copied assets beside the executable. The build uses Node.js and Rust with Cargo to compile the two active districts and generates the audio bank. Python enables additional asset tests. Runtime play requires neither tool.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
./build/link-tests --matrix
./build/dead-current --eco
```

### Rendering

Press **O** at base, choose **Render quality** and press **Enter** to apply. **P** shows the actual scene size and frame timing. The HUD stays at the display resolution. New browser profiles use Medium and new native profiles use Low. Existing High and Ultra preferences map to Medium and High respectively, keeping the old width caps.

**Supersampling** is on by default for Ultra and Cinematic. Turn it off to limit the scene to 1× output resolution while keeping the preset’s lighting, shadows, texture filtering and model detail. Fine edges on leaves and wires can shimmer more at 1×. The menu shows the scene size before you apply. Both presets share the saved choice. The control is inactive when the preset or GPU cannot render above the display size.

| Preset | Scene width cap | Scale per axis with supersampling on | What changes |
| --- | ---: | ---: | --- |
| Eco | 768 | 1× | Smallest buffer, reduced effects and no bloom |
| Low | 960 | 1× | More litter and bloom with film enabled |
| Medium | 1600 | 1× | Dynamic shadows, ground mist, wet reflections and edge smoothing |
| High | 1920 | 1× | Directional street and yard lights in mist, window depth and rain, worn floors and utilities, detailed gear, surface debris and up to 4× anisotropic filtering |
| Ultra | 2560 | 1.11× | Extra light shafts, finer contact shading, refined reflections, larger shadow maps and up to 8× filtering |
| Cinematic | 3840 | 1.5× | Longest reflection traces, densest atmospheric sampling, finest near detail, up to 12 directional lamps and 16× filtering |

The [street lighting guide](design/maps/LIGHTING.md) covers pole spacing, floodlight aim and how the renderer keeps pools of light in view as you turn past the lamps.

[Grass and shrubs](design/maps/VEGETATION.md) provide visual concealment on both maps. All six presets keep the same plants through the full sight range, including through a scope. Crouch inside [wild hazel and dogwood](design/maps/BUSHES.md) or crawl through tall grass to break up your silhouette. Watch for gaps. Branches move when you push through, and nearby patrols can hear the rustle. A crouch walk is quietest. Bullets pass through the leaves. The solid sides of the raised hedge beds in Highcross can stop a round.

Scale applies before the width and hardware limits. For a handheld, try **1280 × 800**, **Eco** and the **40 FPS** frame limit. That gives a 25 ms frame budget. See the [native frame pacing results](design/maps/FRAME-PACING.md) for 40 FPS limiter tests, inventory timings and the cost of weather effects. The [native raid results](design/maps/VEGETATION.md#native-raids) and [720p and 1080p rain tests](design/maps/VEGETATION.md#native-movement-in-rain) compare both maps on a Mac. Check sustained performance on the target hardware. Presets do not change AI, collision, loot or the game’s fog visibility rules.

Native launch options include `--eco`, `--low`, `--medium`, `--high`, `--ultra`, `--cinematic` and `--no-flash` to disable lightning flashes. The **Settings** view also controls window size, frame limits, film grain, outlines, mouse and separate audio levels. Display changes roll back if unconfirmed. For hardware profiling run `./build/dead-current --benchmark --medium` or use the [repeatable district surveys](tools/visibility/README.md).

## Stash artwork

The [Stash library](art/models/Dead%20Current%20-%20Stash.blend) covers 173 item illustrations and 204 fitted layers. See the [batch and lighting guide](art/icons/README.md) or [compare the three light rigs](captures/ui/stash-lighting.webp). To render just a few items from a saved artist copy, run the following from the project root.

```sh
python3 tools/render-icons.py --items Lumen Torch --blend "art/models/Dead Current - Stash.blend"
python3 tools/render-icons.py --group medical ammo --dry-run
python3 tools/render-icons.py --check
cmake --build build --target dead-current
```

## Project notes

- [Feature audit and remaining work](STATUS.md)
- [Target choice, gunfire, squad tactics and field tests](FIELD-AI.md)
- [Horror attacks, enemy AI reading guide and encounter tests](HORROR-COMBAT.md)
- [Engineering notes, measurements and limits](RESEARCH.md)
- [Eight Blender libraries, mesh checks and prop workflow](MODELS.md) · [Before and after retopology](captures/Retopology.webp)
- [Timing, contact and first-person movement](MELEE.md) · [Swing comparison](captures/audio/swings.m4a)
- [Environmental puzzles, wayfinding and scares](SECRETS-RESEARCH.md)
- [Sound bank, stereo comparisons and source layers](art/audio/README.md)
- [Footsteps on five surfaces](captures/audio/steps.m4a) · [Stereo movement and floor separation](captures/audio/footsteps-spatial.m4a) · [Listening study](design/audio/footsteps.md)
- [Character voices, private review and recording selections](VOICES.md)
- [Native rendering gallery](captures/README.md)

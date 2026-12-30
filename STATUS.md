# Dead Current · Feature audit

> Historical playtest notes. See the [Highcross and Blackpine Works release and measurements](design/maps/RAID-FLOW.md) for the playable maps.

**0.4.0 · 17 December 2026** · [30-second reel](captures/Dead-Current-Share.mp4) · [Mac development build](build/Dead%20Current.app) · [Controls](README.md) · [In-game gallery](captures/README.md)

**The solo raid loop is playable end to end.** A fresh runner [starts equipped](captures/ui/first-raid.webp) and can accept Mara’s first job, enter either Highcross or Blackpine Works, search, avoid or engage enemies, extract and hand in a recovered item. The game saves solo progress locally. Shared raids currently run as private playtests with temporary profiles.

The main risks are losing an online profile on disconnect, unknown frame times on older Linux graphics and untested voice direction on real headsets. Each district has 15 contracts.

## What changed in this build

- **[Fitted coils and saved builds](ARMOURY.md).** Choose an individual gun with [All weapons](captures/bench-weapons.webp). Compare its [handling](captures/bench-preview.webp) and save a recipe. The [Lumen comparison](docs/armoury/lumen-fittings.mp4) shows how windings and muzzles change the flash on nearby walls and the sound of a shot.

- **[The Throughborn](THROUGHBORN.md)** bring nine new encounters, including the Night Operator after certain calls, a rare luggage ambush and the Kiln Ox. Three territories can host visitors. Watch [seven attacks](captures/Dead-Current-Throughborn.mp4), [all 15 Horrors](captures/Dead-Current-The-Horrors.mp4) or [a streetlight escape](captures/Dead-Current-Moth-Escape.mp4).
- **[Cast studies](tools/reel/turntables/README.md)** show all 23 characters in the native renderer. The [model guide](MODELS.md#measure-the-cost-of-a-pose) includes a repeatable CPU benchmark.

- **[Close contact](MELEE.md).** Three attacks share a host clock for contact, arm animation, [sound](captures/audio/swings.m4a) and injury. Holster with J or start a swing with middle click or Y.
- **[Find your own way](captures/Thresholds.webp).** Press M to plan a route or check your [live district map](captures/ui/highcross-map.webp). Tap O for the time or twice for exit names and deadlines. The last two minutes stay visible.
- **[The Choir](captures/choir.webp).** A seven-faced Horror with a voice for each face. The districts have five answerable telephones. [Research notes](SECRETS-RESEARCH.md) cover clue design and the new sound work.
- **The first steps are clear.** All [eighteen starts](captures/First-Steps.webp) face an open approach. The [archived floodwall study](captures/Floodwall.webp) shows how the salt growths take root. [Recessed doors](captures/gates.webp) have a moving gap that changes what can pass, what you see and [what you hear](captures/audio/gates.m4a). A blocked door reverses.
- **The Watch can see down an open road.** Recognition takes longer at distance. A lookout can call a second post, send someone around a nest or stay put. In the [controlled test](RAID-DESIGN.md#pressure-tests), an exposed runner at 20 m drew the first pulse after a median 0.52 s, down from 2.57 s.
- **The Undertide can catch you.** A breach throws up water. It reaches, lashes, lunges, bites and pulls you into moving rings of teeth. Other players see the struggle and hear a muffled cry. If you survive, it throws you clear and gives you time to move. The [film](captures/Dead-Current-Share.mp4) shows the encounter from both sides.
- **Injuries change how you move.** Watch for [blood on the screen](captures/ui/wounds.webp), check [Field Health](captures/ui/triage.webp) and compare the reports for [death](captures/ui/killed.webp) and [extraction](captures/ui/extracted.webp). The report adds up damage by body part and cause, including both rates of blood loss.
- **Four loads per frame.** Use the [workbench](captures/bench-preview.webp) to compare shots, power, range, recoil, aim time and spread. **Shift + R** changes packs or shells in the field. Coils stay fitted until the safehouse.
- **Hollow remains.** The four roaming forms leave a split jaw, Venin gall, Halo eye or sump mucus. Any of them can also leave a rare nerve whorl. Their remains contain no human supplies. Research, temporary powers and dependency are future mechanics.
- **Voices and review.** [Review Voices.command](Review%20Voices.command) opens the private audition deck. Browser and native releases include the full [original cast](VOICES.md).

## What you can play

| Request | In the current build | What remains |
|---|---|---|
| Native game and safehouse | C++17, SDL3, OpenGL, a native client, dedicated host, traders, gear, workbench, district selector, field guide, pause and settings. Solo offers dusk and blackout. | The Mac app uses local development libraries. A distributable Linux build and measurements on the older 8 GB integrated-graphics machine remain open. |
| Menu and HUD | Custom illustrated menus, portraits, inventory, Field Health, raid clock, extract list, control help and frame statistics. Window sizes, fullscreen, render quality, frame cap, VSync, outline and film controls, mouse settings, audio levels and display rollback. | Fullscreen follows the desktop mode. The shipped fonts are [Inter and Overpass Mono](assets/fonts/README.md). The requested DIN face remains open. |
| Raids and progress | 20-minute raids, extraction hold, retained gear on success, loss on death, timeout or abandonment, starter replacements, solo saves and a fresh start for incompatible or damaged data. Preferences are separate. | Online accounts, reconnect recovery and durable raid settlement are absent. |
| Jobs and traders | [15 story jobs and 15 optional jobs](design/progression/CONTRACTS.md). Five levels per trader, 70 listings, three tools and five recipes. [Buyer offers](captures/ui/trader-selection.webp) remain independent of stock. | Trader progression persists locally. Guest progress ends on disconnect. |
| [Stash and loot](LOOT.md) | 110 illustrated items in eleven categories with coloured backgrounds, footprint, weight and stack limits. 38 stackable types. Twenty container designs, timed individual searches, loose surface loot and hidden caches. Aim to search. Click or drag each item, quick-equip, rotate, sort, split, merge and drop. | Rarity, scarcity, prices and progression still need sustained playtesting. A placed prop does not automatically become searchable. |
| [Bags and ready gear](captures/ui/packed-bag.webp) | 8 × 32 stash, four pack sizes with 6, 12, 18 or 24 cargo cells, pockets, rig and seven quick-use keys. Open nested bags, move items between them and the top level, keep contents through transfers and account for weight. Cycles are rejected. | No fixed gameplay depth cap. The automated test reached 512 nested bags. Real storage and carried weight still matter. This part of the requested prototype is working. |
| [Loadout and workbench](captures/bench.webp) | Two long arms and one holster. Eight frames, four loads each and [32 mods](ARMOURY.md). Twenty parts require the workbench and twelve can be exchanged in a raid. Four primary weapons accept interchangeable main coils. Helmets accept light or night vision and vests accept a liner. | The [range tests](design/armoury/README.md) measure handling and shot placement. Live build preferences still need player feedback. |
| [Complete builds](captures/ui/fitted-stash.webp) | Each copy retains its module set and charge in the main stash, [nested bags](captures/ui/fitted-bag.webp), [raid loot](captures/ui/fitted-raid.webp), drops, bodies, extraction, saves and [exchange listings](captures/ui/fitted-exchange.webp). Weight and resale account for the whole build. | Double-click any copy at home to edit it in place. Its footprint stays the size of the base frame. The 24 saved designs per profile store fittings only. Earlier DC17 saves retain their gear, with the old mode selector returning to Standard. |
| Movement and survival | Sprint, jump, crouch, prone, lean, aim down sights, switch sights and adjust zoom. Food, hydration, stamina, carried weight and persistent, capped improvements to endurance, speed and jumping. | Longer-run tuning of movement, load and skill gains. |
| [Health and protection](captures/health.webp) | Head, chest, abdomen and four limbs. Light and heavy bleeding, bleed-out, regional treatment, venom, fractures, hard landings, aim disturbance and separate left and right limps. Human AI shares movement and aim penalties. Each armour copy has condition. Militia damage has its own protection class. | The game checks stance-aware body volumes and covered regions. Precise armour mesh coverage, ongoing blood loss for human AI and reopening wounds are absent. |
| Combat feedback | Limited penetration through designated thin surfaces, tested wall offsets, visible pulse trails and contacts, impact marks, blood spray, drips and floor pools. Humans and all four roaming Hollow forms have [articulated falls](captures/Impacts.webp). A direct impact transfers some of its remaining speed and direction to the struck region. The body can twist, slide or react to another hit. Bleeding alone adds no impulse. | Wider material coverage, collision consistency on both maps and cleanup of occasional visual intersections need review. |

## Earlier district measurements

The following table records the two compact scenarios. See [the current district comparison](WORLD-BUILD.md) for the two active districts and the earlier layouts.

| In the district data | Kestrel | Silt Marsh |
|---|---:|---:|
| Player start locations | 6 | 6 |
| Authored crossings | 6 | 6 |
| Exit sites | 4 | 4 |
| Guaranteed exits per runner | 2 | 2 |
| Principal named interiors | 7 | 7 |
| Working doors | 14 | 14 |
| Placed loot sites, including dead drops | 88 | 92 |
| Of those, surface loot sockets | 44 | 47 |
| Hidden dead drops | 10 | 12 |
| Contracts | 3 | 2 |

Each hidden drop starts with one to three draws from 58 eligible item types. Rare items receive much lower weights. Rival AI leaves the hidden drops alone. Another player can get there first. Some ordinary shelves and cellar hatches can be empty.

There are shifting troop concentrations, higher-value areas, guarded crossings and quieter detours. Optional pickups and a timed two-switch service route supplement the assigned pair of exits. Six crossings create choices. They do not guarantee six equally safe routes. [Route research](RAID-DESIGN.md) covers 13 reference locations. The next test is to observe which routes players actually choose, where they meet and how often one path dominates.

## Threats and atmosphere

| Request | What is working | Limits |
|---|---|---|
| [Character editor](captures/roster.webp) and [voices](VOICES.md) | One saved look combines independent faces, hair, clothing and voice. Equipped gear appears on the model in raids. Eleven original voices cover five player options and three militia uniforms. Four raider voices also play rivals. Browser and native builds carry 33 wheel lines, 378 event-specific takes and a separate telephone bank. | Review the balance against gunfire in a live squad and compare the two perspectives on an Undertide grab. |
| Militia and rivals | Each raid starts with 26 militia across 18 posts, including six mobile inspections. Eight more can arrive on the second shift. One post gets 3–5 guards and the others 1–3. Guards take cover, peek, spread out, rush, withdraw, call for help and search around the last sighting. Their [route planner](RAID-DESIGN.md#route-planning) considers gates, buildings, trunks and dangerous areas. Four AI scavengers move, search, compete for loot, fight, retreat and extract. When fewer than two survive, up to two late arrivals can fill vacated slots over the raid. | After losses, up to three guards can walk in across two relief patrols. [Arrival and route tests](RAID-DESIGN.md#pressure-tests) cover visibility, surviving posts and how often rivals win. The pacing still needs human playtests. |
| [Hollows](captures/hollows/pack.webp) | Six roaming creatures drawn from four types. Rasp rushes, Venin poisons, Halo launches energy and Canker leaves a hazardous pool. The Undertide attacks from the water. The Choir can roam, sing, rush, grab, throw, tire and die. Three territorial Horrors, a phone encounter and a bag ambush use dedicated slots. | The four Hollow forms share a body plan. The frequency and difficulty of the [nine visitors](THROUGHBORN.md) need more playtests. |
| Stealth and escapes | Sight, noise, darkness, cover, gradual detection, warning calls, last-known locations, door delays, fog, flashes, echo lures and tangle pads. Guards and monsters normally avoid one another and can collide during a pursuit. | Whether an early runner consistently gets enough warning, feels threatened and can break pursuit remains a playtest question. |
| Lighting and foliage | Neon lighting, ink contours, grain, bloom, wet reflections, rain, gusts, thunder, lightning, mist, smoke, window beams with dust, darkness, torches, flares, glow sticks and night vision. Trees and shrubs influence visibility. | The renderer uses inexpensive local light volumes and analytic fog. Full shadowed volumetric lighting is still experimental in the design notes. Grass provides visual cover and the AI uses authored brush volumes. Low- versus high-quality concealment and cost still need checking on hardware. |
| [Sound](art/audio/README.md) | 48 kHz stereo, transmission through barriers, doorway paths, terrain occlusion, filtering, early reflections and room tails. 100 footstep takes spanning five surfaces and five movements, plus gear, breath, creature and storm cues. Footsteps respond to load and vary independently of the four-take rotation. Navigation clicks and selected weapon mechanisms vary in pitch. Confirmations, warnings and coil tones stay fixed. 500 dry takes, 44 isolated mechanical sounds, 45 additional impact variations and 50 telephone recordings. | Generic ear filtering and simple rooms. No full multi-floor acoustics. Blind localisation, real device latency, noisy firefight mixes and physical headset checks remain open. The bank and stems were made locally without requiring Ableton or a custom plug-in. |

## Art and production

- **Concepts.** Private visual references stay out of source control. There are [paired exterior and interior studies for 15 locations](art/districts/README.md), 35 paired full-body and portrait illustrations across 32 archive entries and three preserved first-edition trader designs. The Hollow entry [switches between four forms](captures/ui/venin.webp). Portraits appear in the safehouse, trader screens and archive. Five new characters are marked **Coming soon**. The [Relay Log](src/relay.hpp) opens with eight public records. Each completed contract unlocks a recording, and completing all contracts unlocks the final entry. The [15 Horror dossiers](captures/horror-guide.webp) cover four Hollow forms, the Choir, Undertide and nine visitors.
- **World dressing.** [151 editable prop meshes](art/models/props/README.md) include vehicles, industrial machines, boiler equipment, gauges, gas bottles, welding gear, electronics, lamps, furniture, retail clutter, chapel fixtures, fences and cellar doors. [Sixteen pipe pieces](art/PIPEWORK.md) have 34 connection points. The [crossings library](art/models/Dead%20Current%20-%20Crossings.blend) supplies 16 pieces and the frontage library adds 27. The two districts use 147 distinct library meshes. There are 24 prints, plus posters, scattered paper, roads, kerbs, paths and height variation. Cellar hatches are search sites. The build does not provide a full underground level beneath them.
- **Characters.** [Eight fitted human outfits](MODELS.md) share a 26-joint rig and four clips. The project contains [head checks](captures/blender/heads.webp), [pose checks](captures/blender/poses.webp) and [split-screen turntables](tools/reel/turntables/README.md). Ordinary movement still uses procedural poses. The fitted skins are used in the archive, nearby rival searches and close human ragdolls. Extreme-pose clipping and a complete live animation workflow remain open.
- **Inventory art.** All [71 item images](captures/stash-items.webp) and 21 registered overlays are rendered locally from 3D meshes. The [batch tool](art/icons/README.md) supports named subsets, changed meshes, [three lighting presets](captures/ui/stash-lighting.webp) and artist edits. The native UI composes [150 assemblies](captures/ui/modular-icons.webp), or 300 combinations with charges. Rotation is supported. The packed atlas is 1.62 MB.
- **Authoring.** Local [Blender prop, character and stash projects](MODELS.md) exist. The prop importer supports static mesh overrides. Buildings use authored map data, and many original props and live characters are generated in code. A general round trip from an edited Blender character to every live pose is unfinished.
- **Presentation.** [Shareable reel](captures/Dead-Current-Share.mp4), [original music](captures/audio/The-Last-Broadcast.m4a), [title art](captures/Dead-Current-Title.webp) and [rebuild tools](tools/reel/README.md) are complete. The 1080p master and share cut run for 720 frames at 24 fps. The film mixes staged patrol and impact shots with an Undertide encounter driven by the simulation. The native desktop game remains the primary build. The [campaign site and solo browser preview](SITE.md) are packaged separately.

## Multiplayer and verification

The dedicated host simulates at 60 Hz for up to six players and sends active movement updates at 30 Hz. There is client prediction, input replay, bounded server rewind, separate reliable inventory traffic and Opus proximity chat with push-to-talk and mute. The in-session exchange supports listing a specific stack or equipment copy, purchasing and cancellation. Trades affect trader prices. Disconnecting clears that online profile and removes its listings. Public matchmaking and a persistent player economy are absent.

The macOS Release, sanitizer and clean public builds each passed **72 native tests**. All 23 Playwright checks passed, including character previews, equipment and voice review. The WebAssembly smoke test exercised both districts, a full raid transition, five resizes, reset, controls and WebGL 2. The Blender cache check changed a test torch and rebuilt four images, leaving 87 unchanged. A freshly created Mac app verified 22 resources, passed signature checks and decoded all 1,200 voices with no display. The headless renderer produced 78 identical images from the checkout and the packaged resources, including the nine visitors and 18 Kiln Ox studies. The packager also rejected the obsolete offscreen executable that failed at launch. A real Finder launch still needs checking after that fix. In 4,096 human and 4,096 Hollow test falls, the largest centre displacement was 1.82 m or less. Additional tests cover collisions at moving doors and later hits on resting limbs.

The main network test covered 216 simulated scenarios, 864 client traces and 147,744 motion packets. The moving runner’s corrections were 0.122 m at the 95th percentile, 0.245 m at the 99th and 1.266 m at worst. A broader test included sprinting and low frame rates. All 5,184 traces across 1,296 scenarios converged, with a worst correction of 2.268 m. Every run included a 250 ms outage. This environment denied UDP socket binding, so live sessions and microphone chat remain unverified. See [measurements and limits](RESEARCH.md#evidence-from-this-build).

## Still open

| Area | Outstanding work |
|---|---|
| Desktop and online | Confirm a real Mac launch and older Linux frame times, test headset localisation and microphone capture, and run six clients across real connections. The Mac development app relies on local libraries. |
| Presentation | The four future militia designs, a wider range of live character poses and a full animation round trip from Blender. The art gallery includes future characters. |
| Systems | Account persistence, reconnect and trading history, expanded crafting and module dependencies, a purpose for specimen research, and long-term trader balance. The prototype uses three fictional pulse frames. |
| Environments | Check sightlines in real matches, physical coverage against visible armour edges, more destructible surfaces and occasional intersections in death poses. Check door reversals under real network latency. |
| Release | The campaign site includes social previews, the revised film, interactive equipment, characters, dossiers and the resizable solo build. GitHub Pages publishes the `docs/` directory from `main` at [dead-current](https://orderandchaos-mkii.github.io/dead-current/). |

## Recommended order of work

1. **Measure one ordinary raid on the target Linux laptop.** Record frame-time spikes, memory, audio dropouts, cover visibility and the hardest indoor-to-outdoor transitions.
2. **Run a six-player session over actual connections.** Check voice direction, simultaneous looting and trades, door timing, position corrections and extraction under latency.
3. **Decide what survives disconnects and implement it.** Persist the online stash, equipment and completed trades, then test reconnects, interruptions and duplicate settlements.
4. **Expand the playable content.** Broaden the equipment catalogue, vary mission objectives and improve live character animation. Use playtest evidence to tune the routes and encounters.

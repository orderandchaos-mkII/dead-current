# Dead Current · Weapon handling and the workbench

[Fit a gun](../../ARMOURY.md) · [Try the Armoury](https://orderandchaos-mkii.github.io/dead-current/armoury/) · [Watch and hear six shots](../../docs/armoury/lumen-fittings.mp4) · [See every part](../../art/armoury/modules.webp)

## What the coil buys you

[Compare both coils on a fresh profile](coil-preview.webp). Open **Workbench → Catalogue**, select **Coil** and hover over each winding. Ion stocks Dusk after *Clock drift* at level 2 and Redline after *Eight seconds* at level 4. Both can also turn up in weapon crates.

Take a Lumen, a 12 E magazine and a Shard pack. Keep the rest of the weapon unchanged. The teal, blue and red windings indicate the fitted hardware in the hand, on another player and at the bench.

| Fitting | Shots | Power per hit | 90% range | Rate | Kick | First shot reset | Aim time | Report | Flash |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Standard | 12 | 34 | 108 m | 200 rpm | 2.30° | 350 ms | 180 ms | 100% | 100% |
| Dusk | 18 | 25.84 | 87.5 m | 225 rpm | 1.40° | 300 ms | 180 ms | 58% | 62% |
| Redline | 8 | 43.52 | 124.2 m | 150 rpm | 3.63° | 417 ms | 180 ms | 121% | 123% |
| Standard + Veil | 12 | 26 | 90.7 m | 200 rpm | 2.30° | 350 ms | 200 ms | 22% | 7.5% |
| Dusk + Hush | 18 | 22.04 | 77.9 m | 225 rpm | 1.40° | 300 ms | 192 ms | 22.04% | 14.26% |
| Redline + Hush | 8 | 37.12 | 110.5 m | 150 rpm | 3.63° | 417 ms | 192 ms | 45.98% | 28.29% |

**Two quiet builds tell the story.** Standard + Veil and Dusk + Hush have almost identical report gain. In a dark corridor Veil gives away less light. In a long exchange Dusk lets you fire six more times and recover faster. If you take the long shot across a yard, Veil has the edge on reach and power. The muzzle changes the shape of the sound, so equal gain can still sound different.

**One energy unit is six ticks of charge.** Standard uses six per shot, Dusk four, Redline nine. Only whole shots appear on the counter. The gun keeps any remaining charge when reloaded with the same pack, stowed, traded or refitted. A change of pack returns whole units and spends the last fraction. Shrinking a magazine returns the excess. If a refit makes a full magazine unable to fire a single shot, the next reload can replace its tapped unit. [Kit](../../src/gear.hpp) holds the energy and [the workbench](../../src/workbench.cpp) checks the entire exchange before moving parts.

![Six shots into the same room, showing how the muzzle and coil change the light](../../captures/bench-flash.webp)

## What informed the design

| Finding | Decision for Dead Current |
|---|---|
| [Battlestate’s suppressor revision](https://steamcommunity.com/games/3932890/announcements/detail/523118018927001880) reduced their recoil benefit after widespread use. | Hush and Veil pay in power, reach and aim time. Post and Cradle serve recoil control. |
| [DICE reported roughly 80% take-up for certain extended magazines](https://www.ea.com/games/battlefield/battlefield-6/news/battlefield-6-game-update-2-1-2-0). [Bungie adjusted magazine sizes around an upgrade](https://www.bungie.net/7/en/News/Article/marathon_update_1_3_0). | Show complete shots for the exact combination. Extra capacity slows both reload and sight acquisition. Keep fractions in the magazine so firing one round and reloading cannot create free energy. |
| [Modern Warfare III simplified Gunsmith](https://www.callofduty.com/blog/2023/11/call-of-duty-modern-warfare-III-launch-comms-weapons-detail) and made attachment effects easier to compare. | Preview the actual gun, including its other mods. Show the change in ms, degrees, shots and distance. Save a name and a parts list. Leave ammunition and ownership with the individual gun. |
| [Siege separates sight motion from accuracy](https://www.ubisoft.com/en-us/game/rainbow-six/siege/news-updates/3jBlCdtRBQx2sCjmY2umNu/y9s1-designers-notes). [Riot changed the distribution of moving shots](https://playvalorant.com/en-us/news/game-updates/valorant-patch-notes-6-11/). | Keep the sight responsive during the raise. Reach full rested accuracy at the listed time. Give moving shots a wider, evenly sampled disk. |
| [Embark adjusted dispersion growth on the Stitcher](https://arcraiders.com/news/shrouded-sky-patch-notes-1-17-0) and [extended ADS modifiers to scoped weapons](https://arcraiders.com/news/patch-notes-1-29-0). | Separate the opening shot, cost per follow-up and recovery. A sight, grip or barrel can change one without improving all three. |
| [Guerrilla used a combined cone and point light for gunfire](https://www.guerrilla-games.com/media/News/Files/GDC09_Valient_Rendering_Technology_Of_Killzone_2_Extended_Presenter_Notes.pdf#page=4). [Embark recorded gunfire from several listening positions](https://arcraiders.com/news/soundscapes-blog). | Light the near wall as well as the surface downrange. Shape the sound across distance, with distinct close attack, body and room response. Keep the shot recognisable through a suppressor. |

Detailed studies cover [Tarkov](research/tarkov.md), [Battlefield](research/battlefield.md), [Call of Duty](research/call-of-duty.md), [accuracy and timing](research/accuracy.md), [muzzle light](research/muzzle-light.md) and [gunfire sound](research/report-sound.md).

## Handling targets

These are factory values with the standard load. Aim is the nominal time to 95% alignment. The simulation accepts the first fully aligned shot on the next 60 Hz tick. Sway is the standing horizontal envelope. Hip radius describes where a rested shot centre can land at 10 m. For shotguns, pellet scatter adds its own pattern. Reset includes the five-tick hold after firing.

| Frame | Aim | Sway | Hip radius | Bloom per shot | Reset | Kick |
|---|---:|---:|---:|---:|---:|---:|
| Lumen | 180 ms | 0.61 mrad | 26 cm | 6.0 mrad | 350 ms | 2.30° |
| Vesper | 160 ms | 0.74 mrad | 22 cm | 4.8 mrad | 283 ms | 1.38° |
| Kite | 115 ms | 0.88 mrad | 20 cm | 5.0 mrad | 283 ms | 1.84° |
| Keel | 255 ms | 0.36 mrad | 32 cm | 9.0 mrad | 617 ms | 4.12° |
| Shrike | 145 ms | 0.80 mrad | 18 cm | 3.9 mrad | 250 ms | 1.35° |
| Morrow | 135 ms | 0.75 mrad | 25 cm | 8.0 mrad | 433 ms | 3.72° |
| Breaker | 212 ms | 0.71 mrad | 24 cm | 10.0 mrad | 583 ms | 6.90° |
| Toll | 160 ms | 0.96 mrad | 20 cm | 10.0 mrad | 617 ms | 8.70° |

**Read the sight.** A stationary, fully aimed first shot follows the visible sight, including sway. Braking, landing, firing again or moving during the raise leaves a cone around it. Crouching multiplies that cone by 0.78, going prone by 0.57. The reticle follows the cone. On the web, pin a build in Flight Test and move the distance slider to see both hip-fire diameters against a 45 cm target.

**Read the timing.** Recoil displaces the sight. Bloom adds spread around it. The Lumen cycles every 300 ms but takes 350 ms to clear its first shot of bloom. Post reduces the kick and accelerates recovery. A higher rate of fire can make it harder to keep the next pulse on the same point. [Handling](../../src/gear.cpp) and [accepted shots](../../src/fire.cpp) use the same numbers as the bench.

## Costs by part

These are changes from the same frame with that socket empty. Aim times add in milliseconds. Sway changes add in milliradians. Percentages multiply unless marked as a capacity, time or point change. The frame’s cycling limit and 60 Hz ticks can absorb a small interval improvement. Check the final rate in the preview.

### Safehouse assembly

| Part | Benefit | Cost or constraint |
|---|---|---|
| Dusk | Three shots per 2 E, 39% less kick, quieter and dimmer | 24% less power, 19% less range, more drop |
| Redline | 28% more power, 15% more range, flatter trajectory | Two shots per 3 E, 58% more kick, 35% longer interval, +0.09 sway, louder and brighter |
| Reservoir | +8 E | +22 ms aim, +0.65 s reload |
| Drum | +14 E | +42 ms aim, +0.12 sway, 10% wider hip cone, +0.94 s reload |
| Flux | 25% shorter interval, enables Echo | 7% less range, +0.08 sway, 14% more bloom, excludes Hush and Veil |
| Flywheel | 30% shorter reload, −9 ms aim | −2 E |
| Echo | +5 power, 8% more range | Requires Flux, 16% more kick |
| Gyro | 40% less drop at a given range, −0.06 sway | +20 ms aim |
| Cascade | Up to 30% faster fire | 18% less power, 12% more bloom |
| Glass | Two extra steps of maximum magnification | +23 ms aim, +0.06 sway, locks Prism or Oracle in the field |
| Spur | 22% shorter reload | 9% more kick |
| Walnut | 12% less kick | +14 ms aim |
| Cradle | 24% less kick, −0.16 sway, 14% faster recovery | +32 ms aim |
| Strut | −14 ms aim, 11% shorter reload | 11% more kick, +0.09 sway, 8% slower recovery |
| Lance | 26% more range, narrower pellet pattern | +36 ms aim, +0.19 sway, 17% wider hip cone, 8% longer interval |
| Stub | −22 ms aim, 16% tighter hip cone, 12% shorter interval | 18% less range, 9% more kick, wider pellet pattern |
| Pull tab | 22% shorter reload, −6 ms aim | −2 E |
| Deep well | +6 E on Shard frames | +24 ms aim, +0.24 s reload |
| Spine | +10 E on Ribbon frames | +32 ms aim, +0.29 s reload |
| Heel | +4 E on Spark frames | +14 ms aim, +0.16 s reload |

### Field fittings

| Part | Benefit | Cost or constraint |
|---|---|---|
| Pinpoint | 1.25–2×, −8 ms aim | +0.09 sway |
| Prism | 1.5–4× | +19 ms aim |
| Oracle | 2–6× | +36 ms aim |
| Horizon | 4–8× | +58 ms aim, +0.07 sway |
| Torch | Toggle the beam with L | +10 ms aim, visible light |
| Laser | 34% tighter hip cone | +0.06 sway, visible beam |
| Rake | −18 ms aim, 9% tighter hip cone, 9% shorter interval | +0.18 sway |
| Post | 18% less kick, 18% faster bloom recovery | +19 ms aim, 5% wider hip cone |
| Hush | 38% report gain, 23% flash | −5 power, 11% less range, +12 ms aim |
| Veil | 22% report gain, 7.5% flash | −8 power, 16% less range, +20 ms aim, +0.07 sway |
| Surge | +10 power, 14% more range | 17% more kick, 25% longer interval, 28% more flash |
| Choke | 44% tighter pellet radius, 21% less flash | +11 ms aim, no pellet benefit on slugs |

## Sound and light checks

**Listen at two distances.** In the [firing range](../../ARMOURY.md#firing-range), fire from the lane, then press V and repeat beside the target. A fresh trigger preserves the coil, muzzle, load and barrel that made the shot. The Armoury offers 66 frame, muzzle and coil combinations with standard loads and barrels. In a raid the listener’s position, building, openings and distance also shape the result.

**Check the encoded sound.** All 66 Armoury reports decode to distinct waveforms. In every frame and coil combination the RMS level drops from the bare muzzle to Hush to Veil. For the standard Lumen the decoded stereo clips measure −22.01, −25.32 and −28.61 dBFS RMS respectively over 1.2 s. The gain percentages describe the source signal. The weapon body and mechanical sounds still contribute to the mixed result.

**Separate player audio from AI response.** [Network delivery](../../src/audio.hpp) cuts off at 380 m for a normal report, 245 m for Dusk, 143 m for Hush and 112 m for Veil. These are ceilings. [AI hearing](../../src/hearing.cpp) starts at 30 m for an energy weapon or 44 m for a shotgun and scales with report gain before path and reaction checks. A standard Lumen with Hush starts at 11.4 m and Veil at 6.6 m.

**Test the wall.** The [renderer](../../src/device-fire.inc) selects the strongest nearby flash by intensity and distance. The [shader](../../assets/scene.frag) casts a forward lobe and softer spill to the sides for up to 78 ms. It uses one world light with an 8 m radius and up to 16 [structural blockers](../../src/muzzle-cover.hpp), including moving door leaves. Thin decorative props and simultaneous secondary flashes can lack individual light or shadow. Reduced flashes scales the pulse to 28%.

In the 1280 × 720 Highcross test, the same frame was drawn with the world light enabled and disabled. The 127 × 190 wall patch at (355, 165) excluded the gun and muzzle sprite. Values below are mean absolute channel changes on an 8-bit RGB readback. They depend on the surface and exposure.

| Standard | Hush | Veil | Surge | Dusk | Redline |
|---:|---:|---:|---:|---:|---:|
| 42.87 | 9.87 | 3.25 | 57.04 | 24.85 | 46.51 |

Four views behind a solid wall showed zero changed pixels. Disabling the blockers in the control exposed leaks with peak differences of 14–39 levels. A witness on the firing side saw a peak of 104 with the blockers enabled. On an M2 Max using WebGL 2 through ANGLE Metal, the middle half of 21 five-frame batches took 6.94–7.86 ms per frame with the masked light and 6.72–7.62 ms with it off. The ranges overlap. This frozen interior test cannot predict a busy outdoor raid.

## Regression checks

* [Magazine tests](../../tests/frames.cpp) exercise 22,860 combinations of frame, core, magazine, coil and remaining energy. They compare bulk against split reloads, drain every magazine and check that unloading can only return whole units.
* [Fire](../../tests/fire.cpp) checks 1,024 accepted impacts, repeatability, movement, stance, recoil and recovery. [Device](../../tests/device.cpp) covers both sides of district gates during travel and the close-wall case.
* [Inventory](../../tests/stowed.cpp), [UI](../../tests/ammo-ui.cpp) and [replication](../../tests/replication.cpp) exercise the physical copy, profile and host. A saved build contains no items. A failed refit leaves all items in place.
* [Armoury verification](../../tools/site/check-armoury.cjs) compares 8,885,376 builds against the native catalogue. It checks each of 174 compatible frame and part pairs for a measurable downside beyond weight. A paid cost does not guarantee equal popularity. Watch pick rates, second-shot placement and time spent exposed during reloads in playtests.

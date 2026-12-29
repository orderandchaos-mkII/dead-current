# Battlefield weapon mods

*Study notes from 28 December 2026. Measurements and suggestions below refer to the build under study. See the [release settings and test results](../README.md) for the final values.*

**Give each part a job the player can feel during a fight.** For Dead Current, keep socket competition, weight, energy and time exposed as the main costs. An extra points budget would still leave room for one build to win every encounter.

## What the developers changed

| Evidence | Design lesson |
|---|---|
| Battlefield 6 has a [100-point allowance](https://help.ea.com/en/articles/battlefield/battlefield-6/how-to-build-loadouts/). EA reported roughly **80% use** for selected extended magazines on the KV9, SCW-10 and SG 553R, without publishing win rates or sample sizes. [Update 2.1.2.0, 10 November 2026](https://www.ea.com/games/battlefield/battlefield-6/news/battlefield-6-game-update-2-1-2-0) slowed drawing these builds and aiming down sights (ADS) on the larger KV9 and SCW-10 options. It removed Synthetic Tip ammunition specifically from the DRS-IAR. | A long reload costs little if the magazine lasts the whole fight. Measure how often the penalty occurs. Keep compatibility fixes local to the offending pairing. |
| [BF6 update 1.3.2.0, 9 June 2026](https://www.ea.com/games/battlefield/battlefield-6/news/battlefield-6-game-update-1-3-2-0) cut Extended Barrels from 15 points to 5 and removed their ADS speed bonus. In the [21 October developer Q&A](https://www.ea.com/games/battlefield/news/battlefield-6-community-update-more-to-season-5), the team acknowledged expensive parts with little uptake and kept the Actuated Module focused on reducing sway. | When one part covers several roles, split off a bonus and lower the price. Compare take-up among players who own compatible alternatives. |
| [BF6 update 1.3.3.0, 30 June 2026](https://www.ea.com/games/battlefield/battlefield-6/news/battlefield-6-game-update-1-3-3-0) reduced recoil variation while raising dispersion growth by 14% on average. High-output weapons saw larger penalties after shot one. | Show aim movement and the spread of impacts around it separately in the range. |
| [Battlefield 2042 update 4.0, 19 April 2022](https://www.ea.com/en-gb/games/battlefield/battlefield-2042/news/battlefield-2042-update-notes-4-0) addressed near-identical parts. On the AC-42, Warhawk traded accuracy for recoil control, Rattlesnake improved hip fire at the expense of aimed accuracy, and the Maul hybrid sight took longer to raise. [Update 8.9.0, 17 June 2025](https://www.ea.com/games/battlefield/battlefield-2042/news/battlefield-2042-update-notes-8-9-0) added lighter magazines with fewer shots and fixed missing reload penalties on several extended feeds. | Compare each mod in the action it changes. Check the first aimed shot, a moving burst and a second encounter after a reload. |

## What community measurements support

[Sym’s BF4 mechanics](https://sym.gg/legacy/pages/bf4/bf4_dataWeapon.html) distinguish camera kick, dispersion growth per shot and recovery once the next shot is ready. [Barticle’s guide using Symthic 1.34](https://gamefaqs.gamespot.com/ps4/706551-battlefield-4/faqs/68610) gives the compensator −25% horizontal recoil and +30% spread growth per shot. The stubby grip cuts growth by 20%. With multiplicative stacking, the pair would leave only 4% extra growth. That calculation illustrates why a second socket can erase most of the first part’s cost.

In [March 2026 BF6 testing](https://www.reddit.com/r/LowSodiumBattlefield/comments/1s2gxgm), the author reports averaging over 60 recoil plots across three weapons per data point. The tested grips changed kick magnitude with little change in mean direction. The sample predates June’s recoil changes. It cannot establish a universal best grip or the hit rate while moving.

## Dead Current checks

These are calculations from the [Armoury solver](../../../docs/armoury/solver.js) and [native rules](../../../src/gear.hpp) on 28 December 2026. Raid outcomes still need playtesting.

* **Rake can add weight without speeding up shots.** Vesper with Dusk drops from 147.9 to 134.6 ms nominal cooldown. Both take nine ticks at 60 Hz, or 400 rounds/min. Across all legal core, muzzle, chip, barrel and coil combinations with standard ammunition and other sockets empty, Rake left the displayed rate unchanged on 129 of 504 Vesper builds and 163 of 504 Shrike builds. Show effective cadence. Try faster recoil recovery for Rake while Post reduces kick magnitude.
* **Test two contacts.** Shrike with Dusk fires 36 times, reloads in 1.21 s and weighs 4.05 kg loaded. Pull tab gives 33 shots, 0.94 s and 4.20 kg. Drum and Spine together give 72 shots, 2.44 s and 7.66 kg. Replay the same route with equal total energy. Log shots left at contact two, time exposed reloading and loot carried home. Trial a slower draw only if the larger build wins both encounters consistently.
* **Test stacks against the factory frame.** Walnut × Post × Cradle leaves 54.8% kick. Even with Redline the result is 86.65% of factory kick. Compare second-shot error and recovery time at fixed stance and aim. Keep zoom, injury sway and [shotgun scatter](../../../src/fire.cpp) separate. Ordinary energy shots already follow the aim ray without random bloom.
* **Measure who hears the shot.** On a standard-coil Shrike, Hush and Veil reduce power from 17 to 12 and 9. Their base [AI hearing radii](../../../src/hearing.cpp) are 11.4 m and 6.6 m. Both share a [143 m player audio cutoff](../../../src/audio.hpp), with different gain. Test AI reactions and human detection separately in open space and behind a door.

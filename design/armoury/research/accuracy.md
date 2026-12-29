# Hip fire, sight alignment and shot recovery

*Study notes from 28 December 2026. Measurements and suggestions below refer to the build under study. See the [release settings and test results](../README.md) for the final values.*

**Keep fully aimed single shots on the visible line of aim.** Give hip fire a distance limit through a visible cone. Recoil moves the aim point after each shot. Sway moves it before the shot. Dispersion determines where the shot goes relative to that point. Test each separately.

## What the reference games tuned

| Evidence | What to take into the range |
|---|---|
| [Siege Y9S1, 26 February 2024](https://www.ubisoft.com/en-us/game/rainbow-six/siege/news-updates/3jBlCdtRBQx2sCjmY2umNu/y9s1-designers-notes) paired 240 ms handgun aim time with early accuracy, 520 ms marksman aim with linear accuracy and 520 ms assault rifle aim with late accuracy. [Squad 8.2, 6 December 2024](https://www.joinsquad.com/updates/squad---v8-2-release-notes) gave SMGs 200 ms and 90% movement while aiming, rifles 300–450 ms and 60–70%, and tuned stabilisation separately. | Time to raise the sight, time to accurate fire and speed while aiming down sights (ADS) are separate choices. The published durations use each game’s own definition. |
| [VALORANT 6.11, June 2023](https://playvalorant.com/en-us/news/game-updates/valorant-patch-notes-6-11/) made moving shots nearly uniform in the cone while retaining centre bias when stationary. The Frenzy reached maximum spread on shot five, previously six. [Patch 0.50, May 2020](https://playvalorant.com/en-gb/news/game-updates/valorant-patch-notes-0-50/) set full recovery to 375 ms on the Vandal and 350 ms on the Phantom, with separate penalties for tapping early. | Distribution, burst length and recovery each change hit rates. Check shots one, two and five and the next tap after a pause. |
| [VALORANT 3.0, June 2021](https://playvalorant.com/en-us/news/game-updates/valorant-patch-notes-3-0/) reduced the movement threshold for accuracy from 30% to 27.5%. Being hit could slow a runner enough to confer accuracy. [Arma 3’s sway design](https://dev.arma3.com/post/oprep-weapon-sway-fatigue) separated breathing from grip, with fatigue and injury affecting them differently. | Check speed after collision, transitions out of sprint and wounded movement. Let crouching calm resting sway. Keep injury jolts legible even on a braced frame. |

## Dead Current measurements

Native handling snapshot, 28 December 2026. I advanced [Kit::raise](../../../src/gear.cpp) from rest at 60 Hz and recorded the first tick reaching 95% alignment. For sway I sampled the length of [shooterAngles](../../../src/game.hpp) on ticks 0–71,999, standing healthy at full ADS without firing. The last column gives the radius containing 95% of those aim offsets. At 50 m, 1 milliradian (mrad) is about 5 cm.

| Factory frame | Listed time to 95% | First tick at 95% | Sway radius, mrad |
|---|---:|---:|---:|
| Kite | 115 ms | 7 | 0.904 |
| Morrow | 135 ms | 9 | 0.770 |
| Shrike | 145 ms | 9 | 0.822 |
| Vesper | 160 ms | 10 | 0.760 |
| Toll | 160 ms | 10 | 0.986 |
| Lumen | 180 ms | 11 | 0.627 |
| Breaker | 212 ms | 13 | 0.729 |
| Keel | 255 ms | 16 | 0.370 |

The exponential raise reaches **77.6% alignment halfway through the listed duration**. The [original HUD](../../../src/raid-hud.cpp) hid its fixed arcs at 70%, just 40.2% of the way through that time. For a linear precision transition, convert shoulder fraction `s` to elapsed fraction `u = log(max(0.05, 1 − s)) / log(0.05)`. Try `1 − u` as the remaining hip radius, or `1 − u²` to keep precision late on Keel. A partial raise needs to be reversible.

## How wide should the cone be?

This is a **proposed distribution test**. At each half-angle I tested 100,000 centred shots against a flat 45 cm diameter circle. Each trial used the upper 16 bits of [shotSeed](../../../src/fire.cpp) at tick `2 + 7i`, slot 0, raid seed 190840, with `i` starting at zero. These rates isolate dispersion, excluding drift, drop, recoil and player aim.

| Half-angle | 5 m | 10 m | 15 m | 25 m |
|---|---:|---:|---:|---:|
| 1.5° | 100% | 73.8% | 32.8% | 11.9% |
| 2° | 100% | 41.5% | 18.4% | 6.6% |
| 3° | 73.8% | 18.3% | 8.1% | 3.0% |
| 4° | 41.4% | 10.4% | 4.5% | 1.7% |

For a [uniform disk](https://pbr-book.org/3ed-2018/Monte_Carlo_Integration/2D_Sampling_with_Multidimensional_Transformations), sample independent uniform fractions `U,V`. Use slope `sqrt(U) × tan(halfAngle)` and azimuth `2πV` in the shot’s local right/up plane. The trial used `U = (bits + 0.5) / 65536`. It put 24.94% inside half radius, close to the expected 25%. Using `U` directly would put 50% there.

Every sampled rate came within 0.1 percentage point of `min(1, (0.225 / (distance × tan(halfAngle)))²)`. The centred circle tests radius only. Check quadrants on a wall to detect directional bias. For buck, shift the shell centre once and retain the eight existing pellet offsets. Choke should still change that inner pattern.

## First playtest

* **Movement.** Try 1.5° on compact frames and 2° on long frames at rest. Blend towards 3° walking and 4° sprinting with actual horizontal speed. Test wall contact, landing, immediately reversing direction and carrying a full bag. Avoid granting full precision on a single slow tick during a reversal.
* **Bursts.** Trial a hip penalty of 0.25° after each accepted shot, capped at 1°. Following [Sym’s BF4 analysis](https://sym.gg/legacy/pages/bf4/bf4_dataWeapon.html), begin recovery after the firing interval. Subtract 1/12° per extra idle tick. A capped stock Shrike takes 8 + 12 ticks, about 333 ms from the last shot, to return to base. Fade the combined cone with alignment. Preserve accumulated error across aim taps.
* **Display.** Draw the outer arcs at `360 × focal × tan(halfAngle)` in the 720-unit HUD, using the [current world projection](../../../src/render.cpp). At hip, 2° gives 18.5 units. Keep the centre visible through hit and pickup feedback. [Battlefield 6’s optional indicator](https://www.ea.com/games/battlefield/battlefield-6/news/battlefield-6-community-update-top-gun-incoming) expands with movement and sustained fire during ADS.
* **Replay.** Apply aim, spread and recovery on [fixed simulation ticks](https://gafferongames.com/post/fix_your_timestep/). Use separate deterministic samples for cone, kick and pellet rotation. Keep the host’s accepted shot and rewind authoritative. Log the aim ray, sampled ray and impact on that tick. [Riot’s hit registration breakdown](https://playvalorant.com/en-gb/news/dev/the-state-of-hit-registration/) explains why the tracer can appear a frame later. Replay identical tick inputs at 30, 60 and 144 fps with bob and arm motion on and off. Require matching shot ticks, hit results and angular offsets within float tolerance.

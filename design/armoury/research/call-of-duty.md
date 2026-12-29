# Call of Duty Gunsmith

*Study notes from 28 December 2026. Measurements and suggestions below refer to the build under study. See the [release settings and test results](../README.md) for the final values.*

**Measure where the next shot lands at the cadence the player can actually fire.** On Dead Current’s Shrike, Redline adds 58% kick. Its longer cycle leaves almost exactly the same vertical error on shot two as the factory coil.

## How the attachment economy changed

| Published evidence | Implication for Dead Current |
|---|---|
| [Black Ops Cold War, 13 November 2020](https://www.callofduty.com/blog/2020/11/Black-Ops-Cold-War-Loadouts-Guide) allowed five parts on most weapons and eight on a primary with Gunfighter. [Black Ops 6, 18 October 2024](https://www.callofduty.com/blog/2024/10/call-of-duty-black-ops-6-launch-comms-weapons-attachments-intel) kept that choice, concentrated handling benefits in rear grips and gave most parts few or no penalties. An SMG had nine categories competing for five points. | A positive-only mod still consumes a scarce point. Our eleven sockets have no shared point limit. Keep clear alternatives within each socket and test what fitting costs in carry weight, reload exposure, energy or field flexibility. |
| [Modern Warfare III, 3 November 2023](https://www.callofduty.com/blog/2023/11/call-of-duty-modern-warfare-III-launch-comms-weapons-detail) removed MWII’s tuning sliders after feedback. Players could filter by stat and compare parts in milliseconds or degrees. BO6 propagated edits across modes. [Black Ops 7, 7 November 2025](https://www.callofduty.com/blog/2025/11/call-of-duty-black-ops-7-ready-for-launch-weapons-equipment) let players import a build while retaining unlock requirements. | Keep discrete parts. Pin the current build, preview a linked recipe and mark missing or bench-only parts. Let players duplicate it before editing. A recipe must leave stash contents and partial charge intact. |
| [BO6’s July 2025 update](https://www.callofduty.com/patchnotes/2025/05/call-of-duty-black-ops-6-season-04-patch-notes) addressed both low usage across weapons and specific pairings. On the AK-74, Rapid Fire went from +5% to +9% fire rate while its vertical recoil penalty fell from 25% to 15%. [Warzone, 3 June 2026](https://www.callofduty.com/patchnotes/2026/06/call-of-duty-bo7-warzone-season-04-patch-notes) identified a near-default muzzle. In Battle Royale and Resurgence it cut that part’s range bonus on the AK-27 from 12% to 8% and raised an alternative to 10% across BO7 assault rifles. | Track picks by frame among owners of compatible alternatives. Check outcomes by encounter distance and load carried. The developers reported a preference without publishing a pick rate or proving a win advantage. |

## Aim and visibility

[Warzone, 7 February 2024](https://www.callofduty.com/patchnotes/2024/02/call-of-duty-mwiii-warzone-season-2-patch-notes) anchored initial aim to the crosshair and ramped idle sway speed over three seconds for non-snipers. [On 10 December 2024](https://www.callofduty.com/patchnotes/2024/11/call-of-duty-bo6-warzone-season-01-patch-notes), BO6 weapons in Warzone gained a 2.2 s sway delay, extended to 2.9 s with Target Laser. [On 16 December 2025](https://www.callofduty.com/patchnotes/2025/12/call-of-duty-bo7-warzone-season-01-patch-notes), the team explained that stabilisation smooths camera, reticle and weapon motion while preserving the recoil pattern.

One [player’s 60 fps XM4 test, 28 December 2020](https://www.reddit.com/r/CODLoadouts/comments/kliq5b) timed input to the end of zoom. Two magazine variants produced 19–20 and 23–24 frames. The author flagged an inconsistent one-frame difference. This measures a visual transition on one historical build. In Dead Current, [zoom](../../../src/app.cpp) reaches 90% in about 121 ms from rest. [Aiming down sights](../../../src/fire.cpp) scales a new recoil impulse to 76% as soon as the input is active. Test both timings separately. Keep the healthy first shot centred and preserve injury effects with arm motion disabled.

## Native checks on 28 December 2026

For a standing, healthy Shrike with Ribbon, hold aim and fire from rest without correcting. Apply [Kick::settle](../../../src/game.hpp) every 60 Hz tick between shots. The table reports the base kick before aiming modifiers and the remaining vertical aim offset immediately before each shot.

| Fitted parts | Ticks per shot | Base kick | Shot 2 | Shot 5 |
|---|---:|---:|---:|---:|
| Factory | 8 | 1.350° | 0.324° | 0.388° |
| Redline | 10 | 2.133° | 0.329° | 0.367° |
| Redline, Walnut, Post, Cradle | 10 | 1.170° | 0.180° | 0.201° |
| Flux, Cascade | 5 | 1.350° | 0.605° | 0.903° |
| Flux, Cascade, Rake | 4 | 1.350° | 0.723° | 1.234° |

These are deterministic calculations from the game code. Test Redline’s 16 shots against the factory 24 and the extra 2.48 kg of the fully braced build before adjusting recoil. A five-shot trace in the range would reveal the recovery cost of Flux and Cascade.

**Rake can add 330 g for zero extra cadence.** Across all 2,960,064 legal Rake builds, removing just Rake preserved the firing interval in **350,892 builds (11.85%)**. Keel’s [430 ms cycle floor](../../../src/gear.hpp) explains 34,668 ties. The [60 Hz countdown](../../../src/game.cpp) explains the other 316,224. Native enumeration and the [Armoury solver](../../../docs/armoury/solver.js) agreed. Each legal build counts once, regardless of use. Show effective cadence in the [workbench](../../../src/workshop.cpp) and flag unchanged speed before purchase.

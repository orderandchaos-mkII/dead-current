# Escape from Tarkov weapon mods

*Study notes from 28 December 2026. Measurements and suggestions below refer to the build under study. See the [release settings and test results](../README.md) for the final values.*

**Judge a mod at the moment its cost matters.** A foregrip earns its weight if it brings the sights closer to the target by the time the next shot is ready. A quieter coil earns its place if it keeps another patrol out of the fight.

## Where builds converged

Battlestate described suppressors as nearly universal in [patch 1.0.2.5, 5 March 2026](https://steamcommunity.com/games/3932890/announcements/detail/523118018927001880). It reduced their recoil benefit, including stacked combinations, eased their handling penalty and improved louder alternatives. It also narrowed the advantage of expensive grips and stocks and softened magazine penalties where players had no alternative.

In [1.0.4.5, 20 April 2026](https://steamcommunity.com/games/3932890/announcements/detail/685251502317503193), the team increased the handling penalty for suppressors and reduced their recoil benefit again. Long barrels traded handling for control. Handguards now restored handling and lost their recoil bonus. Several base weapons improved alongside the parts. Neither release gives pick rates after the changes. Track how often players choose each build when they own both options, split by frame and encounter distance.

## What the evidence supports

| Evidence | Implication for the bench |
|---|---|
| A [November 2019 player test](https://www.reddit.com/r/EscapefromTarkov/comments/dwcvu0/yes_your_gun_weight_does_matter_tested/) kept parts and ergonomics constant and changed ammunition load from empty to full. At 3.067 and 4.267 kg, stamina recovered differently while aiming down sights (ADS). The author only recorded the stamina test. | Compare loaded and nearly empty builds. Measure raising the sights and sustaining aim separately. |
| [cztl’s November 2021 timing model](https://www.youtube.com/watch?v=AHec_nuRk6Y) estimated about 99 ms longer to aim per extra kilogram and 49 ms faster per ten ergonomics points. These historical estimates carry no guarantee for current patches. | A heavier part can cancel its own handling bonus. Show the resulting time in milliseconds if aim speed becomes variable. |
| [Patch 0.14 notes, December 2023](https://www.turtlebeach.com/blog/escape-from-tarkov-patch-0-14-0-0-full-patch-notes-and-more) prioritised taps and short bursts. [Patch 0.15 notes, August 2024](https://consolepcgaming.com/escape-from-tarkov-0-15-patch-notes/) tied reduced sway, recoil and stamina use to a deployed bipod on suitable cover. | Test the first follow-up shot. If testing extra stability, require a visible commitment such as staying behind cover. |
| A [2021 player guide](https://www.youtube.com/watch?v=cA50rF0crXs) describes binding hold breath to aiming. [Battlestate’s December 2026 update](https://store.steampowered.com/news/app/3932890/view/759583093144161401) fixed ADS sway varying with frame rate. | Automatic steadying can erase a timing choice. Test identical inputs at 30, 60 and 120 fps. Keep injury instability independent of cosmetic bob settings. |

## Building and rebuilding

The [2020 preset walkthrough](https://www.slythergames.com/2020/01/31/escape-from-tarkov-how-to-edit-presets/) shows the level-one workbench separating experiments, stash assembly and buying missing parts. A [2023 player question](https://www.reddit.com/r/EscapefromTarkov/comments/17xo4fh/item_compatibility_of_eg_scopes/) illustrates how easily an intermediate sight mount hides compatible choices. The March 2026 patch also fixed presets proposing purchases despite an owned build. Show the whole dependency when selecting Glass, including which compatible optic is owned and why the sight becomes bench-locked. Count already fitted parts before quoting replacements.

## Dead Current checks

Calculated on 28 December 2026 from the [Armoury solver](../../../docs/armoury/solver.js) and [native rules](../../../src/gear.hpp). These are predictions for playtests.

* **Compare equal noise.** A Vesper firing Ribbon with [Dusk and Hush](../../../docs/armoury/index.html#v1.40.51.0.0.17.0.0.0.0.0.0.0.108) or [standard and Veil](../../../docs/armoury/index.html#v1.40.51.0.0.83.0.0.0.0.0.0.0.0) has nearly identical [hearing ranges for human NPCs](../../../src/hearing.cpp) before obstruction, 6.612 and 6.600 m. The first gives 27 shots at 12.92 power every nine ticks. The second gives 18 shots at 14 power every eleven ticks and saves 0.68 kg. Repeat identical encounters with Dusk and Veil together at 3.828 m. Log reinforcements, shots spent and loot carried out.
* **Measure remaining rise.** Start healthy, standing, aimed and using factory ammunition. Apply [one impulse](../../../src/fire.cpp), then [settle](../../../src/game.hpp) once per 60 Hz tick until the next legal shot without mouse correction. Shrike retains 0.324° vertically at eight ticks, 0.266° with Post at eight and 0.402° with Rake at seven. Keel and Keel with Post both reach zero by tick 44. Test sight recovery during Keel’s cycle before pricing Post’s benefit there.
* **Check the aiming transition.** The [visual blend](../../../src/app.cpp) reaches 95% in roughly 158 ms. The simulation already grants 24% less new kick on ADS input. If experimenting with slower handling, check the first frame on which the simulated benefit applies alongside the first clear sight picture.

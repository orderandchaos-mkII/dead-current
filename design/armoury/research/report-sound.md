# What should a muzzle mod sound like?

*Study notes from 28 December 2026. Measurements and suggestions below refer to the build under study. See the [release settings and test results](../README.md) for the final values.*

**Keep the frame recognisable, let the muzzle shape the blast and let the room supply the echo.** The shooter should hear the action finish. Someone across the street should be able to hear a quiet shot without necessarily knowing which window it came from.

## What studios describe

| Evidence | Application to Dead Current |
|---|---|
| [Gearbox audio director Mark Petty](https://mcvuk.com/business-news/making-pandora-more-atmos-pheric-how-gearbox-software-deployed-spatial-audio-in-borderlands-3/) describes separate mechanical, barrel, muzzle and tail material for each weapon family. [Joshua Davidson’s GDC 2022 session](https://gdcvault.com/play/1027850/Audio-Summit-From-Weapons-to) covers extending that modular approach to new categories. | Keep one identifying action per frame. Let a part change a specific moment. Spend a magazine mod’s distinctive sound on seating or release. |
| [Mark Kilborn’s technical demonstration](https://blog.prosoundeffects.com/how-to-sound-design-first-person-shooter-gunshot-sound-effects-with-mark-kilborn) isolates body, attack, bass, mechanism and tail before rendering. [Infinity Ward’s audio team](https://www.asoundeffect.com/call-of-duty-modern-warfare-sound/) describes changing gun reflections with suppression, surroundings and weapon power. | Audition the dry attack and the room return independently. A suppressor should reduce how hard the room answers while preserving the pump or latch timing. |
| [Embark](https://arcraiders.com/news/soundscapes-blog) records the same discharge up close, at an intermediate point and hundreds of metres away. [Crytek](https://www.huntshowdown.com/news/dev-insight-audio-design-recap-what-s-new-in-update-24) reversed a close-range mix change to improve distance judgements and separately revised indoor tails. | Listen through the transition to the distant sound. Check whether a quiet nearby shot gets mistaken for a loud shot far away. |
| [Hunt 2.2, December 2024](https://steamcommunity.com/games/594650/announcements/detail/520825178851116984) made ordinary suppressed shots easier to locate up to roughly 100 m. The quieter load was meant to be hard to pinpoint around 50 m. A fast load still showed a flash. [Update 2.4](https://www.huntshowdown.com/releasenotes/en_US/update-24-patch-notes1750257879) halved the damage penalty on weaker ammo classes. | Measure detection, bearing and visible flash separately. Check the power cost on weak frames. These distances describe Crytek’s intent for that patch. |
| [Respawn’s October 2025 mix breakdown](https://www.ea.com/games/apex-legends/apex-legends/news/showdown-audio-update) separates local weapon level, voice priority and selective frequency ducking. | Test whether a nearby warning survives automatic fire. Lower the masking portion of the owner’s report first. |

## Mixer baseline on 28 December 2026

The [bank](../../../src/foley.cpp) sums [three dry stems](../../../src/pulses.cpp) before playback. [ShotColour](../../../src/report-audio.hpp) can shape the combined signal, add the coil and crossfade a motor on the direct path. Changing just the latch requires a separate layer or an edit before baking. The distant layer enters **after** the muzzle filter. By 62 m of path length its amplitude coefficient is 1 and the dry coefficient is 0.184, before path attenuation.

In the [original pulse event](../../../src/events.cpp), Hush and Veil share a suppression flag. Both get the same [flash multiplier](../../../src/pulse-fx.hpp) of 0.19. The standard coil gives remote gains of 0.38 and 0.22. The owner’s direct gains are their square roots, about 0.616 and 0.469. Surge and Choke lack a distinct muzzle cue.

**A useful boundary case.** The [network distance limit](../../../src/audio.hpp) is 143 m with either suppressor, 245 m with Dusk alone and 380 m otherwise. At 135 m along a clear level path the [mixer](../../../src/audio.cpp) multiplies 1.49 by report gain and the range fade, then divides by `1 + 0.13 × distance`. Hush gives 0.00317 and Veil 0.00183. Only Hush clears the 0.002 playback threshold. This calculation assumes a free voice. Human perception and [NPC investigation](../../../src/hearing.cpp) need separate tests.

## First comparison

1. Capture the muzzle identity at ignition. Give Hush a short rounded knock, Veil a softer vent, Surge a broader pressure hit and Choke a tighter attack. Carry a quieter version into the distant layer. Preserve the frame’s action, [room timing](../../../src/rooms.cpp) and one report per shell. Keep changes within the existing voice where possible.
2. Compare the same Vesper take with Dusk and Hush against standard and Veil. Gains of 0.2204 and 0.22 make a useful control. Test at 5, 35 and 90 m, then behind a shutter. Compare individual shots before cadence gives the answer away. Repeat once with flashes visible.
3. Extend the [motor tests](../../../tests/acoustics.cpp) and [distant shot fixture](../../../tests/street-contact.cpp) with a second shooter, a turn during travel and a Hollow warning. Log delivery, voice allocation, arrival time and listener answers separately. Retain a change only if people identify the frame and range at least as reliably and still hear the warning.

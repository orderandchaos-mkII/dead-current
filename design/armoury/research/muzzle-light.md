# Muzzle light on nearby surfaces

*Study notes from 28 December 2026. Measurements and suggestions below refer to the build under study. See the [release settings and test results](../README.md) for the final values.*

**A burst beside a doorway should pick out the near jamb, leave the back of the door dark and keep the sight clear.** Give the visible discharge, the light it casts and the cooling vapour separate controls.

## Starting point

Code reviewed on 28 December 2026, before tuning. These figures describe shader inputs. Pixel brightness and GPU cost still need measurement.

* [Gunfire](../../../src/device-fire.inc) anchors the effect to the posed barrel. It keeps three flashes on Eco and six elsewhere. The strongest distance-weighted source lights the world. The 78 ms fade samples at approximately 100%, 90%, 63%, 31% and 6% at 60 Hz from ignition. Aiming cuts local light to 51%. Reduced flashes multiply it by 0.28.
* In the [scene shader](../../../assets/scene.frag), on-axis distance weights are 0.90 at 1 m, 0.50 at 3 m and 0.17 at 6 m, reaching zero at 10.72 m. Light behind the muzzle retains 35% directional weight. An additive 0.092 term still reaches surfaces facing away. The emitter checks cover between eye and muzzle. A separate check is needed between muzzle and receiving surface.
* [Pulse events](../../../src/events.cpp) encode both Hush and Veil with the same flag. Both get 19% [flash energy](../../../src/pulse-fx.hpp). That multiplier also affects [trail brightness and impact colour](../../../src/impacts.cpp) and [vapour](../../../src/atmosphere/vapour.hpp).

## What to try

1. **Keep the light local.** [Guerrilla’s Killzone 2 presentation](https://www.guerrilla-games.com/media/News/Files/GDC09_Valient_Rendering_Technology_Of_Killzone_2_Extended_Presenter_Notes.pdf#page=4) describes a shadowed forward cone with point-light spill. [Frostbite’s lighting notes, equation 26](https://media.contentapi.ea.com/content/dam/eacom/frostbite/files/course-notes-moving-frostbite-to-pbr-v32.pdf#page=33) taper intensity smoothly to zero at a chosen radius. Give the forward pool and side spill different radii. Gate direct light by surface orientation and visibility. Let wet steel catch a narrow highlight and brick show diffuse colour.
2. **Check the light path.** For the selected source, gather nearby solid wall and moving gate bounds from the [world geometry](../../../src/game.hpp). Test the segment to each receiving point inside the radius, stopping just short of the surface to prevent self-shadowing. Include rain. Test windows, stairs and partially open doors where simple boxes can overblock. The existing [lamp shadow](../../../src/cast-shadows.cpp) projects downwards. A horizontal muzzle needs its own projection if using a depth map.
3. **Separate suppressor effects.** Try Hush with a short, dim jet and small wall reflection. Give Veil a faint tip and little spill. Encode the distinction on the shot so witnesses see the same part after a swap. Preserve trail and hit feedback independently. [Battlefield 2042 update 7.0](https://www.ea.com/games/battlefield/battlefield-2042/news/battlefield-2042-update-notes-7-0-0) fixed flash returning on suppressed shotguns with certain loads. Test every load, including both Toll barrels.
4. **Protect visibility.** [Quake II’s developers](https://bethesda.net/en-AU/news/enhancing-quake-ii) added visible flashes alongside dynamic lights for bright rooms. [Riot](https://playvalorant.com/en-gb/news/dev/the-craft-and-fantasy-of-valorant-weapon-skins/) preserves reticle readability. Keep a recognisable silhouette in daylight. Dim first-person glare independently of world illumination. Use elapsed shot time and let only exhaust linger. Epic documents [fog trails](https://dev.epicgames.com/documentation/unreal-engine/volumetric-fog-in-unreal-engine?lang=en-US) and [history rejection for flashes](https://dev.epicgames.com/documentation/en-us/unreal-engine/thin-geometry-detection-with-temporal-super-resolution).

## Acceptance checks

Extend [the muzzle tests](../../../tests/device.cpp) with paired captures at fixed pose, seed and exposure. Compare a visible wall and a blocked patch during ignition and at 100 ms. Include hip fire, sights, an observer, simultaneous shots and reduced flashes. Screen rapid bursts against a close pale wall in darkness for luminance and red flashing under [Xbox guideline 118](https://docs.xbox.com/build/game-principles/accessibility/xag-deep-dives/xag-118-photosensitivity).

Keep one world light initially. Skip work outside its radius. Compare an idle scene, one shot and six players firing simultaneously on Eco and High. Record median and 95th-percentile GPU time with [asynchronous timer queries](https://developer.mozilla.org/en-US/docs/Web/API/EXT_disjoint_timer_query) where supported, discard disjoint samples and report CPU time separately.

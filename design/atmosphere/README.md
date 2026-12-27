# Weather at boot height

[Watch the field test and drag the wake comparison](index.html) · [Full-speed MP4](dead-current-atmosphere.mp4) · [Build and measurement notes](../../tools/atmosphere/README.md)

**Direction for Dead Current.** Stand at the edge of the Highcross arcade. Rain rattles overhead. One dented red can starts rolling on the tarmac, falls quiet on a seam and starts again. A couple of receipts turn over. The gust reaches the junction and strips a line of paper off the kerb. A shot lights the vapour at the muzzle. The loose smoke carries on down the same street as the paper. When it goes quiet, you can hear the patrol again.

In Blackpine, use a different rhythm. Thin blue-grey mist collects in drainage cuts. Keep a strip of black asphalt under the pines. A Hollow parts the mist, the outside edge curls up in the orange light, and the gap closes across its path. From a distance its shoulders still read as one black shape. Keep the graphic contrast of a hand-painted background. Spend the little bright accents on motion.

**In the game.** Wind, litter, the rolling can, dust, mist, distant fog, smoke and visor rain all run in the native and WebGL builds. The [review page](index.html) uses the same renderer and mixer. Its paths, gusts, crossing and shots are choreographed so both sides can show the same instant. The can uses a new dry recording made with Sound. The placement notes and injury concepts below are art direction. The implementation notes say which effects are live.

## Wind you notice with your ears first

**There is a first-person precedent.** The enhanced PC version of [Mirror’s Edge](https://techgage.com/news/mirrors_edge_physx_comparison_video_2k_ea_join_the_physx_club/) had windblown rubbish. The more interesting idea in [Sucker Punch’s account of Ghost of Tsushima](https://blog.playstation.com/2021/01/12/how-stunning-visual-effects-bring-ghost-of-tsushima-to-life/) is that a place determines what travels past you. They also explain how sampling the terrain ahead keeps a cloud of particles from tracing every bump. See their [local vortices](https://www.gamedeveloper.com/design/using-vorticles-to-simulate-wind-in-i-ghost-of-tsushima-i-) and [follow-up on Ghost of Yōtei](https://schedule.gdconf.com/session/the-visual-effects-of-ghost-of-yotei/921978) for the value of small variations in familiar motion.

Use the existing [storm sample](../../src/storm.cpp) as the common source. Give gusts a front, a direction and a tail. One patch of weeds bends, then the next, then loose material catches. Offset the response by mass. A hanging strip of tape flicks immediately. A soaked carton stays put. A can rolls and keeps moving after the wind falls off. As in [Crysis’s foliage animation](https://developer.nvidia.com/gpugems/gpugems3/part-iii-rendering/chapter-16-vegetation-procedural-animation-and-shading-crysis), separate broad movement from edge flutter. [God of War’s interaction talk](https://www.gdcvault.com/play/1026036/Interactive-Wind-and-Vegetation-in) is a good reference for adding a local disturbance on top of the prevailing wind.

| Place | Resting evidence | Release and sound |
|---|---|---|
| Highcross shuttered shops | Torn white till rolls caught under the shutters, wrappers in the gutter | Thin paper skips sideways. One hollow clink when a can catches a kerb. |
| Highcross crossing | Old pink wayfinding strips and tickets against the barrier | The first gust gets through the railings. A second lifts a ragged line across the lanes. |
| Blackpine loading bay | Strapping and folded dispatch labels in the lee of pallets | The loose end snaps. A dry label turns over and slides. The drum stays put. |
| Blackpine treeline | Russet leaves, needles, chips and bark in ditches | Leaves lift in little groups. Needles skim. Damp bark sticks. |
| Inside a workshop | Dust in a band of light, tape on a draughty door | A short eddy by the opening, then still air and rain on corrugated steel. |

**In a raid.** [Scatter](../../src/atmosphere/scatter.hpp) keeps 25 eight-metre tiles anchored to the map. Wind can lift a loose piece while heavier scraps stay behind it. A turn of the head leaves the layout intact. Sites cluster against obstacles and use the nearest trees, yard surface and industrial setting to choose their contents. There are up to 96 sites on Eco, 176 on Low and 384 on High and Ultra. Small groups can share a site. Strong gusts can pass through a dry street, too.

**When the gust dies.** Watch the first five seconds of [Field Weather](field-weather.mp4). A dry leaf banks as it falls, keeps turning past the edge of its original patch and skids on landing. A wet ticket descends faster. A wall deflects a scrap along its face. The distance from a patch only governs how easily the wind can pick a piece up again after it lands. The [wind test](../../tests/atmosphere.cpp) cuts the wind in flight and checks carry, touchdown and friction at 10 and 60 frames per second.

[Torn print](torn-print.mp4) uses irregular folded geometry, chipped ink and paper fibres. Each fragment keeps a stable crop of local print artwork as it flips. A larger fragment is roughly 14–21 cm long. [Compare standing height with the same spot near the ground](paper-scale.jpg). Scraps write opaque depth and material IDs so the scene can ink them. [Leaf beds, dry yard dust and different fog levels](field-weather.mp4) change with the surroundings.

One nearby tin can rolls, rebounds and hops on its dented rim. The local mixer varies its pitch and gain with speed and plays short contacts separately. [RoboCo’s contact sound devlog](https://www.roboco.co/devblog/crashes-thuds-and-squeaks-oh-my/) is useful here. Occlusion uses the game’s acoustic paths. A resting can is silent and its sounds never alert AI or take a combat voice. Listen during the first five seconds of the [film](dead-current-atmosphere.mp4).

The current wind model checks nearby obstacles and shelter. [Remedy’s account of Northlight](https://www.remedygames.com/article/how-northlight-makes-alan-wake-2-shine) describes a possible next step, a continuous wind field around enclosures. That would be worth investigating if abrupt wind changes around larger obstacles become conspicuous.

## Interactive ground fog

A solid place to start is [Stam’s Stable Fluids](https://www.dgp.toronto.edu/public_user/stam/reality/Research/pdf/ns.pdf) for tracing a quantity backwards through a velocity field. The [Ubisoft Poisson filters paper](https://staticctf.ubisoft.com/J3yJr34U2pZ2Ieem48Dwy9uqj5PNUQTn/6c99QTT4AoxazNKyJ7TJGC/dbeb06e6d52684a6b45bef3ffe487e13/fast_eulerian_fluid_simulation_in_games_using_poisson_filters.pdf) is useful if we later need a pressure solve. [Fluid Fog](https://yggdrasil-917.github.io/posts/fluid-fog/fluid-fog/) is a practical example of turning a 2D simulation into something with depth. At the height of a first-person camera the hard problems are the horizon, stairs, glass, silhouettes and the underside of a bridge. A flat scrolling transparency fails from this angle.

**The local layer on High and Ultra**

1. Anchor a 32 m square to the world. Each of its 128 × 128 cells holds floor height, exposure, a signed change in density and upward displacement. Keep the overlap when the camera moves. Query the new strip only.
2. At 30 Hz a moving, grounded body presses a gap into the layer. Put some density back in a raised rim. The Hollow disturbs a wider area than a boot. Reject large discontinuities, upper floors and actors hidden behind solid cover. Carry the changes downwind. The raised edge settles faster than the hole refills.
3. Read the actual opaque depth and integrate five samples through the lower portion of the view ray. Let broad low patches and smaller wisps travel at the prevailing drift. Fade the field near its limits. Pick up a hint of the closest powered lamp. Exclude the first-person weapon. No extra shadow map or full-screen history.

[Mist under cover](doorways.mp4) uses wall openings separately from rain shelter. A canopy blocks incoming drops and leaves air moving across the ground. The [field](../../src/atmosphere/bank.hpp) traces the first few metres inside each actual opening at floor level. A crosswind curls mist around one jamb. A stronger wind into the room can carry it about 2.6 m. The advancing edge follows the opening of each gate. Closing a door cuts the supply and the remaining mist settles. Furniture and solid walls block the path.

The field has one ground height per cell. It cannot hold two independent interactive layers on stacked floors. The [interior footage](shelter.mp4) checks both a threshold and an upper floor. As [panels slide](sliding-gates.mp4), paint loss, rust and hatching now move with the steel. Shadows, wet lighting and the fog stay in the world.

**Sight in heavy fog.** The thin wake is visual. The [district profile](../../src/district-fog.hpp) controls distant visibility for every graphics tier and the AI. It ranges from no ground mist to dense banks, blending between weather fronts. Three samples along each sightline test indoor shelter, including upper floors. Only the exposed part of a view through a doorway picks up the extra extinction. At very close range the fog leaves recognition intact. In a heavy bank, distant patrols lose the player and one another sooner. A client can reconstruct a front from the route and time even when joining midway through a raid.

[Valve’s responsive smoke](https://www.youtube.com/watch?v=_y9MpNcAitQ) is a different gameplay case. Bullet tunnels through a shared smoke grenade would require a consistent volume and timing.

For future overhead fog and shafts, read [Wronski’s Assassin’s Creed IV work](https://bartwronski.com/publications/), [Hillaire’s Frostbite presentation](https://advances.realtimerendering.com/s2015/index.html) and [Naughty Dog’s Part II paper](https://history.siggraph.org/wp-content/uploads/2022/08/2020-Talks-Kovalovs_Volumetric-Effects-of-The-Last-of-Us-Part-Two.pdf). The last explains why transparent surfaces and particles need special compositing. The [2026 Glacier / Smolder talk abstract](https://advances.realtimerendering.com/s2026/index.html) points toward integrated volume lighting. Try a small camera-aligned 3D grid only if street lights have to illuminate a tall, moving cloud. If lower-resolution particles become necessary, test the thin obstruction and halo failures in [GPU Gems 3](https://developer.nvidia.cn/gpugems/gpugems3/part-iv-image-effects/chapter-23-high-speed-screen-particles) before committing to the extra targets.

## Rain that sounds different under a roof

[Crytek’s Thundershower breakdown](https://www.huntshowdown.com/news/behind-the-storm-technical-design-of-thundershower-in-hunt-showdown) is the best fit for an extraction game. Local material queries produce different rain sounds on foliage, timber, stone and metal. Their [audio design notes](https://www.huntshowdown.com/news/hunt-audio-readability-realism-and-consistency) explain why the listener still needs reliable information. In our [storm mixer](../../src/storm-audio.cpp), keep distant weather broad. Use only a few close sources for the gutter, rippling puddle and roof. Crossfade as the head passes the doorway. Preserve the onset of a footstep, a bolt or a grenade.

| Situation | Make the player notice | Test for |
|---|---|---|
| First drops | Individual ticks, lit streaks at the edge of a sign, a ripple in an existing puddle | A single grey filter turning everything glossy |
| Downpour | Slanted streaks in bright light, rain breaking on the ground, streaks carried past an open doorway | Drops spawning under roofs, rain bright against every backdrop |
| Cover | Fewer direct impacts immediately, harder sound above, narrow waterfall at a bad gutter | Everything switching off together on an invisible line |
| Storm breaks | Beads run down the visor, drops still fall from wires, the street stays dark and reflective in pockets | The dry texture returning at the same instant as the last raindrop |

[Garg and Nayar](https://cave.cs.columbia.edu/old/publications/pdfs/Garg_TOG06.pdf) describe the importance of illumination and view direction to a streak. [Tatarchuk’s rain presentation](https://advances.realtimerendering.com/s2006/Tatarchuk-Rain.pdf) links several scales of the effect. [Lagarde on ripples](https://seblagarde.wordpress.com/2013/01/03/water-drop-2b-dynamic-rain-and-its-effects/) and [wet surfaces](https://seblagarde.wordpress.com/2013/04/14/water-drop-3b-physically-based-wet-surfaces/) are the practical art checks. Separate absorption and darkening in porous concrete from a smooth layer of standing water. Keep chipped paint and exposed metal distinct. [Far Cry 6](https://www.ubisoft.com/en-us/company/how-we-make-games/technology/articles/simulating-tropical-weather-in-far-cry-6) and [Assassin’s Creed Shadows](https://www.ubisoft.com/en-gb/game/assassins-creed/news/3aw71nNlR7kZJzoCATuNtm/inside-anvil-the-technology-powering-assassins-creed-shadows) connect weather to surface response and recovery. [Battlefield 1](https://www.ea.com/en-au/games/battlefield/amp/news/battlefield-1-weather) is a useful FPS reference for a weather change that alters how a route plays.

### Shot list for the supplied comparison

The [chapter listing](https://www.youtube.com/watch?v=vOgNP6LDAPA) was verified. These are review questions for those cuts. No source video was available locally for a frame-by-frame analysis.

| Chapter | What to isolate in a second viewing |
|---|---|
| [The Last of Us Part II · 00:06](https://www.youtube.com/watch?v=vOgNP6LDAPA&t=6s) | Freeze at a roof edge and compare the ground, glass, character, light and sound on each side. |
| [Elden Ring · 03:05](https://www.youtube.com/watch?v=vOgNP6LDAPA&t=185s) | At what distance do visible streaks yield to the sky and terrain values? Can you still pick out the route? |
| [Horizon Forbidden West · 05:19](https://www.youtube.com/watch?v=vOgNP6LDAPA&t=319s) | Follow one gust through the canopy and foreground. Read [Schneider on Nubis](https://andrewschneider.artstation.com/projects/RnB8Dy) for the cloud side. |
| [Red Dead Redemption · 15:42](https://www.youtube.com/watch?v=vOgNP6LDAPA&t=942s) | Track the order of cloud, wind, wet ground and distant light. Compare [Rockstar’s RDR2 atmosphere talk](https://www.advances.realtimerendering.com/s2019/index.htm). |
| [Ghost of Tsushima · 20:40](https://www.youtube.com/watch?v=vOgNP6LDAPA&t=1240s) | Count how many foreground leaves actually cross the centre during one gust. Watch the gaps between events. |

For tension, revisit a street the player already knows as the weather closes in, as in [Left 4 Dead 2’s Hard Rain](https://www.thesixthaxis.com/2009/11/28/review-left-4-dead-2/). Take the empty depth between silhouettes from Silent Hill and use a familiar machine with an irregular tail for unease. [Akira Yamaoka](https://www.gamedeveloper.com/business/heaven-s-night-an-interview-with-akira-yamaoka), [Frictional’s Amnesia sound designer](https://frictionalgames.com/2010-09-making-of-amnesia-sound-designer-tapio-liukkonen/) and [Keiichiro Toyama on Siren](https://www.scifi-universe.com/actualites/1620/questions-reponses-avec-ke2chiro-toyama) are useful for the sound choices. Try the rain pulse of [Siren](https://psfantasy.com/files/siren/reviews/126/index.php?page=2) under one failing rubine signal in Highcross. Give the following room a long period of near silence.

## A faceplate the player can believe in

The distinction in [Metro: Last Light](https://www.pcgamer.com/metro-last-light-remains-a-brilliantly-bleak-horror-fps/) is physical. Dirt accumulates on something Artyom is wearing. In Metro Exodus, [wiping](https://twinfinite.net/guides/metro-exodus-wipe-your-mask-how/) and [repairing a mask](https://www.gamespew.com/2019/02/how-to-repair-the-gas-mask-in-metro-exodus/) solve different problems. Tarkov is a useful warning against treating every lens the same. Community sources report [cracked shields](https://www.reddit.com/r/EscapefromTarkov/comments/1ubptay/discussion_is_there_a_way_to_fix_the_cracked/) and [some eyewear reducing visible drops](https://tarkovmappro.com/wiki/eyewear/). I could not verify a universal Tarkov system that simultaneously simulates breath, frost, rain and cracks.

**In a raid.** Only an equipped visor takes [rain on the glass](visor.mp4). A bare face, cloth mask and cosmetic goggles keep a clear view. Head angle, wind and exposure govern arrival. We keep the sightline clear, pin most specks and let larger drops near the top edge gather water, release and leave a fine broken track. Bright streaks sample the scene beneath them. Watch [the earlier and current versions](visor-comparison.mp4) and compare the [reference frames](references.html).

**Drying is automatic.** The roof test cuts incoming rain immediately. The existing beads keep their positions, merge, run down or shrink at individual rates. There is no manual action or timed sweep. In the [two matched drying tests at triple speed](drying.mp4), the last bead clears about 20 seconds after the weather turns or the player steps under cover. Size, motion and the remaining water determine that time.

In [Highcross with the pistol](highcross-sidearm.mp4), the near end of each sleeve extends past the bottom of the view throughout recoil. [Before and after](sleeves.jpg) · [Browser aspect ratios](sleeve-aspects.png).

**Further lens studies**

[Kaneda et al.](https://home.hiroshima-u.ac.jp/kin/publications/CA93/wdroplet.html) and [the windshield metaball study](https://www.jstage.jst.go.jp/article/ieejeiss/129/12/129_12_2152/_article/-char/en) cover merging and rendering drops. The [in-game film](../../src/atmosphere/visor.hpp) stores height in one 800 × 450 channel. It updates at 60 Hz with space for 320 beads and 1,024 trace points. It stops uploading when dry.

Cold breath remains a proposal. Bloom a soft inner crescent on exhale after sprinting. Recover on the intake. Outdoor frost should grow slowly from the metal edge, persist beyond a breath and retreat under shelter. [Ishikawa et al.](https://history.siggraph.org/wp-content/uploads/2023/01/2013-Poster-107-Ishikawa_Visual-Simulation-of-Glazed-Frost.pdf) study glazed frost, a different physical process. Use their growth shapes as inspiration only. Reserve both effects for a credible cold condition.

Chips could persist on damaged shields. Keep treatment and shield damage separate. Frost, breath, mud and fractures are outside this pass.

## Three different messages when hit

| Event | Immediate response | What persists |
|---|---|---|
| Near miss or suppression | Directional crack, tiny peripheral contrast dip | Nothing red. Release quickly. |
| Round stopped by gear | Distinct hard sound and local glint. A shield hit may leave a chip on that shield. | Damage on the affected item. |
| Actual wound | One asymmetric dark rubine mark from the hit direction. Sharper sound and involuntary breath. | Colour on the existing limb diagram. A low pulse only for serious deterioration. |

The [Modern Warfare 2 manual, pp. 6–7](https://shared.fastly.steamstatic.com/store_item_assets/steam/apps/10180/manuals/CODMW2_Manual.pdf?t=1780962606) distinguishes blood from attack direction. [David Candland’s Halo HUD notes](https://www.cand.land/halohud) explain spatial damage indicators. Gears offers a [simpler Omen](https://www.gamerevolution.com/guides/629210-gears-5-patch-notes-title-update-4) and documents [audio warnings](https://www.gearsofwar.com/en-us/accessibility-audio-glossary/). The [Hell Let Loose suppression account](https://www.xboxtavern.com/hell-let-loose-the-first-6-hours-impressions/) is a useful upper bound on what can become disorienting. Borrow the urgency, keep the player able to read an exit and move, in the spirit of [DOOM’s combat design talk](https://www.gdcvault.com/play/1024940/Embracing-Push-Forward-Combat-in).

Keep the [limb display](../../src/raid-hud.cpp) free of health numerals and injury text. Decay the new-hit response independently of ongoing injury. Use the existing [post-process](../../assets/tape.frag) with one shared ceiling for blood, suppression and rain. A fresh hit takes priority over grime. Never turn the world completely red. Test multiple hits from opposite sides, a grazed arm during a sprint, a blocked head shot and a successful bandage under rain. These are design proposals. The experiment leaves the existing injury rules and HUD intact.

## Gun smoke during and after a shot

[The DOOM VFX team](https://80.lv/articles/the-secrets-of-vfx-production-for-doom) describes giving the bright, informative events priority over ambient mist. [Black Ops 4](https://blog.activision.com/call-of-duty/2019-05/Call-of-Duty-Black-Ops-4-New-Declassified-Intel-VFX) and [Insurgency: Sandstorm](https://www.unrealengine.com/spotlights/how-insurgency-sandstorm-raises-the-bar-for-realistic-first-person-shooters) put similar emphasis on combat readability. Compare [Erik Öhman’s Battlefield 6 weapon showcase](https://erikohman.artstation.com/projects/AZd9ly) with [this independent multi-emitter breakdown](https://realtimevfx.com/t/neal-krupa-sketch-13-wip/4973). For Dead Current the lasting impression should be a hot piece of machinery venting in damp air.

[Ground Branch’s v1034 notes](https://www.groundbranch.com/2024/03/build-update-047-ground-branch-v1034-is-now-live/) and [weapon settings](https://wiki.groundbranch.com/modding/sdk/weapon/weapon-blueprint-properties) suggest separating the muzzle and action. Look at [Hell Let Loose’s smoke update](https://pbsgameteam.com/hell-let-loose-january-update/), the [Kinetic VFX community mod](https://reforger.armaplatform.com/workshop/BE6FE9EF322FF6FB) and [Modern Warfare’s animation breakdown](https://blog.activision.com/uk/en/call-of-duty/2019-07/Modern-Warfare-Initial-Intel-Detailing-Advancements-in-Animation-and-Authenticity) for different scales of feedback. [Angelidis and Neyret](https://evasion.inrialpes.fr/Publications/2005/AN05/) and [Smoke Sheets](https://diglib.eg.org/items/76f577d4-2db0-4406-9628-859d291e3cc1) give useful ways to think about thin curling surfaces.

| Phase | What moves | In-game timing |
|---|---|---|
| Ignition | A bright flash and vent at the actual muzzle. | Once per fresh report, even with multiple projectiles. |
| Pressure and extraction | Two short, asymmetric puffs widen from the bore. A separate puff follows the spent casing. | 0.19–0.29 s at the muzzle and 0.22 s at the port. |
| Cooling | A hot barrel releases several uneven wisps. Each sheet has 27 points. | Heat halves in 0.64 s. Each wisp lasts 0.59–0.79 s. |

The [smoke](../../src/atmosphere/vapour.hpp) starts at the animated barrel. Each released point stays in the world as the weapon moves away. Wind carries the tail, while sheltered gas rises in place. A fresh shot breaks up the old strand. Looking down the sights reduces emission. The remote version attaches a short strand to a visible report within 18 m and lets it go. It never tracks a hidden shooter. [Watch the close-up](gun-smoke.mp4) · [Compare silhouettes](muzzle-comparison.mp4).

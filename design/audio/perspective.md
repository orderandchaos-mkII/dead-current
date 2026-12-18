# Gunfire at a distance

**Dead Current listening brief · 18 December 2026**

A burst outside Venn should tell a listener whether to hold the door, cross the street or keep searching the shelves. The shooter needs an immediate, satisfying response. The person down the street needs a bearing, a sense of distance and enough of the weapon’s character to recognise a repeat encounter. These listeners can hear different versions of the same event.

**First experiment.** Keep the current timing, loudness rules and geometry. Give a single frame a second, more distant performance of its report. Compare the two versions blind in open ground, then behind a shutter, then under sustained fire. Spend the extra voices on it only if distance judgments improve and player warnings remain intelligible.

## What the teams documented

The evidence below comes from studio articles, developer interviews and release notes. A recording setup establishes how material was gathered. Patch notes establish intended changes in a particular build. Neither establishes the exact playback algorithm or the result on a listener’s headphones. The proposed sounds and tests in the second half are original work for Dead Current. No reference audio is needed.

### ARC Raiders · what survives the journey

Embark describes capturing a single gun event from a microphone on the weapon, another at an intermediate position and a third hundreds of metres away. The team gathers several perspectives for explosions and projectile sounds too. This is particularly useful evidence for listening to how the *character* of a report changes over distance. Embark does not specify whether the game switches, blends or reconstructs those recordings at runtime. [Embark audio team, The Soundscapes of ARC Raiders, 3 September 2025](https://arcraiders.com/news/soundscapes-blog)

Audio director Bence Pajor describes recognisable real-world sounds as the foundation that makes the fiction understandable. Epic’s accompanying account connects spatial processing and acoustic simulation to estimating distance, identifying surroundings and noticing danger without looking at interface elements. [Epic interview with Embark](https://www.unrealengine.com/developer-interviews/embark-studios-build-the-award-winning-arc-raiders-with-unreal-engine)

That aim reaches beyond weapons. Embark changes the pattern of a machine’s sounds as it goes from idle to searching to fighting. Rain reacts to nearby metal, wind changes with elevation and the backpack changes with its load. Later the studio removed an indoor movement scuff while improving the audibility of distant movement and revisiting obstruction. Detail can be removed to make a more useful sound audible. [Embark’s soundscape article](https://arcraiders.com/news/soundscapes-blog) and [live update 1.42.0, Audio](https://arcraiders.com/news/live-update-1-42-0)

**Application.** Let a distant Keel keep its identifying low resonance after its little mechanical sounds disappear. Let the next Hollow warning interrupt the decay cleanly. Ask the listener which threat changed state while they were firing.

### Marathon · which fights attract a crowd

This is Bungie’s 2026 extraction game. In March the team extended the audible range of shots and explosions. In December it revised the distance and acoustic behaviour of weapon sounds with threat detection in mind. The December notes also describe reducing the reach of extraction alerts, room alarms and UESC takedowns, removing audible alarms from two locked-room tiers, and changing mix priorities for reliability. They give no distances, priority weights or filter designs. [Bungie, update 1.0.0.4, 11 March](https://www.bungie.net/7/en/News/Article/marathon_update_1_0_0_4) and [update 1.3.0, Audio, 8 December](https://www.bungie.net/7/en/News/article/marathon_update_1_3_0)

Audio director Chase Combs also describes exploring overlap between musical material and effects in response to the visual direction. This concerns the overall sound world. It does not establish that gunshots follow the score’s pitch or timing. [Bungie, Marathon OST is Streaming Now](https://www.bungie.net/7/en/News/Article/marathon_ost_streaming_now)

**Application.** Give sound design and encounter design separate questions. Can a player locate the shot? How many unrelated squads should learn of an extraction from its alarm alone? Does a nearby shot vanish only when many other sounds are playing? Changing master volume cannot resolve all three. A pitched discharge could share the district’s electrical character, provided it stays recognisable in silence and over music.

### Escape from Tarkov · preserving position in a crowded mix

Battlestate’s 0.13.1.0 notes identify a positioning problem under heavy simultaneous playback in the Oculus Spatializer of that build. The studio describes giving shots more apparent body while keeping their location clear and addressing abrupt changes between mono and stereo. It also retuned interior reverb heard through in-game active headsets and fixed some open doors muffling sound while closed doors let it through. These are historical fixes, with no guarantee about the current renderer. [Battlestate, 0.13.1.0 patch notes in the official channel](https://t.me/s/escapefromtarkovEN/4174)

Two later main-game client updates give useful, opposite failure cases. Other players could hear some weapon manipulations through thick walls without the expected filtering. Outdoors, an unobstructed source could sound muffled. The studio also adjusted differences in headset-dependent hearing range and reduced movement noise from the listener’s own kit. [Battlestate, client update on weapon operations](https://t.me/s/escapefromtarkovEN/4808) and [client update on outdoor sound and equipment](https://t.me/s/escapefromtarkovEN/5146)

**Application.** Put a narrow, well-positioned onset in front of a spacious decay. Test a reload and a shot through the same closed gate. A convincing muffled report can still be undermined by one perfectly clear magazine click. Repeat while a second weapon fires. Log whether a missing cue failed to arrive, lost its voice in the mixer or played under louder sounds. The cited notes concern Escape from Tarkov itself. Arena’s separate audio roadmap provides no evidence about this implementation.

### Two useful comparisons

**Hunt: Showdown 1896.** Crytek says it reversed a cinematic close-range gun mix in 2.4 to help people judge nearby hostile fire. It separately smoothed distance changes in the indoor portions of friendly and hostile handgun and rifle shots, replaced their indoor tails and adjusted a geography-dependent echo system used for gunfire and explosions. These are three independently testable changes. [Crytek, update 2.4 audio retrospective, 6 June 2025](https://www.huntshowdown.com/news/dev-insight-audio-design-recap-what-s-new-in-update-24)

Crytek distinguishes headphone directional processing from attenuation and obstruction. Its earlier design article also notes that field of view changes apparent distance. Test bearing and range separately, both blind and with the game camera. Record headphone processing settings so one tester’s second spatialiser does not confound the result. [Crytek on CrySpatial](https://www.huntshowdown.com/news/dev-insight-a-deep-dive-into-3d-audio-in-hunt) and [on readability and visual scale](https://www.huntshowdown.com/news/hunt-audio-readability-realism-and-consistency)

**THE FINALS.** Embark explicitly prioritises enemy footsteps over the listener’s and teammates’ footsteps, differentiates its body types and revisits obstruction and falloff for weapons, footsteps and destruction together. This is evidence about THE FINALS only. A useful Dead Current comparison is whether the loudest local activity prevents a player from hearing another person approach. [Embark, Prime Time, audio changes](https://www.reachthefinals.com/patchnotes/12-00)

## Dead Current’s starting point

These are observations from the source tree on 18 December. Check the current branch before tuning. No listening trial is claimed here.

| Stage | What the code already does | Consequence for the experiment |
|---|---|---|
| Emission | [Firing](../../src/fire.cpp) emits a pulse and separately calls AI hearing with a base of 44 for shotguns or 30 otherwise. [Kit](../../src/gear.hpp) supplies report gain of 1 normally, 0.38 for Hush and 0.22 for Veil. | An edit to that shared gain can change AI response too. Keep it fixed during the listening comparison. |
| Identity | [Event selection](../../src/events.cpp) chooses one deterministic take across listeners. The [foley library](../../src/foley.cpp) distinguishes eight player frames and the Watch, with attack, body and release material. | Keep the event, take, cadence and frame consistent across perspectives. Avoid an independent random roll for each route. |
| Propagation | [The mixer](../../src/audio.cpp) checks a 143 m horizontal cutoff for pulses before evaluating paths. Travel time uses path length divided by 343. Walls, moving gates, ridges and routes through openings affect the result. | The cutoff is an upper bound in this mixer. It says nothing about guaranteed audibility, network delivery or AI hearing. Trim leading travel silence from any new material. |
| Space | [The mixer](../../src/audio.cpp) picks one sample before iterating paths. [Room responses](../../src/rooms.cpp) provide early reflections and a listener-dependent tail. [Projectile passes and impacts](../../src/impact_mix.cpp) have their own locations. | A dry alternate report can reuse the existing paths. A baked street echo could put a second street inside Venn. A baked pass could imply danger where no projectile passed. |
| Load | [Voice allocation](../../src/audio.cpp) already protects attack warnings and prevents decorative sounds or reflections from displacing active gameplay voices. | Count rejected and displaced voices separately. Two simultaneous layers per path could erase the benefit of a better sample. |

## Proposed sound direction

Keep the owner’s control noises close and brief. Carry the identifying rhythm and a midrange component out into the world. Preserve the attack as the strongest bearing cue, then let the surroundings widen the decay. Use original synthesis or material owned by the project. These are creative starting points, with the Watch retained as a separate control.

| Frame | At the player’s hands | What should still read across a street |
|---|---|---|
| Lumen | Clean electrical snap and a small metal catch | A bright edge over a level, rounded pulse |
| Vesper | Fast ribbon chatter beneath short discharges | Clearly separated beats with a soft descending edge |
| Kite | Dry, light click and a quick pop | A compact, higher knock with very little sustain |
| Keel | Heavy contact followed by a slow, low bloom | One long falling resonance with a distinct front edge |
| Shrike | Taut spool tick and clipped hiss | A tight rasp whose brief gaps survive a burst |
| Morrow | A weighty slide return under the pulse | A lower, broader thump than Kite, still short |
| Breaker | Blunt pressure hit, then a separately timed pump | Broad impact and a readable pause between shots |
| Toll | Short, coarse bark with a wood-like knock | A compact low double resonance within a single onset |

Start with Keel in open country. Align its alternate rendering to the same attack sample. Match the direct level at a common reference point, keep the existing propagation loss and listen for a level bump or hollow cancellation through the transition. Prefer a precomputed blend in the dry bank if profiling shows a second live voice would displace warnings. Choose the perspective once per report from source distance. Let the route account for obstruction. This keeps a close shooter behind a wall from automatically inheriting the character of a distant shooter.

Next compare the same take with its owner detail muted in remote playback. Keep a deliberate remote reload cue where the game provides one. The room should colour the report only once. If firing out of a building sounds indistinguishable from firing in the street, test a short source-room response separately from the listener’s existing room tail.

## Listening and rollback plan

Use [the field mixer fixtures](../../tests/field-audio.cpp), [room tests](../../tests/acoustics.cpp) and [existing listening reels](../../art/audio/README.md) as the baseline. The distances below are proposed test positions for this build. None comes from a commercial reference.

1. **Range.** In a clear Silt sightline, shuffle the same shot at 8, 40, 90 and 135 m. Add a silent control beyond 143 m, for example 145 m. Record near/far ordering, bearing and mistaken frame identities. Keep playback gain fixed across the series. Normalising each clip independently would destroy a distance cue.
2. **Obstruction.** Match a nearby shot through a shutter to a quieter distant shot in the open. Test fully closed, partly open, fully open and reversing. Swap listener and source. Compare a Kestrel street with the Venn shop floor and verify which room geometry the engine actually recognises. Record whether the listener reports distance, a barrier or both.
3. **Masking.** Repeat under rain, an automatic burst, an extraction alarm and an approaching Hollow. Include the shooter, a teammate and a remote listener. Log event arrival, allocation, start time, peak voice count, warning recognition and lost cues. Check Hush and Veil without altering AI hearing.
4. **Translation.** Repeat blind and then with visuals, on ordinary stereo headphones, speakers and a mono fold-down. Compare native and browser playback from the same seed. Check front/back reversals independently of near/far mistakes.

Keep a change only if listeners order distances more accurately without losing nearby warnings, mistaking a reflection for another shooter or confusing close obstruction with open distance more often. If the version sounds larger but performs worse, revert that change alone. Save paired renders and the event log so the next comparison has a reproducible starting point.

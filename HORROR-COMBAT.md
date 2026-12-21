# Building a fight you can read

A raider with a full bag backs down a street. Rain is drowning out the footsteps. A thin second whistle cuts across the first. Two green points draw apart. If the raider keeps crossing, a barb goes through their ribs. If they stop, the two barbs can pass on either side. A second later the street belongs to someone with a gun.

That is the test for an encounter in Dead Current. The animal has a habit, the player can discover a response, and somebody else can exploit the time it costs. Walking in one direction should be a poor universal defence. Stealth, a quick change of pace and a good doorway should all be worth learning.

## Where to start

The most useful shelf for this project is Steve Rabin's [Game AI Pro](https://www.gameaipro.com/). Individual chapters cover decisions real teams made under production constraints. For a sequential grounding in steering, pathfinding and decision-making, use Ian Millington's [AI for Games, third edition](https://www.routledge.com/Artificial-Intelligence-for-Games/Millington/p/book/9780367670566).

I would read these in order, with a running build beside the text.

| Question to test | Reading | Exercise in the district |
|---|---|---|
| What evidence changed the animal's mind? | Martin Walsh on [perception in Splinter Cell Blacklist](https://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter28_Modeling_Perception_and_Awareness_in_Tom_Clancy%27s_Splinter_Cell_Blacklist.pdf) | Break sight behind a van. Double back silently. The hunter should go to its last evidence. |
| When should a decision change? | Mike Lewis on [utility considerations](https://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter13_Choosing_Effective_Utility-Based_Considerations.pdf) | Compare the value of chasing and spitting near the limit of range. Commit once the warning starts. |
| Where should it move? | Matthew Jack on [tactical position selection](https://www.gameaipro.com/GameAIPro/GameAIPro_Chapter26_Tactical_Position_Selection.pdf) and Eric Johnson on [natural spatial queries](https://www.gameaipro.com/GameAIProOnlineEdition2021/GameAIProOnlineEdition2021_Chapter05_Taming_Spatial_Queries_Tips_for_Natural_Position_Selection.pdf) | Try each side of a sightline. Reject solid ground obstructions and occupied destinations before scoring either side. |
| Does the pose promise the same attack on both machines? | [Reactive animation for networked shooters](https://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter10_A_Reactive_AI_Architecture_for_Networked_First-Person_Shooter_Games.pdf) | Join halfway through a wind-up. The enemy should already face the committed direction and show the correct phase. |
| What should the squad know? | Tobias Karlsson on [Days Gone](https://www.gameaipro.com/GameAIProOnlineEdition2021/GameAIProOnlineEdition2021_Chapter12_Squad_Coordination_in_Days_Gone.pdf) | Compare the guard covering an exit with the guard moving around the block. A delayed report can send help to a stale position. |
| Can the player infer the plan? | Jeff Orkin's [F.E.A.R. architecture](https://www.gamedevs.org/uploads/three-states-plan-ai-of-fear.pdf) and [combat dialogue](https://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter02_Combat_Dialogue_in_FEAR_The_Illusion_of_Communication.pdf) | Close the shutters and listen. A change from suspicion to a flank order should be audible. |
| When should a new threat arrive? | Michael Booth's [Left 4 Dead presentation, especially pp. 79–84](https://cdn.akamai.steamstatic.com/apps/valve/2009/ai_systems_of_l4d_mike_booth.pdf) and the [Space Marine 2 spawn director guide](https://spacemarine2-modding.prismray.io/guides/modder_reference/enemy_spawn_director/) | Mark the moments a player can reload, apply a dressing or slip away. Also mark where an arrival would appear in plain view. |

## The most useful monster studies

**Left 4 Dead and its sequel.** Valve describes the Smoker pulling a group apart and the Hunter making isolation costly. The sequel's designers built the Charger and Spitter around specific habits, including huddling in a corner. The important design unit is the habit. Our solo player must be able to escape without a teammate. The Undertide gets a narrow bite, a limited number of leaps and a gap after the throw. Bile makes waiting in one doorway costly. [Developer commentary](https://www.gamesradar.com/developers-commentary-left-4-dead/2/) and [Chet Faliszek on the special infected](https://www.gamesradar.com/why-ellis-is-valves-favorite-character/2/).

**Doom and Doom Eternal.** Marty Stratton describes movement, distinguishable demons and the player's choice of targets. Hugo Martin's Carcass example shows how an obstacle near the player can change which weapon feels safe. A two-enemy encounter should present a decision even if neither enemy has more health than usual. A Rasp asks for a side exit. A pool can take one side away. Both warnings need room in the mix. [Stratton interview](https://www.gamedeveloper.com/design/-make-me-think-make-me-move-new-i-doom-i-s-deceptively-simple-design) and [Martin interview](https://www.gamedeveloper.com/design/the-aggressive-resource-management-of-i-doom-eternal-i-).

**Hunt: Showdown.** Shooting an Immolator can make the situation much worse for the shooter or for another hunter. In an extraction game, noise and location are stakes in their own right. A Hart calling nearby Hollows can force a fight between factions, even if the original target escapes. [Crytek's account of the Immolator](https://www.huntshowdown.com/news/the-making-of-the-immolator-a-new-ai-class).

**Darktide.** The Poxburster has a last-second response window and the sniper gets a uniquely identifiable sound. At night the player should be able to make a decision before seeing the silhouette. Preserve one recognisable warning per attack and save the second sound for a change that matters. [Fatshark on enemy prototyping](https://forums.fatsharkgames.com/t/darktide-101-enemy-design-and-prototyping-dev-blog/98452) and [combat audio](https://forums.fatsharkgames.com/t/darktide-101-the-sound-of-darktide-dev-blog/100413).

**Deep Rock Galactic and Returnal.** A Tri-Jaw's fan can punish the habitual dodge used against a simpler flier. Housemarque describes how projectile colour and careful pattern testing kept dense attacks legible. Venin's fork has a gap, a shape and a sound. Its colour can reinforce those clues. [Community description of the Tri-Jaw](https://deeprockgalactic.wiki.gg/wiki/Mactera_Tri-Jaw) and [Housemarque on Hyperion](https://blog.playstation.com/2021/05/28/returnal-the-making-of-that-unforgettable-hyperion-fight/).

**Monster Hunter and Alien: Isolation.** Capcom's designers describe teaching a charge with a readable preparation. In an analysis of Alien, Tommy Thompson explains the distinction between the director and the creature's own senses. Apply both lessons to the Ox. Blood draws attention. The turn gives away the charge. Its weight carries it into a bad turn, leaving the chest exposed. An unobserved player can get away. [Capcom interview](https://www.vice.com/en/article/the-developers-of-monster-hunter-explain-what-its-like-to-build-monsters/) and [AI analysis](https://www.gamedeveloper.com/design/the-perfect-organism-the-ai-of-alien-isolation).

These are design studies. Dead Current uses a fixed-step host simulation with individual perception, short memories, conditions for specific actions and authored patrols. It does not run a global intensity director, a general-purpose planner or a model trained on the player's inputs.

## What is live

The server samples positions it has actually seen. Two sightings no more than four ticks apart give a velocity estimate, capped at walking speed. Losing a quarry, a sudden displacement and a different target invalidate the estimate. Wind-up fixes the point. The projectile can then hit a body, a shutter or the hillside, including when the shooter dies in flight. A flash before release can interrupt it. A smoke cloud after release hides the next move and leaves an existing shot in flight.

| Hollow | Start distance | Warning | Motion | What to read |
|---|---:|---:|---:|---|
| Rasp | 8 m | 0.45 s | 12.3 m/s | The teeth close and its weight shifts back. Break across the line after it plants. A miss carries it past the mark. |
| Venin | 24 m | 0.60 s | 26 m/s | One sac fires down the lane. Two sacs split a sustained crossing, leaving the centre open. A hit can poison. |
| Halo | 35 m | 0.82 s | 36 m/s | The crown charges toward the predicted crossing. Change direction after the charge starts. The impact drains stamina. |
| Canker | 24 m | 0.72 s | 19.5 m/s | The throat contracts before a lob. Leave the 2.7 m patch. A splash deals 28, then a burn can take 5 every 0.75 seconds until the pool expires at five seconds. |

Start distance is the maximum distance at which the creature will **begin** an attack. Perception, weather and obstacles still matter. The direct shots continue beyond a dodged target. A missed Rasp has a landing beat. Ranged animals can circle between shots, choosing a reachable side clear of another hunter. Nearby Hollows addressing the same victim separate their warning starts by 18 ticks. Their damage windows can still overlap.

The [nine visitors](THROUGHBORN.md) have individual rules. The Operator closes before gazing at a retreating face. The Listener casts once per fresh sound, then investigates. The Bell pursues until the advancing ring has a chance to reach a retreating target. The Hart, Moth and Collector can cut across a steady stride. The Hart needs physical contact with its skull or rack before the shove begins. The Moth climbs on sight and switches patrols if you draw it to another lit streetlamp. The Ox is committed straight ahead. The Porter jumps through a retreat. The Negative exposes a floor mark which is fixed before the shutter. Undertide leads the jump and keeps the same short bite. The Choir retains its waves, grabs, rush and exhaustion.

## Repeatable checks

Run `cmake --build build --target pressure-tests` then `build/pressure-tests`. The [test](tests/pressure.cpp) deploys with the standard kit on each production map. It places one opponent in a clear street, holds movement buttons, and records simulation ticks. After the opening placement the player moves through the normal movement code. The extra tests cover crossing a fork, staggered threats, pool overlap, changing quarry and a committed Undertide bite.

In the initial comparison, the same walking retreat at 5.5 m and 88% of the previous engagement ranges (16.72 m, 25.52 m and 18.48 m) avoided **12 of 12** opening ranged attacks across the two maps. After tuning it avoided **0 of 12**. Starting a sideways sprint 12 ticks after the warning avoided **12 of 12**. The two street tests use the same seed and fixed geometry. They measure the ability to punish a known input, not human difficulty or deaths per raid.

For human playtests, record the earliest audible cue, the moment the player understood it, their chosen escape, the first damaging frame and whether the next attack allowed recovery. Separate a warning buried in the rain from a dodge that missed by ten centimetres. Adjust the mix or silhouette before extending a deadline. Check the same fight from a neighbouring room and from a low frame rate client.

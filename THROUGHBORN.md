# Throughborn · Encounter notes

**Spoilers for all three districts.** The [field guide](captures/horror-guide.png) and [stories](LORE.md#the-things-that-came-through) are the player versions. This page records what the host actually tests.

![Nine Throughborn photographed in game on Ultra](captures/Throughborn.png)

The photographs read across each row. Night Operator, Listener, Relay Hart. Lost Property Man, Night Bell, Transformer Moth. Toll Collector, the Negative, Kiln Ox.

[Hollow attacks, opportunities to dodge and encounter tests](HORROR-COMBAT.md#what-is-live)

## Who comes out tonight

The three districts have a western, central and eastern territory with four [home positions](src/visitors.cpp) each. The first draw can bring the Listener, Hart, porter or ticket collector. The second can bring the bell, moth, flower or ox. The third picks a different species. A blocked home gets another placement attempt. Each candidate has to clear the footprint of the creature, the raider entries and other occupants.

The Night Operator has a separate slot. **Listen all the way through** a test tone, test transmission, static, future, extension, dead line, height or crossed line recording. Hanging up early skips the Operator. A call reserved for the Choir cannot also trigger him. The Operator needs a navigable route of at most 18 m to the caller. Placement rejects exposed positions in sight of a nearby player. Crowding the caller can prevent an arrival. He gets one appearance, including if someone kills him.

The watch and rival raiders can disturb the creatures and take the same hits. A target can drag a fight towards a crossing, then duck out of the way. The first time a creature takes an interest, the other players should hear what drew it there.

## Fighting a visitor

The clock runs at 60 ticks a second. In the table, range is the maximum distance for **committing** a standard attack. The three times are preparation, active animation and recovery in ticks, after any initial challenge. Damage is before protection and condition effects. See the [timing data](src/visitors.hpp), [host decisions](src/visitors.cpp) and [hit volumes](src/visitor-hit.inc).

| Creature | What attracts it | Range · timing | What can hit you | A way out |
| --- | --- | --- | --- | --- |
| Night Operator | Completing a qualifying call, facing the screen or getting close | 12 m · 48 / 19 / 73 | Meeting his gaze on the locked bearing deals 41 and pulls you up to 2.5 m. A missed picture leaves the cord, a later 24 to a leg. | Turn aside and leave the line. A high step over the cable only helps after the picture misses. |
| The Listener | Speech, a loud report or a second audible noise from the same person 6–112 ticks later | 14 m · 43 / 22 / 75 | A widening pressure front travels 15 m and deals 38. One faint footstep can start a search. | Move across the horn after it sets or lead it to a decoy. Darkness alone affords no protection. |
| Relay Hart | Running, standing too close or a sharp report | 11.8 m · 34 / 35 / 63 | The first call sends idle Hollows within 32 m to investigate. When the skull or antlers connect with a raider, the leap deals 57. A shove of up to 1.75 m follows the impact. | Break sideways as the skull drops. The wires and electrical trails are harmless. |
| Lost Property Man | Rummaging within 14 m in the same room or with a clear path | 6.3 m · 36 / 63 or 124 / 79 | At close range he swings his left and right arms across you for 32 and 38. Both versions end in a leaping two-fist slam. The centre deals 62. | Get low under the arms and move sideways as he leaves the ground. Clear the expanding ring beyond the point of impact or get behind a wall. |
| Night Bell | Footsteps on timber or moving upright nearby | 12.4 m · 51 / 80 / 93 | Two fronts travel 13 m. Each can strike once for 26. The second checks the other leg. | Put a solid wall between you and it or clear each front by at least 31 cm. Aim up underneath the bronze. |
| Transformer Moth | Sight, a torch in the dark or a flare | 13.3 m · 32 / 39 / 68 | It patrols around one streetlight, climbing when it spots prey. The dive cuts power within 12 m. Contact deals 47. | Lead it under another working streetlight. Dodge a dive that's already in progress. |
| Toll Collector | Running or gunfire | 8.6 m · 31 / 27 / 62 | Two blows of 27. The second has its own contact window. | If you have yet to shoot or injure him, stop as he presents the ticket. Let him finish looking you over. |
| The Negative | A light source, including a decoy flare | 18 m · 50 / 15 / 88 | The shutter fixes a circle of radius 1.42 m on the floor. The exposure deals 56. Close up, two razor arms cross in one cut. | Move out of the mark. Smoke can break the exposure. Fire into the open lens before the shutter falls. |
| Kiln Ox | A bleeding target, a loud report or sprinting close to it | 13.5 m · 45 / 42 / 110 | A dry charge can deal 67. A forward vent reaches 5.1 m for another 29 on recovery tick 23. | Draw it through a puddle. Cooling cuts the charge to 36, cancels the vent and adds 63 ticks of recovery. Turn on the exposed furnace. |

Within 2.76 m the Operator, Listener, Hart, ticket collector and Negative can choose a short lunge instead. There are 21 ticks of warning, then 18 ticks of action. Contact requires the forward arc and less than 1.78 m of separation during the swing. It deals 42. The Hart lowers its rack for this attack. Both its attacks also check the moving skull and antlers against the raider's actual pose, within 1.75 m. The short strike has no shove.

**Losing the Moth.** Draw it into the four-metre pool of a different powered streetlight, or pass under that light yourself with the Moth close behind and in sight. It breaks pursuit and flies to the lamp. You have five seconds to get away before it looks for prey again. Firing on it can interrupt the distraction. Its original lamp, shop signs, indoor lights and lamps inside a blackout cannot distract it. A flare can still draw it off course. [Flight and patrol rules](src/moth-hunt.inc)

Every visitor starts at 255 health. Most hits are reduced by the species multiplier. The Porter takes 0.15 times ordinary damage, increasing to 0.34 at his face during the attack. The Bell's face takes 1.16 times base damage against 0.51 on its shell. The Negative's lens takes 1.62 during preparation against 0.74 at rest. The ox's chest takes 1.43 from 10% to just under 71% of recovery against 0.37 normally. The shot solver samples the pose at the tick of the shot, including which opening was visible.

**Remains.** The Operator and Hart leave nerve whorls. The Listener and Bell leave split jaws. The Porter, ticket collector and Negative leave eyes. The Moth leaves a gall bladder, the ox sump mucus. There is an independent 8% chance of another whorl. The Porter also carries four real pieces of luggage. They are separate from the body trophy.

## The Kiln Ox

Listen for the front knuckles landing flat, then the much lighter clop of a split hoof. As the Ox turns towards a sound, the snout goes first. The loaded shoulder sinks and the hips swing round behind it. When one hand scrapes forward and the skull drops between the shoulders, the Ox has committed to its charge.

The forelimbs catch the landing. The ribs part under the jaw. On dry ground the three stacks belch soot and the furnace lights up the floor ahead of the blast. In water the shoulders sag, the fire goes black and a hiss replaces the blast. The chest is vulnerable from the front while the ribs are open. A shot through the haunches still strikes the armoured body.

The [joint solver](src/kiln-pose.inc) drives [skin and bone](src/kiln-model.inc), [shot volumes](src/visitor-hit.inc), [smoke and light](src/kiln-fx.inc) and the placement of [contact sounds](src/kiln-audio.inc). The network pose uses the ordinary stride and gaze fields. The spare pitch byte carries the blend between walk and run, then a finer clock on the charge and recovery. The same pose supplies the sockets when a fatal hit hands the body to the fall solver.

For a repeatable check, run `sh tools/capture.sh --tour --kiln` for the fixed camera angles or append `stills` for a selection of frames from the encounter. The film shows the walk, a dry charge, a charge through standing water and a turn into a finishing shot. The last take sets health to one immediately before a traced round hits the exposed furnace.

```sh
sh tools/capture.sh --tour --kiln film
blender -b --factory-startup -noaudio --python-exit-code 1 -P tools/reel/investigation.py -- --kiln
blender -b --factory-startup -noaudio --python-exit-code 1 -P tools/reel/verify.py -- captures/local/clips/kiln.mp4 480 --study
```

## When the floor opens

In each district five placed bags can wake the Porter. Each has a 1 in 40 roll the first time a raider, human or rival, searches it. The raid seed and location determine the roll. Reopening the bag does nothing. The carrier needs a clear patch behind the bag. An existing Porter, a previously handled bag, a reserved contract site or a crowded encounter slot can prevent the ambush. There can be at most one such ambush in a raid.

The bait joins the harness with its contents intact. The shell rises over 84 ticks. The rupture starts to contract on tick 61 and closes on tick 106. Rubble comes back in. Only a small depression remains in the floor. It takes its colour and shine from the surface beneath it. The [surface fitting code](src/breach.cpp) prepares five patches when the district loads and fits the Undertide’s ring on demand. The geometry stops at walls, steps and moving doors. The effect leaves the walking surface unchanged.

Within 3.13 m, the Porter starts the long attack. He pivots into one sweep, reverses for the return, gathers on tick 61 and jumps on tick 69. At longer range he begins at the crouch. The two fists land on tick 102 of the full animation. A pressure wave covers 3.17 m in 16 ticks. Both the wave and the arm contacts check solid cover. Each can hit several raiders but can only strike each one once per pass.

After the collapse, aim at a piece of luggage and press **F**. The search starts on that particular bag. The other three and the body are reachable from the tabs while you're close enough, even when the weight of the corpse has pinned a pouch underneath.

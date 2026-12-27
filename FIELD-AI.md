# A fight you can walk into

The player should be able to lead a Hollow through a checkpoint, hear the guards change plans, and slip away while both sides are busy. The same encounter should happen between patrols while the player is looting a building on the other bank. No ambush volumes or scheduled shootouts.

## Decisions to preserve

* Militia, Horrors and rival raiders can each be the first to notice a threat. Use the same sight, sound, recent damage and commitment rules when the opponent is a player or an NPC. Allies can work together. Each rival is an independent competitor, including against the other three raiders.
* Keep a dangerous target in sight when a weaker distraction appears. Give a nearby attacker, a fresh wound or a visible attack winding up a chance to pull attention away. Finish a telegraphed strike on its original line. Forget hidden movement.
* Treat a shot as evidence of a place. A listener might ignore it, look that way, take cover and watch, investigate quietly or rush. Close range multiplies the urgency even on opposite sides of a wall. A wall still muffles the report. An open door may be the apparent source. A burst should sound like one developing incident.
* Let people make different choices. A Warden is more likely to give orders. A partner may check the noise while the caller covers, watch the other way out or move to a better angle. An order needs a real recipient, a plausible way to hear it and a usable destination. Avoid sending a whole post after a rustle. New danger takes precedence over a stale order.
* Preserve the existing duck, hide, peek and return-fire movement. Coordinate the approach to a fight and leave room for individuals to change their minds.
* Give a surprised player a small margin to react. Treat that as a separate question from whom the enemy notices. Preserve the cost of being exposed, poor positioning and untreated wounds.

## District traffic

The [district plans](src/district-activity.hpp) connect the fixed guard posts with three-stop circuits. Each squad picks a starting leg and direction, with more weight on the loading court receiving a shipment. Hollows range out from nearby cover. Rival raiders weigh the same delivery against the risk of getting there with their current haul.

| District | Extra circuits | Militia on the first shift | Common Hollows | Supply zones |
| --- | ---: | ---: | ---: | ---: |
| Highcross | 20 | 55–61 | 25 | 16 |
| Blackpine Works | 20 | 55–61 | 25 | 17 |

Players and seven independent raiders share 24 starts. Each draw shuffles the same candidates, rejects taken or visible positions and keeps opening competitors at least 105 m apart. A player joining later needs 40 m of separation. There are 13 occupied nests, two spare nests and twelve roaming Hollows. The three resident visitors draw separate territories.

Each district has 20 fixed posts and 20 circuits. The fixed roster has 32 guards. The circuit roster varies between 23 and 29. A shipment or a busy inspection can pull a large squad into one location. Some rolls leave a single guard elsewhere. The atlas shows a range at each post because raid totals constrain the local draws.

**First watch** begins at eight seconds. The two rosters shuffle their posts separately and stagger starts over seven seconds. Members of a squad follow at three-tick intervals. A queued guard has no body, voice, sight or collision. Each 60 Hz tick allows one attempt per roster.

On the arrival tick, [the placement check](src/relief.cpp) tests the assigned position against every living player, current doors, occupancy and dropped kits. It requires 26 m of separation through the opening window and 40 m after it. Nine rays sample the feet, torso and head across the silhouette. A player looking away still blocks an exposed arrival.

When a player rushes a post, the game checks patrol legs, nearby public doorways and 40 points in surrounding lanes. The guard needs an actual walk back to the post, at most 55 m. The search tests up to four indirect paths per attempt. If players cover all usable arrivals, the guard waits two seconds and tries again. The published [opening measurements](design/maps/RAID-FLOW.md#first-contact) include the wait.

A late patrol looks for an undermanned route that has been quiet long enough to loot. Keep an eye on [replacement timing](src/relief.cpp) when moving a nest or changing the size of a patrol.

Run the `district-activity`, `garrison`, `field-stock`, `street-contact`, `horror-clearance` and `traversal` tests after adjusting a district. The network format uses four actor mask words for the full districts. Update host and clients together.

## Field rules

A gunshot starts with 30 m of search range for most weapons or 44 m for a shotgun. Multiply by the weapon's report and by 1.13 for a Horror. Test the direct path and paths through openings against their actual lengths and losses. Use the strongest audible route. A listener around a corner may turn towards the door. The sound carries farther in the player's mix than it does as a cue to investigate.

Inside 10 m, a second multiplier raises the chance of a response. It reaches 2.16 at 2 m. A burst keeps its first decision for about a second unless a much more urgent report arrives. A guard already exchanging fire can stay with that fight. The [hearing code](src/hearing.cpp) stores an apparent position, without following the shooter through walls.

A guard under pressure from a Horror can stand, run alone, take a partner or split. The [squad code](src/squad.cpp) looks for routes ending out of sight of the last known threat. A guard may need to look back or change course. Spoken warnings, requests for cover and arrival calls each have [separate conditions](VOICES.md).

When militia and Horrors kill one another, schedule a replacement 60–120 seconds after the death. Keep the loot where it fell. Choose a concealed entry away from every living player. If no entry is safe, try again in another 2–4 seconds. Player and rival kills do not earn these replacements.

### A narrow chance to react

After eight seconds without incoming fire, an NPC shooting at a surprised player beyond 6 m gets 48% of normal aim probability on the first round and 82% on the second. These are live rounds. All shooters share those two attempts. Firing back or closing within 6 m ends the adjustment. A player who fired within about two seconds starts at full enemy accuracy.

Once per deployment, a distant NPC shot that would just empty the chest can leave three points there. The chest must have at least six points before the hit. Damage after armour must be at most 32 and within three points of lethal. Bleeding, follow-up hits, headshots, melee and PvP still use the normal rules.

## Reference shelf

| Reference | What to take into the district |
| --- | --- |
| [Valve’s Half-Life enemy selection](https://github.com/ValveSoftware/halflife/blob/master/dlls/monsters.cpp#L2243-L2297) | Compare living, visible enemies by their relationship and distance. An NPC can have a more urgent problem than the player. |
| [Damian Isla, Halo 2, GDC 2005](https://www.gamedeveloper.com/programming/gdc-2005-proceeding-handling-complexity-in-the-i-halo-2-i-ai) | Keep a small hierarchy of interruptible behaviours. Give different kinds of characters different priorities within it. |
| [Jeff Orkin, Three States and a Plan, GDC 2006](https://www.gamedevs.org/uploads/three-states-plan-ai-of-fear.pdf) | F.E.A.R. separates a group’s intent from an individual’s plan. Let players hear what teammates are trying to accomplish. |
| [Killzone, dynamic combat tactics](https://cse.unl.edu/~choueiry/Documents/straatman_remco_killzone_ai.pdf) | Score positions against a threat. Test whether the position is reachable, gives a firing angle and changes the approach. |
| [David Graham, An Introduction to Utility Theory](https://www.gameaipro.com/GameAIPro/GameAIPro_Chapter09_An_Introduction_to_Utility_Theory.pdf) and [Building Utility Decisions into Your Existing Behavior Tree](https://www.gameaipro.com/GameAIPro/GameAIPro_Chapter10_Building_Utility_Decisions_into_Your_Existing_Behavior_Tree.pdf) | Keep hard constraints such as visibility and a committed attack. Weigh the remaining choices and give a current decision some inertia. |
| [Tobias Karlsson, Squad Coordination in Days Gone](https://www.gameaipro.com/GameAIProOnlineEdition2021/GameAIProOnlineEdition2021_Chapter12_Squad_Coordination_in_Days_Gone.pdf) | A fight can start anywhere. Pick available people and useful positions from local conditions. |
| [Learning to Move Like Professional Counter-Strike Players](https://arxiv.org/abs/2408.13934) and [Human-like Bots for Tactical Shooters Using Compute-Efficient Sensors](https://arxiv.org/abs/2501.00078) | Recent work looks at how coordinated movement reads to observers and how little sensing can support it. Look at route choice and spacing as well as kills. |
| [Real-Time Probabilistic Enemy Decision Making in Survival Games](https://ieeexplore.ieee.org/document/11519749) and [Text2BT, IEEE CoG 2026](https://ieeexplore.ieee.org/document/11778759) | Measure decision latency, switching and cost. Test the behaviour in the actual game world because a plausible decision tree can still give impossible instructions. |
| [BioShock developers on combat leniency](https://www.gamedeveloper.com/design/tricks-of-the-trade-devs-reveal-how-their-games-fool-players) and [Game Informer’s GTA V hands-on report](https://gameinformer.com/games/grand_theft_auto_v/b/xbox360/archive/2013/05/02/running-and-gunning-in-grand-theft-auto-v.aspx) | BioShock’s designers described deliberate opening misses and a brief reprieve at low health. The GTA V report documents partial regeneration. It does not establish a guaranteed first miss in GTA. Borrow the idea of a short reaction window sparingly. |

## Historical measurements for the original three districts

The comparison used main at `4e5cc5a` and this build. Each ran the first 180 seconds with the player out of contact. The ten seeds per district alternated dusk and blackout. Run each seed once with all four rival raiders and once without. A two-way hit or kill means both factions scored at least one against the other in that raid. It need not be the same pair of individuals.

| Across all three districts | Two-way hits before | Two-way hits now | Kills on both sides before | Kills on both sides now |
| --- | ---: | ---: | ---: | ---: |
| Rivals present | 9/30 | 30/30 | 1/30 | 30/30 |
| Rivals absent | 0/30 | 30/30 | 0/30 | 30/30 |

With rivals present the median first militia–Horror hit came at 11.4 seconds. After three minutes an average of 27.4 militia and 8.9 Horrors were still alive. Rivals exchanged hits with militia in 25 raids and with Horrors in 20. Two rivals hit each other in one raid. They rarely share an approach.

Six additional 19-minute 58-second runs kept a non-participating player fed and tracked all three districts at both light levels. After minute two there were always at least 14 militia and four Horrors alive. There were 637 militia and 390 Horror replacements. At the end of the runs, the largest loot count was 664 against a limit of 1,412 in that run. Of 1,309 individual attempts to flee, 120 were part of a paired retreat. On 1,144 occasions a guard ended behind cover relative to the last known danger point. This check cannot tell whether a moving pursuer had found a new angle.

Run `ctest --test-dir build -R '^(battlefield|crossfire)

1. With the player well away from the fight, do both sides actually hurt one another? Run the same district seeds with and without the rival raiders. Count survivors as well as engagements.
2. Lead either side across the other’s line. Can the original quarry remain the priority? Can a more dangerous attacker pull focus? Does a lost target stay lost behind smoke?
3. Fire the same weapon as a player and a bot. Compare outdoors, inside, behind a closed door and beside an open one. Check the listener’s facing and destination after the shooter walks away silently.
4. Observe a Warden with and without a free teammate. Block a flank and close an exit during a manoeuvre. Listen for orders that correspond to what someone actually does.
5. Compare a surprise shot with a prolonged exchange. Check point-blank attacks, multiple shooters, cover and reappearing after a short peek.
 -V` for the repeatable decision and district cases. A Vesper fired 2.46 m away across a closed shutter produced the same decisions for a player and a rival on all 256 seeds. Guards investigated 116 times, rushed 80 times, took cover 39 times, watched 19 times and ignored two reports. A separate 80-seed close encounter yielded 45 holds, three solo escapes, 18 paired escapes and 14 splits. These counts describe the test conditions. The game uses pressure, sight, nearby allies and reachable cover to choose a response.

## Playtest questions

1. With the player well away from the fight, do both sides actually hurt one another? Run the same district seeds with and without the rival raiders. Count survivors as well as engagements.
2. Lead either side across the other’s line. Can the original quarry remain the priority? Can a more dangerous attacker pull focus? Does a lost target stay lost behind smoke?
3. Fire the same weapon as a player and a bot. Compare outdoors, inside, behind a closed door and beside an open one. Check the listener’s facing and destination after the shooter walks away silently.
4. Observe a Warden with and without a free teammate. Block a flank and close an exit during a manoeuvre. Listen for orders that correspond to what someone actually does.
5. Compare a surprise shot with a prolonged exchange. Check point-blank attacks, multiple shooters, cover and reappearing after a short peek.

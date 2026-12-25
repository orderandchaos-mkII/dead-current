# Crossing cover in Dead Current

Tap **Space** from rest to jump straight up. Hold **W** and tap **Space** on the approach to cross cover. Keep moving through the landing, or release W to stop. Add **Shift** for a faster, louder crossing. A low obstacle that the boots will naturally clear gets a normal jump. A **Vault** prompt means there is a checked landing beyond the barrier. **Climb** means both boots can land on top. Stand up and lower the sights for either assisted move.

Look for a waist-high section with an ochre top bar cut into a taller security fence. The nearest full-height panel is a useful comparison. Approach perpendicular to the rail, then try it diagonally. Walk back around, lure an enemy to the other side and try the same crossing with the landing occupied.

| District | Low bay | Centre in world metres (x, z) |
|---|---|---|
| Switchyard | Freight siding beside the tracks | −107.5, 155 |
| Breakwater | North service road by the van and switchgear | 21, −184 |
| Meridian Ward | Service yard behind Night Press | 99.5, −119 |

The ochre sections are 1.04 m high. The adjacent security fencing is 2.40 m. The system also reads existing walls, low rails, sandbags, crates and other solid props directly from the level. A colour or model name alone never grants a crossing.

## How a crossing is chosen

1. **Approach.** The fixed simulation runs at 60 Hz. Space uses the normal jump action and 20 stamina. A standing player moving forward can commit to a crossing. Load, injuries and actual speed matter. Forward reach to first body contact is 0.54 m plus 0.205 seconds of forward travel. A rising player who reaches a blocking face late gets one more opportunity within 0.23 m.
2. **Measure.** [The movement solver](src/traversal.cpp) samples every 5 cm across the obstacle with a 72 cm wide, 1.88 m high body. The healthy assisted limit is 1.58 m above the approach floor. A damaged arm limits purchase and a damaged leg limits lift. A ballistic jump wins if the boots clear both edges. Assistance below 55 cm needs no hand plant.
3. **Find support.** Typically a thin barrier up to about 97 cm deep can be vaulted at a walk, or 1.20 m at a run. Oblique approaches use the full distance along the crossing. The landing needs clear braking room beyond the far edge. A broad top has to support the centre and four boot samples. A thin fence cannot become a standing platform just because a second wall is close behind it.
4. **Commit.** The solver tests the rise, passage over the lip and descent before moving. It checks again on every step so a closing gate can interrupt a crossing. Banks, bridge edges and stairwells stay protected. Upper floors need continuous support on the same storey. Ordinary jumps and movement off a crate use gravity.
5. **Recover.** On a speed vault the left palm plants on the lip. Both boots swing past on the right, with the outside leg leading and the other heel trailing. A nearby post on the right can stop the vault. The weapon comes off line and the player keeps control of the view. Fire, reload, melee and repeat jumps are locked during the assisted move. Landing uses the existing surface sound and hearing model. Walking over cover is quieter than sprinting or jumping. Gear from a mid-crossing death rests on the surface below.

## A speed vault from both views

The [body pose](src/human-pose.hpp) banks the shoulders towards the supporting hand and the pelvis away from it. The lower shoulder reaches down on short rails. The knees rotate in the plane of the swing, keeping a fixed length from hip to knee and knee to ankle. The first-person camera sees the same legs and boots as a spectator. It follows one arc above the lip. The collision model measures both faces separately so the head stays clear of low ceilings.

On the ground, approach speed and distance available determine how soon the player can plant a hand. The horizontal speed matches on either side of each transition. An approach with the feet already against the wall has less room to carry speed. On the 1.04 m test wall with an 88 cm gap, a 6.1 m/s entry stays between 5.7 and 6.2 m/s through the crossing.

## AI choices

[Militia and rival raiders](src/navigation.cpp) compare the time taken to approach, cross and recover with the route around the obstacle. The comparison can skip several path corners. A quiet search needs a larger time saving than a pursuit or escape. A guard already using cover can keep it. A broad obstacle requires a checked route down the far side, and the AI rechecks its landing before takeoff. Nearby allies, opponents and their booked landings can block a move.

### Horror jumps

[The ground planner](src/leap.inc) looks for a low obstacle along the creature's facing. The last perceived position of the quarry tells it whether the crossing would help. It can keep running, use a shorter approach in a tight yard or take a step back before a run-up. The full body must fit throughout the approach, jump and exit. A blocked landing, high wall, low ceiling or unsafe run-up leaves the ground route available.

At launch the [jump calculation](src/leap.hpp) keeps the facing and speed at takeoff. With zero forward speed the creature rises and lands on the same spot. A creature that wants to cross a wall from rest first gets moving on the ground. In flight the height follows a parabola and horizontal travel is speed times elapsed time. A change of target cannot redirect the jump. This includes the Choir and Undertide, which measure their last real step separately from the visible gait.

The standing pose compresses before the push. The running pose carries a stride into a shorter load. Rails get an earlier tuck and longer hold of the trailing limbs. On landing the feet contact first, then the chest and heavier features settle. A crossing has no attack window. The Choir's grab and Undertide's attacking pounce keep their separate wind-ups and hit windows.

| Horror | Maximum obstacle height | Animation cue |
|---|---:|---|
| Rasp | 1.56 m | Drives off the rear legs and reaches with the front pair |
| Venin | 1.38 m | Folds one side first and rolls over the lip |
| Halo | 1.60 m | Hovers level and gathers the tripods beneath it |
| Canker | 1.12 m | Loads slowly, heaves forward and sinks into the landing |
| Night Operator | 1.25 m | Keeps the screen upright and pulls the receiver clear of the bars |
| The Listener | 1.47 m | Turns the hips sideways and leads with the ear |
| Relay Hart | 1.61 m | Lifts the rack, folds the hooves and pitches forward on descent |
| Lost Property Man | 1.10 m | Counterbalances the cases with a deep brace |
| Night Bell | 1.16 m | Tips the frame first, with the clapper swinging through after it |
| Transformer Moth | 1.62 m | Beats upward and banks over the posts |
| Toll Collector | 1.34 m | Coils the torso and snaps the shoulders forward |
| The Negative | 1.53 m | Reels in the lens and gathers the rear hocks under the body |
| Kiln Ox | 1.21 m | Braces the shoulders and absorbs the landing on the front pair |
| The Choir | 1.31 m | Folds the masks inward and lifts the shins under the coat |
| Undertide | 1.24 m | Raises the shell and recovers on the palms with the jaws closed |

The limits in [the animation profiles](src/leap.hpp) are vertical allowances. A wide body can still be denied by a post, roof, other actor or narrow landing. This is particularly visible with the Moth and Undertide. [Doorway and shutter clearances](INTERIORS.md#which-doors-work-as-cover) still apply. Horrors have to walk through those openings.

## Multiplayer

On a native client the jump starts on the next local simulation tick. [Movement prediction](src/net.hpp) records one takeoff with that tick. The host decides whether the move is legal. Replaying unacknowledged movement from a host update preserves the jump without launching twice or charging stamina twice. A refused jump clears on acknowledgement. Other players see the pose and the wall or fence timing transmitted by the host. Native clients and hosts must use matching builds.

## What informed the design

| Reference | Design lesson |
|---|---|
| [Escape from Tarkov 0.14 patch notes, reproduced by Turtle Beach](https://eu.turtlebeach.com/blog/escape-from-tarkov-patch-0-14-0-0-full-patch-notes-and-more) | Let the player distinguish getting over cover from getting onto it. Let pace change how audible the move is. |
| [PUBG animation lead Paweł Smolewski](https://www.greenmangaming.com/intel-feature/playerunknowns-battlegrounds/interview-pubg-animation-lead-pawel-smolewski/) | Measure the combined geometry of a barrier. This matters when angled fences and piled props use several pieces. |
| [Techland on Dying Light](https://blog.playstation.com/archive/2014/12/04/challenges-implementing-natural-movement-dying-light) | Evaluate the area within reach as the player moves. A local check keeps the controls useful in changed layouts. |
| [DICE on first-person movement in Mirror’s Edge](https://gdcvault.com/play/1012172/Creating-First-Person-Movement-for) | Give a first-person action a believable body. Use the same contact time for the glove and the other players' view of the runner. |
| [Guerrilla on Horizon Zero Dawn traversal](https://www.guerrilla-games.com/media/News/Files/GDC2017_VanGrinsven_PlayerTraversalMechanics.pdf#page=77) | Anchor limbs to the environment and solve the joints against the contact point. |
| [Infinity Ward on Modern Warfare II](https://www.callofduty.com/en/blog/2022/09/call-of-duty-modern-warfare-II-next-multiplayer-maps-modes-gunsmith.html) | Give the final position a clear tactical meaning. Dead Current supports crossing or standing on top. Ledge hanging and firing from a hang are outside this move set. |

### Movement references

- [American Parkour's speed vault](https://americanparkour.com/resources/speed-vault-tutorial/) describes the support hand and final takeoff foot on the same side. That informed the left plant, outside leg swing and first running step. [Techland's account of its first-person parkour](https://mcvuk.com/development-news/the-vaulting-dead-implementing-first-person-parkour-in-dying-light/) and [Epic's motion warping documentation](https://dev.epicgames.com/documentation/en-us/unreal-engine/motion-warping-in-unreal-engine) informed the checks for a reachable contact point.
- [Lasseter on anticipation and follow-through](https://philipclaude.github.io/csci461f25/papers/Lasseter_1987_Principles_of_traditional_animation.pdf#page=4) and [CAVE Academy's jump breakdown](https://caveacademy.com/wiki/post-production-shots/animation/animation-training/introduction-to-animation-course/how-to-animate-a-jump/) informed the visible preparation, last push and compression after landing.
- [Force-platform measurements of jumping cats](https://pubmed.ncbi.nlm.nih.gov/7241037/) distinguish preparation from propulsion. [A preliminary study of seven agility dogs](https://www.mdpi.com/2076-2615/10/12/2405) observed longer, faster, flatter jumps in the more skilled group. [A later study of 17 Border Collies](https://journals.plos.org/plosone/article?id=10.1371%2Fjournal.pone.0315907) measured slower horizontal motion and steeper takeoff for higher bars. These informed the ground approach and the distinct standing and running poses. The fictional creatures have their own timings.
- [Measurements of forelimb loading in jumping dogs](https://pubmed.ncbi.nlm.nih.gov/32098886/) show that the stiffer limb changes between launch and landing. The Hart, Ox and six-legged Hollows distribute the push, reach and catch across different limbs.

## Verification

Build the full districts and run the [traversal tests](tests/traversal.cpp). The optional [network stress test](tests/link.cpp) varies frame rate, latency, jitter and packet loss, with a 250 ms blackout in every run.

```sh
cmake -S . -B build/raids -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/raids --target traversal-tests district-watch link-tests -j 5
ctest --test-dir build/raids -R '^traversal$' --output-on-failure
build/raids/link-tests --movement
```

The tests use real approaches in all three districts and controlled obstacles. They cover natural jumps, short vaults, broad mantles, head clearance, injuries, closing gates, body hits, airborne deaths, landing sounds and independent AI routing.

All 15 horrors jump from rest, a walk and a run with changes to the perceived target. The tests measure horizontal displacement and vertical acceleration each tick. Each of the 15 horrors also crosses both barrier types at four heights. The tests check the rendered vertices against the obstacle at every step of those 120 moves. The network cases include joining in flight, delayed or refused jumps, a reliable death arriving first and a simultaneous crossing by all 64 actors seen from each of the six client slots.

The [atlas survey](tools/site/watch.cpp) follows live raids with a stationary player. It checks the occupied height of human crossings, sweeps airborne horror paths and retains grounded clearance checks for ordinary movement.

# Close contact

[First and third person](captures/Melee.webp) · [Headphone comparison](captures/audio/swings.m4a) · [Controls](README.md#controls)

Middle click or **Y** starts one swing. **J** puts away the current frame or brings it back. Left click also punches with empty hands. The numbered equipment keys can draw a holstered frame. Looking stays free throughout. There is no automatic step, snap to target, stamina refund on a miss or second strike from holding the button.

## Tuning

These numbers belong to the fictional game. Reach is the length of a probe from the current view to the first exposed surface. A body has width, so the distance between two actors' centres can be slightly larger. The host checks three consecutive ticks, once each at 60 Hz. A move starts on pose 1, so pose 9 is eight ticks after acceptance. The intervals below exclude transport, device and display latency.

| Held | Reach | First possible impact | Next input accepted | Pose hold on hit | Base loss | Stamina |
|---|---:|---:|---:|---:|---:|---:|
| Empty hands | 0.94 m | 133 ms | 467 ms | 33 ms | 13 | 9 |
| Kite | 1.07 m | 183 ms | 617 ms | 50 ms | 19 | 13 |
| Long frame | 1.23 m | 250 ms | 800 ms | 67 ms | 26 | 18 |

Each swing pays once up front. An exhausted runner has to recover. Sprinting and aiming drop, movement falls to 76% of the current pace and stamina regeneration pauses. Arm injuries reduce the result. Ordinary damage goes to the part actually reached, including existing equipment coverage and wear. There is no special projectile critical bonus. A debrief records actual loss, with subsequent bleeding accounted for separately. A grab interrupts the attack.

Every client moves before contacts are checked. A fan of nine short probes crosses the centre of the view on the host, including on a slow display. Solid cover, trees, terrain and the moving leaves of a door stop it. Each probe has a clearance check against the world. The first connection closes the attack. A hit catches the arm and kicks it back. A miss carries through. A visible human reaction bends the pose for a fraction of a second without moving the collision shape. A lethal hit uses the existing fall simulation.

Shared play starts the local wind-up while the request travels. The client cannot choose the victim, power, contact, cost or equipment. It waits for the host before showing the impact, playing contact audio or committing damage. The client backs off if no confirmation arrives. Melee tests current positions, without rewinding a moving gate. An actual high-latency play session is still worth testing.

## What to listen for

During the first six seconds of [the comparison](captures/audio/swings.m4a), each attack misses once and connects once. The second half moves the listener into Relay 09. Masonry, metal, timber, earth, water and a Throughborn contact alternate sides. The study plays staged events through the stereo mixer. The separate [gameplay capture](tests/melee-stills.hpp) steps the host, with staged targets, for each first-person miss and hit and each witness view.

The host emits an air cue 5, 6 or 8 ticks before first possible contact, then a second event only when something stops the swing. A miss has no thump. The attack class, organic target or world material selects the response. The existing armour response can overlap. The four variations per sound cycle independently of the raid random stream. The swing and contact are separate noises for nearby AI. Walls and doors filter the mix. The normal room returns add short reflections indoors.

## Why it works this way

- [Bungie's December 2021 sandbox notes](https://www.bungie.net/7/en/News/article/50880) document a reduction from 5.5 to 4.5 game metres for one class. [Halo Infinite's Season 2 notes](https://support.halowaypoint.com/hc/en-us/articles/5890104346644-Halo-Infinite-Season-2-Lone-Wolves-Patch-Notes) describe how snapping, steering and forward input interact with a lunge. Those distances and controls assume their games' locomotion. Here, a person who takes one clean step out of reach should see a miss. The initial lengths were set against our own actors, animation and doorways.
- [Playtank's survey of melee systems](https://playtank.io/2024/08/12/building-systemic-melee/) separates collision, animation cues and authored timing. We tie all three to a shared tick table. A skipped rendered frame cannot skip the contact check.
- [Lin and colleagues](https://arxiv.org/abs/2208.06155) identified hit stop, sound coherence and camera control as recurring factors in review data. The study supplies no universal pause duration. [Fatshark on hybrid combat](https://forums.fatsharkgames.com/t/dev-blog-hybrid-combat/49023) describes the multiplayer timing problem. Our brief hold affects the upper body alone. Neither player loses camera control.
- [Fatshark on sound](https://forums.fatsharkgames.com/t/darktide-101-the-sound-of-darktide-dev-blog/100413) explains how a response can convey material and outcome without burying the important cues. This is why the air comes from the actor and the impact comes from the contact, with no musical hit stinger.

## Verification

[The simulation fixture](tests/melee.cpp) checks near and far misses, contact at each extent, one connection per input, moving targets in both player orders, body coverage, gear changes, cancellation, material selection, 48 variations, hearing distance and the private wind-up. It also exercises moving doors in both districts. Tests pin expected outcomes. They cannot tell us how a new player estimates the distance.

```sh
cmake --build build --target melee-tests field-audio
./build/melee-tests
mkdir -p captures/local/audio
./build/field-audio captures/local/audio swings
sh tools/capture.sh --tour --melee all
sh tools/capture.sh --tour --melee film
blender -b --factory-startup --disable-autoexec -noaudio --python-exit-code 1 -P tools/reel/investigation.py -- --melee
```

A useful blind playtest is to approach the same doorway at three display sizes and call out “in” or “out” before the strike. Compare those predictions with actual contacts. Repeat while the other runner moves. If the reach feels dishonest, compare the wrist, view and network frames before changing the table in [melee.hpp](src/melee.hpp).

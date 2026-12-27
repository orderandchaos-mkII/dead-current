# Dead Current | Routes, sound and pursuit

> Historical playtest notes. See the [current three-district release and measurements](WORLD-BUILD.md) for the playable maps.

Design study, 16 December 2026. This is the rationale for our two districts. The map sources below describe other games. Their geometry, names, loot tables, images and character designs stay outside the game. These are route-reading guides, not telemetry. An often-recommended crossing is evidence of a choice a player can learn, not a measured probability of contact.

## What the maps teach

I checked the [location list](https://senseos.gg/guides/escape-from-tarkov/tarkov-maps/) against [Tarkov Help’s location index](https://tarkov.help/en) and used the individual guides below for the layout review. I grouped day, night, special rules and level-bracket variants with their underlying geography. Story locations have different entry rules. The design lessons do not depend on the current patch’s prices, quest unlocks or boss spawn rates.

| Map and evidence | Decision the player faces | Application in our world |
| --- | --- | --- |
| [Customs](https://lootmap.gg/escape-from-tarkov/guides/customs-map-guide/) | The river and fences impose separate crossing decisions. A profitable building can take you away from your exit. | Break the freight line at legible points. A short crossing beside a factory is a commitment. |
| [Factory](https://games.gg/escape-from-tarkov/guides/escape-from-tarkov-factory-map-every-extract-key-and-transit/) | In tight rooms a spare way out changes which fight you have to take. | Spare service exits and paired doors make a short interior run viable when the yard is busy. |
| [Woods](https://tarkov.help/en/article/woods-farming-guide) | A nearby salvage loop may beat a race to a stripped camp. Small caches offset a detour around the mill. | Give each approach a recognisable landmark and a reason to search off the path. |
| [Shoreline](https://tarkov.help/en/article/shoreline-farming-guide) | A dense central destination competes with dispersed, less consistent finds on the perimeter. | Keep valuable vaults, but let a patient scavenger come home with one excellent find. |
| [Interchange](https://lootmap.gg/escape-from-tarkov/guides/interchange-map-guide/) | The shopping floors, garage connectors and final outdoor approach solve different problems. | Draw the shell and the adjoining streets as separate spaces. The last turn into the light should feel exposed. |
| [Reserve](https://lootmap.gg/escape-from-tarkov/guides/reserve-map-d2-and-bunkers/) | The power control and the exit are separate destinations. You have to decide when to give up on that plan. | A noisy switch can earn a short exit. Two long routes remain viable even if another scavenger interferes. |
| [The Lab](https://tarkov.aquapado.com/guide/en/maps/the-lab/) | Limited extraction opportunities make timing matter in a compact facility. | Use light and sound to show whether an optional service is available. Do not spend either guaranteed exit. |
| [Lighthouse](https://leprestore.com/guides/eft/tarkov-lighthouse-map/) | The exposed approach to an industrial prize competes with smaller stops in the village. | Let the player hear danger from the boardwalk before they commit to the exposed crossing. |
| [Streets of Tarkov](https://www.goontrackertarkov.com/guides/streets-of-tarkov-map-guide) | Separate compounds and residential clusters reward knowing a small neighbourhood well. | Make the forecourt, phone shelter and cleared shopfronts useful landmarks with their own loot and sound. |
| [Ground Zero](https://lootmap.gg/escape-from-tarkov/guides/ground-zero-map-guide/) | A newcomer learns the right street entrance and how to retrace it. | Start with a conspicuous broadcast tower or chapel. Give useful clues in the contract text. |
| [The Labyrinth](https://tarkov.help/en/map/the-labyrinth/home) | Entry conditions change the first problem to solve. Doors and simple local controls constrain the route. | Let a physical clue explain a control. Keep puzzles optional so a failed guess never strands a player. |
| [Terminal](https://lootmap.gg/escape-from-tarkov/guides/terminal-map-guide/) | A single destination makes every extra door and detour matter on the return leg. | Use that tension only for the bonus route. The two normal extracts are independent of it. |
| [Icebreaker](https://tarkov.aquapado.com/guide/en/maps/icebreaker/) | A conspicuous action at a specific location calls a way out. | A signal that benefits you can also give away your presence. Let nearby players hear the change. |

## What the AI evidence actually says

Battlestate’s [technical update on detection and aiming](https://t.me/s/escapefromtarkovEN?before=5910) describes changes to occlusion, angles, first and repeat detection, time spent aiming, and head targeting after long sight breaks. The [0.16.1.3 patch discussion with published notes](https://www.reddit.com/r/EscapefromTarkov/comments/1j01ygt/feedback_patch_01613/) describes gradual recognition, weather, posture, vegetation and temporary accuracy loss after a hit. The [independent patch account](https://www.pcgamesn.com/escape-from-tarkov/patch-notes-enemy-aim) corroborates the direction of these changes. I found no published algorithm proving that a random instant headshot follows a fixed number of misses. The patch notes are historical and cannot establish the current live probabilities.

Embark’s [ARC Raiders 1.29 notes](https://arcraiders.com/news/patch-notes-1-29-0) explicitly distinguish partial foliage, deeper cover, smoke and sound through geometry. Its [encounter guide](https://arcraiders.com/news/firefly-comet-tips-and-tricks) uses conspicuously different attack patterns to demand different responses. Those are useful constraints for our own creatures. All values in the simulation are our tuning choices.

## Design tests

* **Read before committing.** Every standard exit must be reachable. A runner carrying 30 kg should be able to trade a longer journey for lower monster exposure. The reward for learning a side route should survive a poor loot roll.
* **Avoid perfect information.** Contract dialogue and fixed landmarks can reveal broad conditions. Exact patrol dots, outlines through opaque cover, cache pins, global puzzle arrows and a constant GPS trail undermine that knowledge.
* **Make an escape observable.** A door delays pursuit. A loud object can pull attention elsewhere. Cutting sight and leaving quietly should lead to a search at the last credible location. A patrol that could not have seen or heard the player should not silently follow them.
* **Separate attack warning from impact.** Each creature needs a legible silhouette, a spatial warning, an opportunity to move, and a different signature on contact. Healing and delaying a pursuer should consume scarce inventory space.
* **Keep the world shared.** The server owns the routes, heard events, hazards, health and contents. Clients can draw, animate and predict movement without deciding what survives a raid.

## Keeping the Watch on the map

A runner who makes for the first busy landmark should normally meet guards. Someone who inferred that a post was cleared should have a chance to cross it in peace. Replacing each fallen guard immediately would break that second promise.

The [community Scav reference](https://escapefromtarkov.fandom.com/wiki/Scavs) describes AI already present at the start and further arrivals in waves. [Battlestate changed the minimum entry delay for player Scavs](https://t.me/s/escapefromtarkovEN/3972) and [temporarily brought them in earlier on Woods](https://t.me/s/escapefromtarkovEN?before=6643). Those changes concern players joining late. I found no reliable public rule that a particular AI death guarantees a replacement, or a fixed timetable that applies to every location. The following rules belong to Dead Current.

* Each full district starts with 32 militia across 20 posts: one primary stronghold of 4–5 guards, one opposite-bank secondary stronghold of 3–4, twelve landmarks and compounds of 1–3, and four of six arterial/crossing patrols active at start (leaving two bridges quieter per raid). Four reserve militia arrive on staggered timers across the opening 7 minutes, and up to 10 late-raid reinforcement patrols (24 militia total) walk in from unobserved doors or edges across the full 20-minute raid until the final 90 seconds.
* Each full district hosts 12 Hollow slots (10 active at raid start across 3 infestations of 2–3 and 5 outer flank stalkers, plus 2 reserve) and 3 active Throughborn Visitors spread across the West, Center, and East bands. As Horrors are killed off, unseen waves replenish Hollows into vacant nests across the full raid (up to 12 late arrivals), and one late-raid Throughborn can stalk into a distant haunt if an earlier resident fell.
* Each new casualty restarts the 75–95 second quiet window for ordinary patrols returning to that post.
* A militia kill of a resident Horror or the reverse reserves the fallen actor’s slot for 60–120 seconds. This uses a separate timer, so a regular wave cannot bring them back early. A replacement enters only if screened from living players and there is room for eventual loot. Blocked entries retry every two to four seconds. The old body stays. Raider kills, escapes and one-off summons have their own rules. See [field behaviour and tests](FIELD-AI.md).
* One rival on each side takes a risk for guarded supplies while unhurt, unaware and empty-handed. The decision uses the locations of posts. The player and the moving patrols remain hidden until normal perception picks them up.
* Gunfire travels at 343 m/s in the mix. A full report fades out by 380 m, Dusk by 245 m and suppressed shots by 143 m. Doorways, rooms, terrain and rooftops colour the report. These ranges also control delivery of shot events online. NPCs hear the same direct and doorway paths over a shorter range. A standard shot reaches up to 30 m and a shotgun 44 m before weapon modifiers. Ordinary Hollows hear a further 13%. A close shot across a closed door can still prompt a rush, a cautious search or a guard watching from cover.
* Every relief patrol and late Horror arrival must find a hidden approach. Militia entries stay at least 40 m from every living player (45 m for Hollows, 55 m for late Visitors) and 25 m from other living actors, with full multi-ray sight checks across body width and height independent of facing. Arriving guards walk in on foot and inherit no knowledge of the attacker.
* Regular militia and Horror waves stop in the final 90 seconds. Individual crossfire timers can still mature until the raid ends.
* The four rival raiders have a separate rule. From 140–169 seconds onward, fewer than two survivors can trigger a new entrant. Up to four replacements can use slots vacated by deaths across a full-district raid. Escaping never creates a vacancy. The old bodies and their loot stay behind.

## Decisions under pressure

[Jeff Orkin's F.E.A.R. talk](https://www.gamedevs.org/uploads/three-states-plan-ai-of-fear.pdf) describes how a small set of actions can appear coordinated when an agent replans after failure. The [Half-Life squad code](https://github.com/ValveSoftware/halflife/blob/master/dlls/squadmonster.cpp) illustrates reserving a scarce role. [Killzone's position evaluation](https://www.guerrilla-games.com/media/News/Files/gdce05_killzone_ai.pdf) separates deciding what to do from choosing where it can work. We took three practical ideas from these sources.

1. **Give an order a short life.** A hit, lost sightline or inaccessible step can change it sooner. A sentry can break contact to survive. A call carries a last confirmed position. Following an unseen runner still takes fresh evidence.
2. **Check the next position.** [Contact selection](src/contact.cpp) samples nearby directions at decision time. A wall earns credit when it breaks the line to the threat and leaves a reachable place to look out. A guard can cross, fall back, take a brief look, hold or close. Allies taking the same space reduce its value. Only one nearby teammate should commit to a rush at a time.
3. **Separate recognising someone from landing a hit.** [Vision zones](https://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter04_Vision_Zones_and_Object_Identification_Certainty.pdf) and [measuring AI accuracy](https://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter33_Using_Your_Combat_AI_Accuracy_to_Balance_Difficulty.pdf) give different ways to test those stages. A long clear view can lead to contact, with a longer delay in poor conditions. A rival's extra accuracy against the Watch never applies to the player.

## Route planning

Both districts have one walkable surface at each ground coordinate. [Visibility graphs](https://www.redblobgames.com/pathfinding/visibility-graphs/) put useful turns near obstacle corners. [Theta*](https://cdn.aaai.org/AAAI/2007/AAAI07-187.pdf) shows why a route that can skip unnecessary intermediate turns looks better. [Detour's corridor repair](https://recastnav.com/classdtPathCorridor.html) illustrates how a route can survive small deviations. Multi-floor interiors would justify revisiting a full navigation mesh.

Our [planner](src/navigation.cpp) builds a sparse graph around corners, trunks and door approaches, then searches it with A*. It tests the whole segment swept by a moving body, including narrow diagonals and moving door leaves. Shortcuts have to respect danger zones along their length. A pursuer can make different choices from an idle patrol. Local steering handles brief interference. A change of access can force a fresh route. There is no per-frame graph rebuild.

### Route measurements

Each district used 8,192 repeatable requests with doors open. The sample mixes free points, door approaches, crossings and start-to-exit pairs. The test replays each route through movement collision and checks the final position. Times below are for route queries on the development Mac. Real raids introduce other actors, changing doors and sound decisions.

| Per district | Kestrel before | Kestrel now | Silt Marsh before | Silt Marsh now |
|---|---:|---:|---:|---:|
| Found no route | 22 | 0 | 12 | 0 |
| Reached within 9 cm | 1,380 | 8,192 | 1,266 | 8,192 |
| Mean bends | 9.51 | 4.25 | 10.55 | 4.15 |
| Total travel divided by straight-line distance | 1.29 | 1.04 | 1.28 | 1.03 |
| Median query, µs | 55 | 28 | 53 | 30 |
| 99th percentile, µs | 1,148 | 152 | 611 | 134 |

Kestrel prepares 2,519 nodes and 18,423 links in 9.6 ms, using 347 KiB. Silt Marsh prepares 2,800 nodes and 22,642 links in 8.6 ms, using 418 KiB. These are one-time costs. The old planner accepted endpoints up to 1.7 m away. Many old routes stopped close enough to count as arrivals under that rule.

## Pressure tests

Run `ctest --test-dir build -R 'street-contact|garrison|portals'` to check the full districts. The opening test drives a new raider along the navigation graph, checks contacts from their view, counts real militia–rival shots and renders a delayed shot after a turn. The historical figures below are from the earlier compact districts. The local cast has 1,200 takes. The public pilots have different durations and can change who hears a line. None of these percentages is a promised outcome for a live match.

**Opening view.** The [current contact sheet](captures/First-Steps.webp) covers eighteen starts. In the earlier trial, all twelve starts faced a walkable approach with at least 5 m of clearance from walls and trunks, 12 m clear straight ahead and 9 m across a fan of eleven rays. Across 4,802 idle deployments alternating dusk and blackout, one runner took damage at 13.57 seconds and none died within 15 seconds. The test grants no protection.

**Arrival on foot.** An unresisting runner walked to the nearest landmark after waiting at spawn. Of 256 starts per delay, 231 reached it immediately, 194 after a minute's wait and 181 after 150 seconds. Of those arrivals, 231, 185 and 169 respectively found guards. The other 162 runs ended in death before arrival. This measures whether a patrol was there, not a human player's chances of survival.

**Late in a raid.** With an observer outside the map, we replayed 192 seeds per district with relief off and on. At 465 seconds, a post counted as occupied if one of its guards was within 19 m of the station. The percentage of raids with all four posts occupied rose from 37.0% to 78.1% in Kestrel and from 56.8% to 78.6% in Silt Marsh. Only 191 of 384 raids dispatched reinforcements. No district was completely empty in that sample.

**Movement.** In 512 eight-second encounters with three guards, the fraction of visible contact time spent still fell from 62.6% to 21.5%. Stationary stretches lasting at least 1.5 seconds fell from 1,711 to two. After an injury at two seconds, 99.9% moved over 40 cm within 0.55 seconds, up from 33.2%. Check in play that the response reads as intent and a pause in cover remains possible.

**Recognition.** In 80 eight-second trials per setup at 20 m, both groups always fired and the median first response was 0.52 seconds. At 100 m, 28 ordinary guards responded, with a median of 2.23 seconds among responders. All 80 with a Prism responded, at a median of 1.40 seconds. Trials without a response count toward the denominator and are excluded from latency percentiles.

**Rival encounters.** Each row covers 512 encounters over the same set of locations for up to 25 seconds. We kept the advantage against small groups. The extra bodies at a large post still matter.

| Guards | Rival cleared post | Rival died | Rival escaped | Still unresolved |
|---|---:|---:|---:|---:|
| 1 | 433 (84.6%) | 11 | 2 | 66 |
| 2 | 292 (57.0%) | 82 | 25 | 113 |
| 3 | 142 (27.7%) | 189 | 40 | 141 |

### Repeat the measurements

Start with the [Release build](README.md#build-and-test). Omit the optional `assets/cast.dcv` argument with a public checkout. The pressure tool automatically looks in the build's assets directory.

```sh
cmake --build build --target navbench pressure garrison-tests arrivals-tests momentum-tests
cd build
./navbench 8192 6
./pressure
./pressure --spawns 2401
./pressure --patrol 512
./pressure --fights 512
./garrison-tests 128 192 --full assets/cast.dcv --no-reserve
./garrison-tests 128 192 --full assets/cast.dcv
./arrivals-tests 128 assets/cast.dcv
./momentum-tests 4096
```

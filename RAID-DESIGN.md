# Dead Current | Routes, sound and pursuit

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

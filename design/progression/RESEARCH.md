# What a raid should buy

Early balance study · 17 December 2026. See [trader jobs and unlocks](CONTRACTS.md) for the playable system.

The games below solve different parts of the problem. Their published rules inform the design. **Every drop percentage, skill limit, recipe, contract and completion estimate in the proposal is ours.** The sources do not establish how long it will take our players to finish a workshop.

## What improves when you aim in Tarkov?

**A hit while aiming down sights trains Aim Drills.** The community references describe quicker, quieter aiming at ordinary levels. At elite level they report a two-second window without the usual stamina shake and reduced tremor or fracture shake in that same window. They do not describe permanent, progressively disappearing sway on every ordinary level. [Aim Drills](https://escapefromtarkov.fandom.com/wiki/Aim_Drills) · [TarkovForge cross-check](https://tarkovforge.com/skills/aim-drills)

Strength also affects the drain from aiming. Moving with a heavy load trains strength, which influences carrying, movement and jumping. Endurance contributes to how long a player can hold their breath and how they recover. These are separate ways to improve a sight picture. [Strength](https://escapefromtarkov.fandom.com/wiki/Strength) · [Endurance](https://escapefromtarkov.fandom.com/wiki/Endurance)

Tarkov also distinguishes finding items quickly from dealing with multiple containers. Attention affects looting speed, while the elite Search benefit permits two simultaneous searches. Skill gains change with the amount of practice during the raid. [Attention](https://escapefromtarkov.fandom.com/wiki/Attention) · [Search](https://escapefromtarkov.fandom.com/wiki/Search) · [Skill gain](https://escapefromtarkov.fandom.com/wiki/Character_skills)

**Our decision.** Reward a hit, the distance actually covered under load, a successful jump across an obstacle and the first reveal of a physical loot item. Show the limits in the debrief. A runner can steady a weapon more quickly with practice. A broken arm still shakes, a heavy sack still makes noise and searching still exposes you. Dead Current already has a [search action](../../src/search.cpp) and a [distinct injury signal](../../src/game.hpp). Preserve both.

## Buying access

Battlestate's 1.1.0.0 notes removed the required sales volume for loyalty, revised reputation thresholds and brought certain ammunition offers forward. They also separated the build editor from the workbench and eased some early hideout requirements. Many older guides still describe the spending gate. [Battlestate's patch notes](https://steamcommunity.com/games/3932890/announcements/detail/686386819418294181) · [The patch in Steam's news archive](https://store.steampowered.com/news/posts/?enddate=1785796555&feed=steam_community_announcements)

Tarkov's ordinary trader tables go up to LL4 and mix a character threshold with reputation. Its barter system gives ordinary finds another use. [Trader tables](https://coe.gg/tarkov/traders/) · [Trading](https://escapefromtarkov.fandom.com/wiki/Trading)

**Our decision.** Five levels per trader. The next level is earned by doing named work. There is no spending quota, separate player-level gate or decay for taking a week off. Keep basic ammunition, a way to stop severe bleeding, food and an inexpensive pack available at the start. Making a poor player buy and resell merchandise would reward the wrong behaviour.

## Six systems worth borrowing from

| System | Observed behaviour | Decision for the floodplain |
| --- | --- | --- |
| Tarkov hideout | A station has material and facility prerequisites. Many crafts require generator power to start. A power cut can stretch a timer dramatically. The lavatory is an exception. Marked tools come back after a craft. [Hideout](https://escapefromtarkov.fandom.com/wiki/Hideout) · [Crafts](https://escapefromtarkov.fandom.com/wiki/Crafts) · [Workbench dependencies](https://tarkov.aquapado.com/guide/en/hideout/workbench/) | Retain permanent fixtures and separate consumables. Charge the entire energy cost at start. A player who signs off knows exactly when the work will finish. The hand press for the next cell always works. |
| ARC Raiders workshop | A basic bench is free. Specialised stations upgrade with scavenged parts, including machine components. Some crafts also require learning a blueprint. Blueprints come from several activities. [Workshop](https://arcraiders.wiki/wiki/Workshop) · [Blueprints](https://arcraiders.wiki/wiki/Blueprints) | A particular machine or creature suggests what to hunt. Shop access, a recipe and owning an item are different privileges. Keep mandatory patterns deterministic. Finding a finished weapon is useful on the first raid. |
| ARC Raiders recovery | Scrappy accumulates common materials during excursions. Embark's Outpost introduction gives three routes to a required camera. [Scrappy](https://arcraiders.wiki/wiki/Scrappy) · [Embark’s Outpost notes](https://arcraiders.com/news/frozen-trail-2-0-update) | Give the destitute runner a route back into play. Put a second source on the other map and let a specialist replace a missing part after enough recovered inspections. No daily login claim. |
| Vigor shelter | In the historical crafting rework, complete sets of weapon parts allowed a one-off build. Repeated production from materials called for the plan and an appropriate table. The generator allowed concurrent improvements. The studio also describes looking for resources where they would belong. [Bohemia’s design rationale](https://www.bohemia.net/en/blog/vigor-060-update-ally-is-live) · [Outlander's guide](https://www.bohemia.net/en/blog/welcome-to-vigor-outlanders-guide) | Keep the ability to fit and use found equipment independent of producing it. Generator upgrades buy parallel work. A pump service mark belongs on a pump rather than a randomly selected kitchen shelf. |
| Marathon factions | Priority jobs carry the story, liaison work introduces contacts, and standard work supplies repeatable rewards. The player can work with different employers. [Bungie’s contracts and upgrades](https://help.marathonthegame.com/hc/en-us/articles/56350317425684--7-Factions-and-Upgrades) | Keep all three relationships alive. Cross the stories through physical evidence. Repeating a supply run can cover a missing component. It cannot farm a story rank. |
| Warframe Foundry | A build has its own timer and a separate claim. Inventory space can prevent collection. There are safeguards against consuming the last usable equipment. [Digital Extremes’ crafting FAQ](https://support.warframe.com/hc/en-us/articles/38385820873741-Foundry-and-Crafting-FAQ) | Show the finish time and the exact thing being spent. A full stash leaves the completed copy on its bench. No paid rush, expiring reward or silent destruction of a loaded kit. |

## What needs playtesting

1. **Can a new runner identify the next place to search without a map?** Ask for a destination and a reason after each of the first three deliveries. A wrong but plausible answer usually means the game needs another plausible source.
2. **Does training change tactics?** Compare equally equipped fresh and trained players at the same load and injury state. Log legitimate obstacle crossings separately from repeated hops and inspect whether people deliberately run circles before extracting.
3. **Does the timer make people stop playing?** Measure unfinished jobs when players leave and whether they were still able to deploy. Review the first failed craft, the first empty generator and the first full stash in person.
4. **Does a bad streak turn into a second job?** Track successful relevant searches since the last useful part. Check the long tail by survival rate, preferred district and party size. An average finish time can conceal a broken dependency for one kind of player.

Patch descriptions are version-specific. Community tables are useful for individual skill behaviour. Shipping patch notes take precedence when they conflict. Historical Vigor examples describe the design decisions in those posts.

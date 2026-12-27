# Dead Current · Making it out wounded

**Keep moving after a bad leg hit. Make the next head or chest hit count.** A runner with one point left in each vital region can still extract. The three questions for a player under fire are which wound will kill me, can I reach cover, and is it worth using my last kit here?

[Field Health](captures/ui/triage.webp) · [In-raid warnings](captures/ui/wounds.webp) · [Death report](captures/ui/killed.webp) · [Extraction report](captures/ui/extracted.webp)

## Field guide

The [raid HUD](design/hud/README.md) shows the runner facing you. Each region fills from the bottom. Cool blue means stable, amber means wounded and red means urgent. A hollow red outline marks a disabled region. The arc beside the runner shows stamina.

Press **X** to see the seven regions, bleeding rates and what each treatment would do. Select a region, or use **Auto**. The raid keeps running. A quick key uses supplies in ready storage. With the starting kit, **4** uses a bandage and **5** uses a patch.

| Region | HP | Consequence |
|---|---:|---|
| Head | 60 | Zero ends the raid immediately. |
| Chest | 140 | Zero ends the raid immediately. |
| Abdomen | 90 | Food and water drain 1.5× as fast at a quarter or below, 2× at zero. |
| Arms | 70 each | More sway, slower reloads and weaker close combat. Injuries on both sides compound. |
| Legs | 85 each | Limp, no sprint, less jump height, damage on takeoff and harder landings. A second leg injury still leaves a slow walk. |

**600 HP** is the sum of those seven regions at full health. One disabled leg alone leaves 55% walking speed and roughly half normal jump height. Walking speed has a 32% floor even when both legs are out. Walking and taking the stairs do not charge jump damage. A player who has just stopped the bleeding can take the long way out.

**Leaving with a bad leg.** Stay on the [extraction pad](captures/routes/highcross-charging.webp) outside the red ring while the portal forms. Stepping off resets your four-second charge. When **PORTAL OPEN** appears, stand up and walk towards the centre. Press **Space** about a step away to jump through. The open portal supports your takeoff even with both legs disabled. You still need 20 stamina.

| Supply | Use it for | What remains |
|---|---|---|
| Bandage | Apply pressure to reduce heavy bleeding to light. Use a second on the same part to stop it. A light wound closes in one use and gets up to 12 HP back. | A disabled limb stays at zero. Fractures remain. |
| Trauma kit | Stop either bleed and clear the selected fracture in one use. Restore up to 70 HP to a functioning part, or bring a disabled one back to 15 HP. | A revived limb may still be weak. A patch can restore function. |
| Patch | Restore up to 40 HP to a region above zero. | Bleeding and fractures remain. A disabled part requires a trauma kit first. |
| Antiserum | End venom exposure. | Separate wounds still require care. |

A single heavy bleed drains **3 HP per second**. A light one costs **1 every two seconds**. Each region has its own clock. One heavy plus one light costs seven points in two seconds. If two regions are bleeding heavily, Auto will reduce both before closing a light wound. Select a specific part to override that priority. With a single heavy wound on a disabled leg and just one bandage, pressure buys six times as much time at the same HP.

Look for the cross on an upstairs treatment trolley or check the first-aid kits on lodging-house sideboards. Each of the 19 upstairs medical searches has a trauma kit or at least two bandages at the start of a raid. Someone else can get there first.

## Tuning and implementation

- [Health](src/health.hpp) owns the seven values. A living runner's vitality is their sum. The old second 100-point death threshold is gone. A zero head or chest still kills at once, regardless of the sum. Guards and AI scavengers retain their separate endurance and head limits.
- Rounded damage after armour determines an open wound. Below 18 causes no new bleed. From 18 to 54 usually causes light bleeding. A hit of 55 or more, or a hit of at least 38 that finishes an already bleeding part, causes heavy bleeding. A small follow-up cannot promote a cut. Falls, jump strain, venom, the song and blunt strikes do not open new cuts.
- Direct damage stays local. Excess damage to an arm transfers at 70%, a leg at 100%, the abdomen at 120%. Systemic loss, including bleeding, draws from the highest remaining fraction first. The last point of each vital region is reserved until all other HP are gone. Further loss kills. This keeps a wounded head vulnerable to another hit without turning every cut into an immediate death sentence.
- With no other losses, a first 55-point leg wound leaves 545 HP. Untreated, the 544th bleed point is fatal after **181⅓ seconds**. At just 10 HP it takes **three seconds**. A direct vital hit, stacked bleeds, venom, hunger, thirst or a bad landing can shorten either window. These are isolated simulation values.
- Each weak, heavily bleeding or fractured/disabled leg adds 2, 3 or 6 points of jump strain respectively. A [hard landing](src/injuries.cpp) above 6.25 m/s divides its damage across both legs, with a multiplier of 1.45 for one disabled leg or 1.90 for two. [Movement](src/game.hpp), [jump and reload](src/game.cpp), aiming and the networked gait use the same severity.
- A [forming portal](src/game.cpp) deals **9 chest damage** on contact and every 0.45 seconds while exposed. It bypasses armour and causes no bleeding. Stay at least 1.24 m from the centre outdoors or 0.51 m in a freight lift. Once your portal opens, taking off within 1.43 m of its centre restores normal jump height and prevents jump strain. A slow runner moving towards the opening also gets a boost in the direction of travel.
- The [server](src/field.cpp) rechecks the selected region and supplies. Auto favours dangerous bleeding, then endangered vitals, then disabled or fractured regions when the treatment can help. A failed treatment leaves the item intact. The [report](src/report.hpp) records the cause of loss even after a player heals. A report can therefore show more damage than the deficit on extraction.

## Research and design choices

Battlestate's [Field Guide on medicine](https://www.youtube.com/watch?v=P3pPlUC5jYU) introduces injuries and status effects. The [health reference from SenseOS](https://senseos.gg/guides/escape-from-tarkov/how-health-works/) describes Tarkov's 440-point model, with 35 head, 85 thorax, 70 stomach, two 60-point arms and two 65-point legs. Its most useful idea here is that losing a limb changes the route, the aim or the next decision. The head and chest in Dead Current get a larger share to allow more room for a wounded retreat.

[TarkovProject's treatment guide](https://www.tarkovproject.app/en/guides/health) describes heavy and light bleeding, automatic targeting, directed treatment, pain, fractures and restoring blacked parts. Its distinction between stopping loss, repairing a limb and healing HP carries over. We condensed that into the three existing field treatments. The [Japanese community injury tables](https://wikiwiki.jp/eft/%E4%BD%93%E5%8A%9B) also illustrate how continuing damage across regions changes the value of treating a wound early. Our bleed rates, last vital points, automatic pressure and transfer multipliers are game-specific tuning.

**What influenced Tarkov?** In a [2016 interview](https://www.playground.ru/escape_from_tarkov/opinion/kakim_budet_escape_from_tarkov_intervyu_s_veduschim_gejm_dizajnerom_igry-450226), Nikita Buyanov explicitly named The Elder Scrolls when discussing progression by repeated actions, including vitality and bleeding resistance. In [another interview](https://www.inverse.com/article/18200-escape-from-tarkov-survival-mechanics) he declined the suggested S.T.A.L.K.E.R. connection. Neither interview establishes a direct source for the seven-region health model.

Two useful comparisons stand on their own. The [Deus Ex manual, Health](https://download.deusexnetwork.com/1327/DeusEx-Manual.pdf) links a destroyed head or torso to death and limb damage to movement and weapon control. [ACE3's medical system](https://ace3.acemod.org/wiki/feature/medical-system) separates bleeding, fracture effects, movement and treatment. In Dead Current, wound severity determines a predictable penalty and supplies offer a short, readable sequence. This keeps the solo player able to act without a medic.

## Regression scenarios

[Health tests](tests/health.cpp) cover thresholds, independent clocks, manual and automatic care, bad commands and wire validation. [Injury tests](tests/injuries.cpp) cover aim, movement, fall vulnerability, poison and the after-action report. The [stair tests](tests/field-stairs.cpp) traverse every flight in both directions and check that aid cannot be taken through a ceiling.

The [portal tests](tests/return-field.cpp) check the charge, reset and jump at all 12 outdoor exits and three freight lifts. They also check shock timing and separate countdowns for runners sharing a pad.

The injury tests start a runner with **10 HP, a disabled right leg, a one-point head and one heavy bleed**. The short test starts just inside the extraction zone. The longer test starts 25 metres from a safe waiting spot at each of the 12 named exits. It assigns the exit being measured and removes attackers to isolate treatment and movement. In each run, the player starts walking immediately.

| Treatment while walking | Result on all 12 approaches |
|---|---|
| No treatment | Bled out at 3 seconds. |
| One bandage at 0.8 seconds | Pressure bought time. The runner bled out at 14.8 seconds. |
| A bandage at 0.8 seconds and another at 1.8 seconds | Bleeding stopped at 8 HP. The runner reached the pad, waited for the portal to open and jumped through with the leg still disabled. |

The next useful human measurement is the time between a serious wound and the choice to treat, fight or retreat. Scripted tests establish which outcomes are possible. They cannot measure how often real players reach that choice under fire.

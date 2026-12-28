# Dead Current · Stash and field guide

Your [first loadout](captures/ui/first-raid.webp) is ready to deploy. The Lumen holds 12 shards and the Kite holds eight sparks. Your Web rig holds 24 spare shards and 32 spare sparks. The Shell helmet and Weave armour are new. The Courier has twelve empty cells. Press **4** for a bandage, **5** for a patch, **6** for water and **7** for a ration.

| Starting supplies | On you | In storage | Total |
| --- | ---: | ---: | ---: |
| Kite pistols | 1 | 5 | 6 |
| Lumen rifles | 1 | 1 | 2 |
| Shell helmets and Weave vests | 1 pair | 3 pairs | 4 pairs |
| Courier backpacks (12 cells) | 1 | 1 | 2 |
| Satchel backpacks (6 cells) | 0 | 4 | 4 |
| Web rigs (6 quick-access cells) | 1 | 5 | 6 |
| Standard sparks, including loaded | 40 | 160 | 200 |
| Standard shards, including loaded | 36 | 24 | 60 |
| Bandages | 4 | 20 | 24 |
| Patches | 2 | 10 | 12 |
| Water | 2 | 10 | 12 |
| Rations | 3 | 15 | 18 |
| Credits | 0 | 200 | 200 |

Your **200 CR** start in the top-left stash square. Click the CR total in **Gear + Stash** to select the next stack. After a loss, equip a fresh weapon from storage first. It draws its first charge from the stash. Scroll below the food and water for the [spare backpacks and Web rigs](captures/ui/spare-packs.webp). Alt-click one of each to equip them, then put the remaining rounds from the weapon’s stack in the rig for a reload. Once you run out of backpacks, claim the free six-cell Satchel. The replacements have no mods. Salvage and workshop parts come later.

**First run.** At the safehouse, press **T** for Traders. Choose **Mara / Supplies**, select *Cold chain* and click **Accept contract**. In solo play, click **Deployment** on Mara’s card to select Highcross. If you stop at **Gear + Stash** with **Tab**, press **Enter** there to open deployment and select the district with **← / →**. **N** switches between dusk and blackout. Press **Enter** on the deployment screen to start the raid. Online, the host sets the district and time of day.

**Local knowledge.** Mara encloses a ward slip with *Cold chain*. The trader can reissue a lost copy while that job is active. More scraps turn up inside containers. Each shows one location as somebody remembers it. A scrap takes a slot like anything else, so decide whether to carry it. Press **M** for the district map.

## Where to search

**Cash.** Type **CR** in the Field Atlas to locate tills and cash boxes in [Highcross](docs/atlas/index.html#map?district=H&cash=1) or [Blackpine Works](docs/atlas/index.html#map?district=P&cash=1). In a raid, aim at the drawer and press **F**, then **Ctrl + left-click** the stacks you want. A drawer can be empty or hold up to three separate stacks of 1–500 CR each. Most finds are around 10–50 CR. Fallen militia and raiders sometimes have cash too.

Check **CR carried** in the [field kit](captures/ui/credits.webp). Extraction moves cash from your kit and nested bags into the stash. Anything that won’t fit stays packed. If you die, someone else can loot your carried cash.

Traders and the exchange spend loose CR in the main stash. Move stacks out of bags, your kit or the sorting table to spend them. Sales and contract rewards pay in stacks. Make room for the full payment before selling or handing in a contract.

Watch the loading courts. A delivery attracts patrols and can draw a rival in from another block. The next raid can favour a different set of compounds. Look for trauma supplies in a clinic, sights in a security locker and industrial components in a workshop. Check the worktops and shelving as well as the cases. A weapon displayed with ammunition takes the matching round.

The [stock tables](src/finds.cpp) leave the food and ammunition containers on their own lists. Starter areas, car boots and hidden drops keep their usual rolls. An exposed workplace can still be empty, so have a second stop in mind before heading out.

## Pack and search

| Control | What happens |
|---|---|
| **F** | Aim at the exact container, stash, body or loose item to search or take it. F also interacts with the displayed door or switch. Approach a shelf from the front. |
| **Tab** | Open or close your field kit. Close the current search before aiming at another bag. |
| **Click** · **Drag** · **R** | Inspect an item and its actions, drag to place it, or rotate it under the pointer or while dragging. **Esc** cancels a drag. |
| **Ctrl + left-click** | Transfer one stack or piece of equipment. A transfer takes the whole units that fit the remaining weight and slots. A requested split is exact. With no container open, move items between cargo and compatible pockets or rig slots. |
| **Ctrl + drag** | Release over the destination to choose a quantity. Type a number, use the slider, arrows or wheel, then press **Enter**. **Esc** or right-click cancels. |
| **Shift + drag** | Start with half a stack. Adjust with the wheel before releasing. |
| **Alt + click** | Equip gear or fit a compatible module. Drag to a specific slot to choose its destination. |
| **Right-click** | Open the item menu. Choose Take, Store, Equip, Use or another action available on that item. |
| **Double left-click** | Open a bag or rig, unfold a paper, or inspect another item. |
| **Middle click** | Inspect an item without moving it. |
| **Shift + click** | With the sorting table open, move an item between the table and stash. |
| **Double-tap Z** | Drop your worn backpack in the field. The rig stays on. |
| **4–9, 0** | Hover over a ready supply in the inventory and press a key to bind it. Click a shortcut to clear it. Press the key during play to use it. |
| **Delete / Backspace** | Drop the hovered carried item in a raid. A dropped backpack keeps its contents. |

**Warehouse racks.** Check the [red shelves](captures/ui/rack.webp) from the aisle. Parts, power cells, electronics and occasional ammunition can spawn on any of the three levels. Aim at an individual item and press **F**. Empty bays stay empty until the next raid. Search the [cases with pink straps](captures/ui/freight.webp) separately. Upstairs, a first-aid counter marked with a cross starts with two bandages or a trauma kit.

**Loose weapons.** Check the rack, the work surface and the wall beside it. Aim at the weapon itself and press **F**. A handful of rounds on the bench is a separate pickup. An empty rack can turn up stocked on another raid. Small cases turn up across the district. Look for the larger crates near guarded yards and Horror territory.

The lid stays open after the first search, even if everything is still inside. Each raider discovers the contents separately. You can take a revealed stack while you listen to the next one being uncovered. Your hands make noise. Raiders, the Watch and nearby Horrors can come to investigate. Loose items on shelves can be picked up without searching.

On a body, equipment is visible immediately. Search the pockets, rig and backpack separately. Double-click the bag you want to search first. **Stop** pauses a search and **Resume** starts it again. Items already found stay visible. Carry an unsearched bag to cover if you like. The hidden contents still weigh you down. Open it again to rummage, or press **Search** above a worn bag or rig.

Finding a new stack or object takes 2.20 seconds at first. At 6,000 discoveries it takes 1.25 seconds. At mastery, you can work through two different sections at once. Up to 25 discoveries count per raid. Dropping and rediscovering your own supplies gives no extra credit.

**Storage.** The stash is 8 × 32 cells. Use the wheel to scroll. Every piece of equipment has its own footprint. Pick it up from any square it covers. Drag matching stacks together to fill the target and leave the remainder at the source. **Sort** combines split stacks and repacks the open store. Rivals can take loot while you search.

**Sorting table.** Open **Table** beside the stash. Shift-click an item to send it to the table or return it, or drag to a particular square. Closing the table puts the items back if they fit. A full stash leaves the table open. Its contents survive a restart.

**Development saves.** Only the current `DC17` format loads. The game replaces an incompatible or damaged profile with a fresh runner, 200 CR and zero raids. Older DC17 balances turn into cash stacks on load. If the stash is full, the remaining CR show as pending until you make room. Settings are separate.

**Cargo.** Worn backpacks have six columns. A Satchel has one row, a Courier two, a Survey three and a Hauler four. Stackable items share one cell up to the limit in the catalogue. Raiders can carry **60 kg** including worn gear, loaded ammunition and the contents of nested bags. The inventory weight bar changes colour at **50 kg**.

**Bags inside bags.** Drag onto a bag to pack it or double-click to choose a square. With **Priority** on, Ctrl-click sends items to that window. Bags can nest as long as they fit. A bag can’t go inside itself. Press **Esc** to go back one layer. An explicit bag swap keeps each bag’s contents together. Quick-equipping an empty replacement tries to repack your current cargo. **Unload** moves cargo that fits into the stash without removing the worn bag. Move a nested supply into your main grid before using it.

**Quick access.** Each of your four pockets holds any **1 × 1 item or stack**, even without a backpack. Quick transfers top up matching stacks first. Supplies and ammo go to ready slots first. Other loot goes to cargo, then to free pockets. The Web rig adds six adjacent cells, enough for a two-cell trauma kit. Only supplies can be bound to shortcuts. The initial layout is **4** Bandage, **5** Patch, **6** Water, **7** Ration, **8** Cell, **9** Glow stick and **0** Flare.

**Equipment.** **1 / 2 / 3** select holster, sling and back. The **Workbench** shows modules fitted to the selected weapon and loose modules in your stash. Hover over a module to compare it. In the field, drag modules onto gear. **B** switches sight mode and the wheel adjusts zoom while aiming. **L** toggles a fitted torch and **G** toggles helmet night vision. The helmet has one shared mount.

## Storing a fitted frame

**Ctrl + click** an equipped frame to send it to the [main stash](captures/ui/fitted-stash.webp) or the [open field container](captures/ui/fitted-raid.webp). With no container open in a raid, it goes into your backpack if there is space. Drag to choose the exact square. **Alt + click** equips a stored copy in a free compatible slot. Drag onto an occupied slot to swap.

The complete item uses its base footprint. Its [icon](captures/ui/modular-icons.webp) shows the fitted parts, the badge shows remaining charge and the inspector lists the parts and total weight. Each copy keeps its own build, including an empty charge, through rotation, sorting, [bag transfers](captures/ui/fitted-bag.webp), drops, recovery and extraction. To change a stored build, equip that copy first. A new frame equipped directly from the main stash can take its first charge from matching loose units there.

## Frame energy

At the safehouse, drop a matching energy stack onto an equipped frame or select **Load**. Deploying fills the active frame first from loose units in pockets, rig and main cargo. **R** reloads from those same places in a raid. Move stacks out of nested bags first. A sealed **Cell** opens into 18 Lumen shards in its original square. Check the container beside a recovered frame for a matching energy stack.

Ion sells the first two loads in each row at level 1. Capacities are for unmodified frames. The last two columns give the stack limit for each field find. The [shell press and charge jig](design/progression/CONTRACTS.md#workbench--fabricate) also make the third load.

| Frame (capacity) | Basic · pack / max | Standard · pack / max | Field or bench · max | Field only · max |
|---|---|---|---|---|
| Lumen (12), Keel (6) | Dross · 16 / 32 | Shard · 12 / 24 | Cinder · 18 | Aurora · 12 |
| Vesper (18), Shrike (24) | Fray · 24 / 54 | Ribbon · 18 / 54 | Lace · 36 | Razor · 24 |
| Kite (8), Morrow (7) | Damp · 12 / 40 | Spark · 8 / 32 | Wisp · 24 | Needle · 14 |
| Breaker (5), Toll (2) | Salt shot · 10 / 20 | Buck · 8 / 16 | Slug · 10 | Furnace · 6 |

**Changing charge.** At home, click a charge in the [workbench](captures/bench-preview.webp) or drop its stack onto the equipped frame. In a raid use **Shift + R**. The old charge goes back into accessible storage. If the return stack cannot fit, the swap leaves both loads alone. **R** tops up the current type. An empty frame can draw another compatible load when there are no matching units left.

**Reading the meter.** Range marks the point where 90% of the starting power remains. The pulse can travel farther. The frame, charge and fitted modules change the readings. Compare the two charges on the same frame before buying a module. These figures come from the game’s unmodified, fictional pulse frames.

| Charge | Power | 90% range | Power at 100 m | Drop at 50 m | Drop at 100 m |
|---|---:|---:|---:|---:|---:|
| Lumen shard | 34 | 108 m | 30.9 | 6 cm | 24 cm |
| Lumen cinder | 42 | 80 m | 36.8 | 15 cm | 61 cm |
| Vesper ribbon | 22 | 84 m | 19.4 | 11 cm | 45 cm |
| Vesper lace | 19 | 111 m | 17.3 | 5 cm | 20 cm |
| Kite spark | 17 | 65 m | 14.5 | 25 cm | 99 cm |
| Kite wisp | 14 | 93 m | 12.5 | 8 cm | 34 cm |

Surge adds power and reach at the cost of a longer pause between pulses. Hush trades some of both for a quieter report. Flux shortens the pause and the range. Echo needs Flux and adds power and reach. Prism, Oracle and Glass change the view. The reservoir adds capacity. Fitting a light leaves the curve alone.

## Stay alive

- **X** opens [Field Health](INJURIES.md). Select a body region or use **Auto**. Click a treatment or use a bound key. The seven regions share **600 HP**. A zero head or chest is fatal. Each light bleed costs 1 HP every two seconds. Each heavy bleed costs 3 HP per second. One bandage reduces heavy bleeding to light. A second on that wound stops it.
- A leg at **25% health or less**, a heavy bleed on that leg or a fracture causes a limp and blocks sprinting. Jumps are shorter and cost HP except at the lip of an open portal. Hard landings hurt more. You can walk up stairs. Arm injuries disturb aim and slow reloading. Use a trauma kit for a fracture or disabled part. An impaired abdomen increases food and water drain by 50%, doubling it at zero. Armour protects only the listed regions. Each piece keeps its condition through storage and trades. At zero condition it offers no protection.
- **Shift** sprints, **Space** spends 20 stamina to jump, **C** crouches and **Z** goes prone. Heavy loads slow you, drain sprint stamina faster and make footsteps louder. Above 15 kg, each extra kilogram adds half as much to these penalties. Below 20 food or water, recovery drops from 12 to 4 stamina per second. At zero food or water you lose vitality. Sprinting trains up to +12 stamina, travel up to +7% movement speed and jumps up to about +9% takeoff speed. Training survives a failed raid.

- At the [end of a raid](captures/ui/killed.webp) you can see the total for each type of harm to each body region. Blood lost after the original hit gets its own entry. The [survival screen](captures/ui/extracted.webp) uses the same record.

## Get paid

The **20-minute clock** continues in menus. Tap **O** for the time. Double-tap **O** for [assigned exits and closing times](captures/extracts.webp). The last two minutes stay visible. **M** is unbound.

1. Step onto the marked pad at either assigned exit. The [portal takes four seconds to form](captures/routes/highcross-charging.webp). Each runner has a separate countdown.
2. Stay on the pad and **outside the red ring**. The centre shocks anyone who gets too close. Leaving the pad resets your charge, even after the portal opens.
3. Wait for [**PORTAL OPEN**](captures/routes/highcross-leaving.webp). Stand up, walk towards the centre and press **Space** to jump through from either side. Save 20 stamina for the jump. Walking through or jumping in place leaves you in the raid.

Extraction moves carried CR and the contents of your main cargo grid to the stash. Overflow stays packed. You keep worn gear, pockets and rig equipped. Death, timeout or abandonment costs your carried kit. Look for **Issue** on empty slots if you have no spare Kite or backpack.

**Traders.** Visit Mara for supplies, Vale for equipment and Ion for modules and energy. Click a price to buy. Select a stored item in **Gear + Stash** and choose **Sell**, or right-click it and choose **Sell to trader**. Pick [one person](captures/ui/trader-selection.webp) to ask. They may make a poor offer or turn you down. Some things they buy never appear on the shelves. **Ask another trader** returns to the three portraits. **Esc** walks away. Only **Accept offer** commits the sale. A changed offer must be requested again. **Sell kit** includes the selected frame, its fitted parts and remaining charge together. Remove any modules you want to keep first. To sell part of a stack, split it first. Only empty backpacks can be sold. Free-issue gear has no sale value. Purchases push prices up, sales bring them down and worn armour fetches less.

**Contracts.** Accept before deploying. Recover a marked item, finish searching a container, leave a requested supply or make a kill in the marked area. Extract and hand in at the issuing trader. An item you recovered and packed inside a bag counts. Leave supplies with the **Leave** button after searching. Death keeps the job active but costs the supplies.

**Progression.** [Five trader levels](design/progression/CONTRACTS.md) unlock stock. Select a locked listing to follow its requirements. Three optional jobs add tools under **Workbench → Fabricate**. Only loose stash items count toward a recipe.

**Exchange** is online only. Use the arrows to select a stack, armour copy or [fitted frame](captures/ui/fitted-exchange.webp). Hover over the row to check its parts and charge. **List kit** includes everything fitted to that copy. Set the price for the entire listing with **− / +**. **List empty** picks an empty backpack. A listing holds its contents until purchase or cancellation. The receiving stash must fit the whole lot. Completed sales affect trader prices. Disconnecting clears the online profile and its listings. Solo profiles save locally.

## Catalogue

[View the illustrated stash sheet](captures/stash-items.webp). Sizes are unrotated. Weights are per unit, before contents, charge or modules. **Max** gives the stack limit across all grids. A maximum of one means each copy needs a separate footprint.

| Type | Item | Cells | kg | Max | Use |
|---|---|---|---:|---:|---|
| Medical | Patch | 1 × 1 | 0.30 | 2 | +40 on a functioning part, bleeding continues |
| Medical | Bandage | 1 × 1 | 0.10 | 4 | Heavy to light, or stop light and restore up to 12 |
| Medical | Trauma kit | 2 × 1 | 0.95 | 1 | Stop bleeding and splint, +70 or restore disabled part to 15 |
| Medical | Stimulant | 1 × 1 | 0.15 | 3 | +55 stamina |
| Medical | Salts | 1 × 1 | 0.12 | 5 | +25 hydration and stamina |
| Medical | Antiserum | 1 × 1 | 0.15 | 3 | Clears Hollow venom |
| Lighting | Flare | 1 × 1 | 0.45 | 3 | Red light for 45 seconds |
| Lighting | Glow stick | 1 × 1 | 0.10 | 6 | Green light for 120 seconds |
| Lighting | Torch | 1 × 1 | 0.35 | 1 | Helmet or active frame, **L** |
| Lighting | Night vision | 2 × 2 | 0.80 | 1 | Helmet mount, **G** |
| Lighting | Flare bulb | 1 × 1 | 0.22 | 3 | Briefly dazzles nearby NPCs |
| Packs | Satchel | 2 × 1 | 0.50 | 1 | 6 cargo cells |
| Packs | Courier | 2 × 2 | 1.00 | 1 | 12 cargo cells |
| Packs | Survey | 2 × 3 | 1.70 | 1 | 18 cargo cells |
| Packs | Hauler | 3 × 3 | 2.60 | 1 | 24 cargo cells |
| Packs | Web rig | 2 × 2 | 0.70 | 1 | 6 quick-access cells |
| Armour | Liner | 1 × 2 | 0.90 | 1 | Vest insert, +6 points on covered regions |
| Armour | Shell | 2 × 2 | 1.00 | 1 | Head |
| Armour | Sentinel | 2 × 2 | 1.60 | 1 | Head, heavier protection |
| Armour | Weave | 2 × 3 | 3.10 | 1 | Chest |
| Armour | Carapace | 2 × 3 | 5.80 | 1 | Chest and abdomen |
| Tech | Cell | 1 × 1 | 0.60 | 1 | Opens into 18 Lumen shards |
| Tech | Prism | 1 × 1 | 0.60 | 1 | Optic |
| Tech | Oracle | 2 × 1 | 0.80 | 1 | Lumen optic |
| Tech | Reservoir | 2 × 1 | 2.00 | 1 | +8 capacity, slower refresh |
| Tech | Flux | 1 × 1 | 1.00 | 1 | Speed core, incompatible with Hush |
| Tech | Hush | 1 × 1 | 1.00 | 1 | Quiet wave module |
| Tech | Surge | 1 × 1 | 1.40 | 1 | Power wave module |
| Tech | Echo | 1 × 1 | 0.30 | 1 | Requires Flux |
| Tech | Glass | 1 × 1 | 0.40 | 1 | Requires an optic |
| Tech | Fog capsule | 1 × 1 | 0.34 | 2 | Ten seconds of dense fog |
| Tech | Echo lure | 1 × 1 | 0.24 | 3 | Eight-second sound decoy |
| Tech | Tangle pad | 1 × 1 | 0.56 | 2 | Holds the first NPC to cross it, expires after 45 seconds |
| Provisions | Water | 1 × 1 | 1.00 | 2 | +44 hydration |
| Provisions | Ration | 1 × 1 | 0.70 | 3 | +42 food |
| Salvage | Credits | 1 × 1 | 0.0002 | 500 | Traders spend stacks from the stash |
| Salvage | Cable | 2 × 1 | 2.00 | 1 | Copper spool |
| Salvage | Motor | 2 × 2 | 6.00 | 1 | Pump salvage |
| Salvage | Tape | 1 × 1 | 0.40 | 4 | Waterproof repair tape |
| Salvage | Circuit | 1 × 1 | 0.80 | 2 | Switchboard salvage |
| Salvage | Amber | 1 × 1 | 0.20 | 5 | Rare resin |
| Salvage | Pearl | 1 × 1 | 0.10 | 5 | Rare anomaly |
| Salvage | Cassette | 1 × 1 | 0.20 | 3 | Pirate radio master |
| Weapons + ammo | Lumen | 4 × 2 | 5.00 | 1 | Sling or back |
| Weapons + ammo | Vesper | 4 × 2 | 4.00 | 1 | Sling or back |
| Weapons + ammo | Kite | 2 × 1 | 1.10 | 1 | Holster, free issue |
| Weapons + ammo | Lumen shard | 1 × 1 | 0.024 | 24 | Energy for Lumen |
| Weapons + ammo | Vesper ribbon | 1 × 1 | 0.018 | 54 | Energy for Vesper |
| Weapons + ammo | Kite spark | 1 × 1 | 0.014 | 32 | Energy for Kite |
| Weapons + ammo | Lumen cinder | 1 × 1 | 0.036 | 18 | Heavy pulse, steeper arc |
| Weapons + ammo | Vesper lace | 1 × 1 | 0.016 | 36 | Less power, flatter arc |
| Weapons + ammo | Kite wisp | 1 × 1 | 0.011 | 24 | Less power, longer reach |
| Specimens | Split jaw | 1 × 2 | 0.64 | 1 | Rasp. Still snaps in a sealed jar. |
| Specimens | Venin gall | 1 × 1 | 0.37 | 1 | Venin. A blue sac with a second pulse. |
| Specimens | Halo eye | 1 × 1 | 0.17 | 3 | Halo. Follows a light in another room. |
| Specimens | Sump mucus | 1 × 1 | 0.42 | 3 | Canker. The film grows back overnight. |
| Specimens | Nerve whorl | 1 × 1 | 0.26 | 2 | Rare find on any roaming Horror. Twitches in radio static. |
| Papers | Operator's paper | 1 × 1 | 0.01 | 1 | Kestrel · Unfold to read |
| Papers | Time card | 1 × 1 | 0.01 | 1 | Kestrel · Unfold to read |
| Papers | Ward slip | 1 × 1 | 0.01 | 1 | Kestrel · Unfold to read |
| Papers | Rail stub | 1 × 1 | 0.01 | 1 | Kestrel · Unfold to read |
| Papers | Torn hymnal | 1 × 1 | 0.01 | 1 | Silt Marsh · Unfold to read |
| Papers | Pump log | 1 × 1 | 0.01 | 1 | Silt Marsh · Unfold to read |
| Papers | Pay envelope | 1 × 1 | 0.01 | 1 | Silt Marsh · Unfold to read |
| Papers | Ferry ticket | 1 × 1 | 0.01 | 1 | Silt Marsh · Unfold to read |
| Contracts | Red reel | 1 × 1 | 0.20 | 1 | CURSED |
| Contracts | Diver's bell | 1 × 1 | 0.40 | 1 | CURSED |
| Contracts | Recording | 1 × 1 | 1.00 | 1 | Eight seconds · Tenants’ Union · Highcross · Ion · 510 CR |
| Contracts | Sample | 1 × 2 | 3.00 | 1 | Cold chain · Outpatients, upstairs · Highcross · Mara · 155 CR |
| Contracts | Black box | 3 × 2 | 5.00 | 1 | Clock drift · Dispatch Scales, upstairs · Blackpine Works · Ion · 250 CR |
| Contracts | Coil | 2 × 1 | 1.40 | 1 | Both ends · Kerr’s Toolroom · Blackpine Works · Vale · 170 CR |
| Salvage | Salt idol | 1 × 2 | 0.60 | 1 | Carved before the flood |
| Salvage | Cassette | 1 × 1 | 0.20 | 3 | Paper trail · Public Records · Highcross · Ion · 300 CR |

For *Paper trail*, take the cassette from the clerk’s travel case at Public Records. A spare cassette from home cannot satisfy the job. See [every pickup and reward](design/progression/CONTRACTS.md).

## Spoilers · Hidden loot and bonus exits

<details>
<summary>Reveal the district clues</summary>

- Each district has **12 dead drops**. Look for a low service cover or grate beside a knotted marker. Move close and press **F**.
- Find **ammo tins** at the locations marked in the [field atlas](docs/atlas/index.html#map). Highcross has eleven and Blackpine Works has eight. Loose rounds, weapons and general supplies can vary between runs.
- Your **two guaranteed exits** are across the district. Double-tap **O** to check their names. Twin amber bars mark an on-call pickup. Press **F** on the pad to start charging. If you leave, call again when you return. Jump through before the pickup expires.
- Answer a **ringing telephone** with **F** and listen to the end. Some calls open the [freight lift](docs/atlas/index.html#map?district=P&pin=PF03) for 82 seconds. [Amber](docs/atlas/views/P-lift-night.webp) means standby. A [mint light](captures/ui/lift-active.webp) means the platform is live. Wait just inside the lift, clear of the red ring, for the four-second charge. Jump through the open portal before time runs out. The light flashes in the final six seconds. Holding the shutter open with your body does not buy more time.
- For **service power**, use the single-flash cabinet first, then the double-flash one. Check Ash Siding in Highcross or East Sluice in Blackpine Works. Power lasts 90 seconds. Amber lamps blink during the final 15 seconds. A service stop can already be one of your guaranteed exits.

</details>

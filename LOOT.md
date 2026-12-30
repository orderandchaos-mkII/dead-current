# Dead Current · Stash and field guide

Your [first loadout](captures/ui/first-raid.webp) is ready to deploy. Your Lumen starts with 12 E loaded and your Kite with 8 E. The Web rig carries a 24 E Shard pack and a 32 E Spark pack. The Shell helmet and Weave armour are new. The Courier has twelve empty cells. Press **4** for a bandage, **5** for a patch, **6** for water and **7** for a ration.

| Starting supplies | On you | In storage | Total |
| --- | ---: | ---: | ---: |
| Kite pistols | 1 | 5 | 6 |
| Lumen rifles | 1 | 1 | 2 |
| Shell helmets and Weave vests | 1 pair | 3 pairs | 4 pairs |
| Courier backpacks (12 cells) | 1 | 1 | 2 |
| Satchel backpacks (6 cells) | 0 | 4 | 4 |
| Web rigs (6 quick-access cells) | 1 | 5 | 6 |
| Spark energy, including loaded | 40 | 160 | 200 |
| Shard energy, including loaded | 36 | 24 | 60 |
| Bandages | 4 | 20 | 24 |
| Patches | 2 | 10 | 12 |
| Water | 2 | 10 | 12 |
| Rations | 3 | 15 | 18 |
| Credits | 0 | 200 | 200 |
| Sailcloth | 0 | 1 | 1 |

Your **200 CR** start in the top-left stash square. Click the CR total in **Gear + Stash** to select the next stack. After a loss, choose a replacement from storage. It draws its first charge from the stash. Scroll below the food and water for the [spare backpacks and Web rigs](captures/ui/spare-packs.webp). Alt-click one of each to equip them, then put the remaining rounds from the weapon’s stack in the rig for a reload. Once you run out of backpacks, claim the free six-cell Satchel. The replacements have no mods. The starting sailcloth can become two bandages in [Facilities](design/progression/FACILITIES.md).

**First run.** At the safehouse, press **T** for Traders. Choose **Mara / Supplies**, select *Cold chain* and click **Accept contract**. In solo play, click **Deployment** on Mara’s card to select Highcross. If you stop at **Gear + Stash** with **Tab**, press **Enter** there to open deployment and select the district with **← / →**. **N** switches between dusk and blackout. Press **Enter** on the deployment screen to start the raid. Online, the host sets the district and time of day.

**Local knowledge.** Mara encloses a ward slip with *Cold chain*. The trader can reissue a lost copy while that job is active. More scraps turn up inside containers. Each shows one location as somebody remembers it. A scrap takes a slot like anything else, so decide whether to carry it. Press **M** for the district map.

## Where to search

**Cash.** Type **CR** in the Field Atlas to locate tills and cash boxes in [Highcross](docs/atlas/index.html#map?district=H&cash=1) or [Blackpine Works](docs/atlas/index.html#map?district=P&cash=1). In a raid, aim at the drawer and press **F**, then **Ctrl + left-click** the stacks you want. A drawer can be empty or hold up to three separate stacks of 1–500 CR each. Most finds are around 10–50 CR. Fallen militia and raiders sometimes have cash too.

Check **CR carried** in the [field kit](captures/ui/credits.webp). Extraction moves cash from your kit and nested bags into the stash. Anything that won’t fit stays packed. If you die, someone else can loot your carried cash.

Traders and the exchange spend loose CR in the main stash. Move stacks out of bags, your kit or the sorting table to spend them. Sales and contract rewards pay in stacks. Make room for the full payment before selling or handing in a contract.

Watch the loading courts. A delivery attracts patrols and can draw a rival in from another block. The next raid can favour a different set of compounds. Look for trauma supplies in a clinic, sights in a security locker and industrial components in a workshop. Check the worktops and shelving as well as the cases. A weapon displayed with ammunition takes the matching round.

The [stock tables](src/finds.cpp) leave the food and ammunition containers on their own lists. Starter areas, car boots and hidden drops keep their usual rolls. An exposed workplace can still be empty, so have a second stop in mind before heading out.

## Militia and locked rooms

Every ordinary militia body starts with its issued weapon. A gun can be part full or empty. What you take includes the actual installed parts. Check the rig for reserve ammunition and medical supplies, and search the pack and pockets for food, materials, CR, tools and the occasional high-value find. A body can already have been looted.

These samples cover 10,000 ordinary loadouts per rank in the [loadout test](tests/militia.cpp). Designated overwatch posts get a suitable sight. A gun has up to four fitted modules. Higher ranks have better chances throughout the curve.

| Rank | No mods | One | Two | Three | Four |
|---|---:|---:|---:|---:|---:|
| Constable | 60.96% | 29.07% | 7.56% | 1.90% | 0.51% |
| Marsh Patrol | 41.83% | 35.49% | 16.28% | 4.56% | 1.84% |
| Warden | 22.93% | 38.56% | 22.65% | 11.09% | 4.77% |

| Rank | No body armour | Weave | Carapace | Rig | Backpack |
|---|---:|---:|---:|---:|---:|
| Constable | 82.08% | 17.92% | — | 37.03% | 23.82% |
| Marsh Patrol | — | 88.57% | 11.43% | 57.28% | 41.14% |
| Warden | — | 67.36% | 32.64% | 75.81% | 59.88% |

Weave protects the chest. Carapace also covers the abdomen. The condition of a recovered vest reflects the hits it took in the fight.

Each district has three pairs of security doors. Follow the [six key routes](design/progression/CONTRACTS.md#key-routes) or use **Key searches** in the atlas. One matching key can spawn in a search area or on nearby militia. There can also be none. Bring it in your gear and press **F** at either entrance. Both doors stay open until the raid ends. Extract to keep the key.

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
| **Right-click** | Open the item menu. Choose **Mod weapon** at home, Take, Store, Equip, Use or another available action. |
| **Double left-click** | At home, open a weapon on the bench. Open a bag or rig, unfold a paper, or inspect other items. |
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

**Storage.** Your stash starts at **8 × 20** cells. Click the stash header for [Stash extensions](captures/ui/stash-extensions.webp). The first two rows cost 600 CR, the next two cost 1,600. Home visit and Darkroom add two rows each. Heavy lift adds four. You can earn the mission rows before or after buying shelves. The limit is **8 × 32** cells. Use the wheel to scroll. Every piece of equipment has its own footprint. Pick it up from any square it covers. Drag matching stacks together to fill the target and leave the remainder at the source. **Sort** combines split stacks and repacks the open store. Rivals can take loot while you search.

**Sorting table.** Open **Table** beside the stash. Shift-click an item to send it to the table or return it, or drag to a particular square. Closing the table puts the items back if they fit. A full stash leaves the table open. Its contents survive a restart.

**Development saves.** Only the current `DC17` format loads. The game replaces an incompatible or damaged profile with a fresh runner, 200 CR and zero raids. Older DC17 balances turn into cash stacks on load. If the stash is full, the remaining CR show as pending until you make room. Settings are separate.

**Cargo.** Worn backpacks have six columns. A Satchel has one row, a Courier two, a Survey three and a Hauler four. Stackable items share one cell up to the limit in the catalogue. Raiders normally carry up to **60 kg** including worn gear, loaded ammunition and the contents of nested bags. The normal weight bar changes colour at **50 kg**. [Strength](HUNTS.md#carry-a-haul) raises the limit to 120 kg temporarily. Keep a way home that still works after the boost ends.

**Bags inside bags.** Drag onto a bag to pack it or double-click to choose a square. With **Priority** on, Ctrl-click sends items to that window. Bags can nest as long as they fit. A bag can’t go inside itself. Press **Esc** to go back one layer. An explicit bag swap keeps each bag’s contents together. Quick-equipping an empty replacement tries to repack your current cargo. **Unload** moves cargo that fits into the stash without removing the worn bag. Move a nested supply into your main grid before using it.

**Quick access.** Each of your four pockets holds any **1 × 1 item or stack**, even without a backpack. Quick transfers top up matching stacks first. Supplies and ammo go to ready slots first. Other loot goes to cargo, then to free pockets. The Web rig adds six adjacent cells, enough for a two-cell trauma kit. Only supplies can be bound to shortcuts. The initial layout is **4** Bandage, **5** Patch, **6** Water, **7** Ration, **8** Cell, **9** Glow stick and **0** Flare.

**Equipment.** **1 / 2 / 3** select holster, sling and back. Use **Workbench → All weapons** to compare your guns. In the field, you can swap twelve types of accessory. The [assembly list](ARMOURY.md#which-mods-need-the-workbench) covers the twenty that require the bench. A sight paired with Glass also stays locked in a raid. **B** switches sight mode and the wheel adjusts zoom while aiming. **L** toggles a fitted torch and **G** toggles helmet night vision. The helmet has one shared mount.

## Storing a fitted frame

**Ctrl + click** an equipped frame to send it to the [main stash](captures/ui/fitted-stash.webp) or the [open field container](captures/ui/fitted-raid.webp). With no container open in a raid, it goes into your backpack if there is space. Drag to choose the exact square. **Alt + click** equips a stored copy in a free compatible slot. Drag onto an occupied slot to swap.

The complete item uses its base footprint. Its [icon](captures/ui/modular-icons.webp) shows the fitted parts, the badge shows remaining shots and the inspector lists the parts and total weight. Each copy keeps its own build, even when empty, through rotation, sorting, [bag transfers](captures/ui/fitted-bag.webp), drops, recovery and extraction. At home, double-click the copy you want to modify. You can refit and load it where it sits. **Save build** records its fittings for other copies of that frame. A fresh frame equipped directly from the main stash can draw matching ammunition there.

## Frame energy

**Energy packs** replenish the magazine. **Magazine mods** change capacity or reload time. **Coils** change energy use. A 12 E Lumen gives 12 shots as issued, 18 with Dusk or 8 with Redline. The [coil table](ARMOURY.md#how-many-shots) covers every compatible frame. The contract item *Relay coil* belongs to a different system.

At the safehouse, choose ammunition on the [workbench](captures/bench.webp) or drop a matching stack onto an equipped frame. Deploying fills the active frame first from loose units in pockets, rig and main cargo. **R** reloads from those same places in a raid. Move stacks out of nested bags first. A sealed **Cell** opens into 18 E of Shard ammunition in its original square. Check the container beside a recovered frame for a matching energy stack.

Ion sells the first two loads in each row at level 1. Capacities are for unmodified frames. The last two columns give the stack limit for each field find. The [shell press and charge jig](design/progression/CONTRACTS.md#facilities-and-trader-tools) also make the third load.

| Frame (capacity) | Basic · pack / max | Standard · pack / max | Field or bench · max | Field only · max |
|---|---|---|---|---|
| Lumen (12), Keel (6) | Dross · 16 / 32 | Shard · 12 / 24 | Cinder · 18 | Aurora · 12 |
| Vesper (18), Shrike (24) | Fray · 24 / 54 | Ribbon · 18 / 54 | Lace · 36 | Razor · 24 |
| Kite (8), Morrow (7) | Damp · 12 / 40 | Spark · 8 / 32 | Wisp · 24 | Needle · 14 |
| Breaker (5), Toll (2) | Salt shot · 10 / 20 | Buck · 8 / 16 | Slug · 10 | Furnace · 6 |

**Changing packs.** Choose an energy pack or shell type on the bench. In a raid press **Shift + R**. The old load returns to accessible storage in whole units. Changing type discards a fraction already drawn from the final unit. If the returns cannot fit, the swap leaves both loads alone. **R** tops up the current type and preserves partial energy. An empty weapon can draw another compatible load if the matching reserve is exhausted.

**Reading the meter.** Range marks the point where 90% of the starting power remains. The pulse can travel farther. The frame, charge and fitted modules change the readings. Compare the two charges on the same frame before buying a module. These figures come from the game’s unmodified, fictional pulse frames.

| Standard frame and load | Power | 90% range | Power at 100 m | Drop at 50 m | Drop at 100 m |
|---|---:|---:|---:|---:|---:|
| Lumen shard | 34 | 108 m | 30.9 | 6 cm | 24 cm |
| Lumen cinder | 42 | 80 m | 36.8 | 15 cm | 61 cm |
| Vesper ribbon | 22 | 84 m | 19.4 | 11 cm | 45 cm |
| Vesper lace | 19 | 111 m | 17.3 | 5 cm | 20 cm |
| Kite spark | 17 | 65 m | 14.5 | 25 cm | 99 cm |
| Kite wisp | 14 | 93 m | 12.5 | 8 cm | 34 cm |

Surge adds power and reach at the cost of a longer pause between pulses. Hush trades some of both for a quieter report. Flux shortens the pause and the range. Echo needs Flux and adds power and reach. Prism, Oracle and Glass change the view. The reservoir adds capacity. Fitting a light leaves the curve alone.

## Hunting and eating specimens

The [Horror guide](HUNTS.md) lists the parts and possible effects for each enemy. The field guide tracks your kills even on a raid you lose. Search the body to see what survived. Empty remains are possible. Getting a kill and getting an organ are separate outcomes.

In a raid, select a specimen in your own kit and choose **Eat**. You risk losing that part and briefly losing control of your weapon. Rejection starts at 25% and falls by one percentage point per three attempts to a floor of 3%. A successful dose can leave a scent trail after about 20 seconds. Open the field kit to see the full list of active effects and their timers.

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

**Progression.** [Five trader levels](design/progression/CONTRACTS.md) unlock stock. Select a locked listing to follow its requirements. Three optional jobs add instant recipes under **Facilities → Trader tools**. Use loose stash items for those five recipes. The [nine stations](design/progression/FACILITIES.md) can also use materials stored in the Dry room.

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
| Lighting | Torch | 1 × 1 | 0.35 | 1 | Field · L toggles / slower aim on a weapon |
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
| Tech | Cell | 1 × 1 | 0.60 | 1 | Opens into 18 E of Shard ammunition |
| Tech | Fog capsule | 1 × 1 | 0.34 | 2 | Ten seconds of dense fog |
| Tech | Echo lure | 1 × 1 | 0.24 | 3 | Eight-second sound decoy |
| Tech | Tangle pad | 1 × 1 | 0.56 | 2 | Holds the first NPC to cross it, expires after 45 seconds |
| Tech | Prism | 1 × 1 | 0.60 | 1 | Field · 1.5-4x optic / slower aim |
| Tech | Oracle | 2 × 1 | 0.80 | 1 | Field · 2-6x / slower aim |
| Tech | Pinpoint | 1 × 1 | 0.24 | 1 | Field · 1.25-2x / faster aim, more sway |
| Tech | Horizon | 2 × 1 | 1.13 | 1 | Field · 4-8x / slower aim and more sway |
| Tech | Reservoir | 2 × 1 | 2.00 | 1 | Bench · +8 E capacity / slower reload |
| Tech | Flux | 1 × 1 | 1.00 | 1 | Bench · Faster cycle / sway, no suppressors |
| Tech | Drum | 2 × 1 | 2.70 | 1 | Bench · +14 E capacity / slower reload |
| Tech | Flywheel | 1 × 1 | 0.56 | 1 | Bench · 30% faster reload / -2 E capacity |
| Tech | Hush | 1 × 1 | 1.00 | 1 | Field · Quieter, dimmer / -5 power |
| Tech | Surge | 1 × 1 | 1.40 | 1 | Field · +10 power / slower, brighter flash |
| Tech | Choke | 1 × 1 | 0.37 | 1 | Field · Tighter scatter / slower aim |
| Tech | Veil | 1 × 1 | 0.74 | 1 | Field · Quietest, least flash / -8 power |
| Tech | Echo | 1 × 1 | 0.30 | 1 | Bench · +5 power, +16% kick / needs Flux |
| Tech | Glass | 1 × 1 | 0.40 | 1 | Bench · +2× zoom / slower aim, requires Prism or Oracle |
| Tech | Gyro | 1 × 1 | 0.23 | 1 | Bench · 40% less drop / slower aim |
| Tech | Cascade | 1 × 1 | 0.27 | 1 | Bench · 30% faster fire / -18% power |
| Tech | Laser | 1 × 1 | 0.18 | 1 | Field · Tighter hip fire / visible beam, sway |
| Tech | Spur | 1 × 1 | 0.28 | 1 | Bench · Quick grip / faster reload, +9% kick |
| Tech | Walnut | 1 × 1 | 0.41 | 1 | Bench · Heavy grip / -12% kick, slower aim |
| Tech | Rake | 1 × 1 | 0.33 | 1 | Field · Faster aim and cycle / more sway |
| Tech | Post | 1 × 1 | 0.45 | 1 | Field · Vertical grip / -18% kick, slower aim |
| Tech | Cradle | 2 × 1 | 0.94 | 1 | Bench · Padded stock / -24% kick, slower aim |
| Tech | Strut | 2 × 1 | 0.53 | 1 | Bench · Faster aim and reload / +11% kick |
| Tech | Lance | 3 × 1 | 1.22 | 1 | Bench · Long barrel / +26% range, more sway |
| Tech | Stub | 2 × 1 | 0.61 | 1 | Bench · Short barrel / faster aim, less reach |
| Tech | Pull tab | 1 × 1 | 0.18 | 1 | Bench · Mag mod / -2 E, 22% faster reload |
| Tech | Deep well | 2 × 1 | 0.55 | 1 | Bench · Shard mag mod / +6 E, slower reload |
| Tech | Spine | 2 × 1 | 0.48 | 1 | Bench · Ribbon mag mod / +10 E, slower reload |
| Tech | Heel | 1 × 1 | 0.23 | 1 | Bench · Spark mag mod / +4 E, slower reload |
| Tech | Dusk coil | 2 × 1 | 0.42 | 1 | Bench · 3 shots / 2 E. Quieter, -24% power |
| Tech | Redline coil | 2 × 1 | 0.68 | 1 | Bench · 2 shots / 3 E. More kick, +28% power |
| Provisions | Water | 1 × 1 | 1.00 | 2 | +44 hydration |
| Provisions | Ration | 1 × 1 | 0.70 | 3 | +42 food |
| Salvage | Credits | 1 × 1 | 0.0002 | 500 | Traders spend stacks from the stash |
| Salvage | Cable | 2 × 1 | 2.00 | 1 | Copper spool |
| Salvage | Motor | 2 × 2 | 6.00 | 1 | Pump salvage |
| Salvage | Tape | 1 × 1 | 0.40 | 4 | Waterproof repair tape |
| Salvage | Circuit | 1 × 1 | 0.80 | 2 | Switchboard salvage |
| Salvage | Amber | 1 × 1 | 0.20 | 5 | Rare resin |
| Salvage | Pearl | 1 × 1 | 0.10 | 5 | Rare anomaly |
| Salvage | Cassette | 1 × 1 | 0.20 | 3 | Paper trail · Public Records · Highcross · Ion · 300 CR |
| Weapons + ammo | Lumen | 4 × 2 | 5.00 | 1 | Long arm / Shard family |
| Weapons + ammo | Vesper | 4 × 2 | 4.00 | 1 | Rapid long arm / Ribbon family |
| Weapons + ammo | Kite | 2 × 1 | 1.10 | 1 | Pulse pistol / Spark family |
| Weapons + ammo | Keel | 5 × 2 | 6.30 | 1 | Precision rifle / Shard family |
| Weapons + ammo | Shrike | 3 × 2 | 3.20 | 1 | Compact SMG / Ribbon family |
| Weapons + ammo | Morrow | 2 × 1 | 1.70 | 1 | Semi-auto longslide / Spark family |
| Weapons + ammo | Breaker | 4 × 2 | 5.60 | 1 | Pump shotgun / buck or slugs |
| Weapons + ammo | Toll | 3 × 2 | 3.40 | 1 | Twin shotgun / one barrel per press |
| Weapons + ammo | Dross pack | 1 × 1 | 0.026 | 32 | Lumen and Keel / early drop |
| Weapons + ammo | Shard pack | 1 × 1 | 0.024 | 24 | Lumen and Keel / 24 E per stack |
| Weapons + ammo | Cinder pack | 1 × 1 | 0.036 | 18 | Lumen and Keel / heavy pulse, steeper arc |
| Weapons + ammo | Aurora pack | 1 × 1 | 0.041 | 12 | Lumen and Keel / violent recoil |
| Weapons + ammo | Fray pack | 1 × 1 | 0.015 | 54 | Vesper and Shrike / weak pulse |
| Weapons + ammo | Ribbon pack | 1 × 1 | 0.018 | 54 | Vesper and Shrike / 54 E per stack |
| Weapons + ammo | Lace pack | 1 × 1 | 0.016 | 36 | Vesper and Shrike / flatter arc |
| Weapons + ammo | Razor pack | 1 × 1 | 0.022 | 24 | Vesper and Shrike / cuts through plates |
| Weapons + ammo | Damp pack | 1 × 1 | 0.013 | 40 | Kite and Morrow / low yield |
| Weapons + ammo | Spark pack | 1 × 1 | 0.014 | 32 | Kite and Morrow / 32 E per stack |
| Weapons + ammo | Wisp pack | 1 × 1 | 0.011 | 24 | Kite and Morrow / long reach, lighter hit |
| Weapons + ammo | Needle pack | 1 × 1 | 0.019 | 14 | Kite and Morrow / piercing, flat flight |
| Weapons + ammo | Salt shot | 1 × 1 | 0.034 | 20 | Eight weathered shards / wide pattern |
| Weapons + ammo | Buck | 1 × 1 | 0.053 | 16 | Breaker and Toll / eight shards |
| Weapons + ammo | Slug | 1 × 1 | 0.069 | 10 | Breaker and Toll / single heavy shot |
| Weapons + ammo | Furnace | 1 × 1 | 0.061 | 6 | Single hot slug / brutal kick |
| Specimens | Split jaw | 1 × 2 | 0.64 | 1 | Rasp · Pace for 30 s |
| Specimens | Rasp hock | 1 × 1 | 0.27 | 2 | Rasp · Wind for 75 s |
| Specimens | Venin gall | 1 × 1 | 0.37 | 1 | Venin · Clot for 40 s |
| Specimens | Venin fang | 1 × 1 | 0.08 | 2 | Venin · Purge for 90 s |
| Specimens | Halo eye | 1 × 1 | 0.17 | 3 | Halo · Sight for 75 s |
| Specimens | Halo filament | 1 × 1 | 0.06 | 2 | Halo · Focus for 60 s |
| Specimens | Sump mucus | 1 × 1 | 0.42 | 3 | Canker · Mend for 15 s |
| Specimens | Canker bladder | 1 × 1 | 0.43 | 2 | Canker · Clot for 75 s |
| Specimens | Choir larynx | 1 × 1 | 0.73 | 1 | The Choir · Mend for 40 s |
| Specimens | Choir reed | 1 × 1 | 0.12 | 2 | The Choir · Echo for 16 s |
| Specimens | Operator cord | 1 × 1 | 0.29 | 1 | Night Operator · Focus for 75 s |
| Specimens | Operator node | 1 × 1 | 0.18 | 1 | Night Operator · Heat for 30 s |
| Specimens | Listener horn | 1 × 1 | 0.54 | 1 | The Listener · Echo for 8 s |
| Specimens | Listener drum | 1 × 1 | 0.15 | 1 | The Listener · Focus for 90 s |
| Specimens | Hart antler | 1 × 1 | 0.62 | 1 | Relay Hart · Pace for 45 s |
| Specimens | Hart heart | 1 × 1 | 0.66 | 1 | Relay Hart · Wind for 120 s |
| Specimens | Porter tendon | 1 × 1 | 0.85 | 1 | Lost Property Man · Strength for 180 s |
| Specimens | Porter disc | 1 × 1 | 0.53 | 1 | Lost Property Man · Guard for 40 s |
| Specimens | Bell clapper | 1 × 1 | 0.89 | 1 | Night Bell · Guard for 25 s |
| Specimens | Bell yoke | 1 × 1 | 0.82 | 1 | Night Bell · Strength for 210 s |
| Specimens | Moth wing | 1 × 1 | 0.14 | 1 | Transformer Moth · Heat for 20 s |
| Specimens | Moth antenna | 1 × 1 | 0.07 | 2 | Transformer Moth · Sight for 120 s |
| Specimens | Collector thumb | 1 × 1 | 0.31 | 1 | Toll Collector · Clot for 60 s |
| Specimens | Toll gland | 1 × 1 | 0.19 | 2 | Toll Collector · Pace for 60 s |
| Specimens | Negative lens | 1 × 1 | 0.33 | 1 | The Negative · Echo for 12 s |
| Specimens | Negative petal | 1 × 1 | 0.09 | 2 | The Negative · Heat for 35 s |
| Specimens | Kiln rib | 1 × 1 | 0.97 | 1 | Kiln Ox · Guard for 30 s |
| Specimens | Kiln lung | 1 × 1 | 0.74 | 1 | Kiln Ox · Wind for 90 s |
| Specimens | Nerve whorl | 1 × 1 | 0.26 | 2 | Shared salvage or hidden cache · Focus for 45 s |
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
| Contracts | Relay coil | 2 × 1 | 1.40 | 1 | Both ends · Kerr’s Toolroom · Blackpine Works · Vale · 170 CR · Contract item |
| Contracts | Salt idol | 1 × 2 | 0.60 | 1 | Carved before the flood |
| Salvage | Wiring loom | 1 × 1 | 0.49 | 3 | Distribution wiring / Service table |
| Salvage | Gasket set | 1 × 1 | 0.28 | 3 | Pressure joints / Cutting table |
| Salvage | Sterile pack | 1 × 1 | 0.24 | 3 | Sterile dressing / Medical bench |
| Salvage | Spindle bush | 1 × 1 | 0.41 | 3 | Precision bearing / Weapons bench |
| Salvage | Pulse board | 1 × 1 | 0.39 | 2 | Power controller / Mod bench |
| Salvage | Press panel | 2 × 1 | 1.14 | 1 | Reinforced plate / Armour press |
| Salvage | Sailcloth | 2 × 1 | 0.64 | 1 | Pack panels, dressings and insulation |
| Salvage | Brine cake | 1 × 1 | 0.29 | 4 | Electrolyte for sealed cells |
| Salvage | Fixing strip | 1 × 1 | 0.32 | 4 | Fittings and electrical contacts |
| Salvage | Filter paper | 1 × 1 | 0.070 | 5 | Sterile packs, filters and medicine |
| Salvage | Marrow cell | 1 × 1 | 0.57 | 3 | 6 charge / Generator fuel |
| Salvage | Kiln tile | 1 × 2 | 0.82 | 1 | Heat shields and armour backing |
| Salvage | Optical blank | 1 × 1 | 0.21 | 3 | Scope and sight alignment |
| Salvage | Pressed kelp | 1 × 1 | 0.51 | 3 | Galley ingredient |
| Salvage | Ballistic braid | 1 × 1 | 0.41 | 2 | Load straps and heavy plate backing |
| Salvage | Matched die | 2 × 1 | 1.28 | 1 | Frame tooling and armour dies |
| Salvage | Delay crystal | 1 × 1 | 0.13 | 2 | Optics and generator controls |
| Salvage | Dry rotor | 2 × 2 | 2.75 | 1 | High-output generator and press drive |
| Salvage | Cold cathode | 2 × 1 | 0.38 | 1 | Sterile hood and night optics |
| Salvage | Hardened slide | 3 × 1 | 2.80 | 1 | Tool carriage and lift assembly |
| Salvage | Vacuum flask | 1 × 2 | 0.82 | 1 | Optical coating and sterile lines |
| Salvage | Cable snips | 1 × 1 | 0.24 | 1 | Reusable tool / Facilities |
| Salvage | Curved awl | 1 × 1 | 0.22 | 1 | Reusable tool / Facilities |
| Salvage | Needle meter | 1 × 2 | 0.70 | 1 | Reusable tool / Facilities |
| Salvage | Sail shears | 2 × 1 | 0.41 | 1 | Reusable tool / Facilities |
| Salvage | Rivet setter | 1 × 2 | 1.10 | 1 | Reusable tool / Facilities |
| Salvage | Dispensing scale | 2 × 1 | 0.52 | 1 | Reusable tool / Facilities |
| Salvage | Locking forceps | 1 × 1 | 0.14 | 1 | Reusable tool / Facilities |
| Salvage | Slide gauge | 1 × 1 | 0.26 | 1 | Reusable tool / Facilities |
| Salvage | Frame mandrel | 2 × 1 | 1.30 | 1 | Reusable tool / Facilities |
| Salvage | Lens spanner | 1 × 1 | 0.19 | 1 | Reusable tool / Facilities |
| Salvage | Steel shuttle | 1 × 1 | 0.28 | 2 | Canvas feed and aramid seams |
| Salvage | Bench vice | 2 × 1 | 2.20 | 1 | Permanent mounting for a bench |
| Keys | Radio shop key | 1 × 1 | 0.045 | 1 | Highcross C02 / Pocket radios and clocks |
| Keys | Photo lab key | 1 × 1 | 0.045 | 1 | Highcross E13 / Photo lab |
| Keys | Payments key | 1 × 1 | 0.045 | 1 | Highcross C04 / Licence payments |
| Keys | Rescue key | 1 × 1 | 0.045 | 1 | Blackpine G03 / Quarry rescue |
| Keys | Test records key | 1 × 1 | 0.045 | 1 | Blackpine F05 / Test records |
| Keys | Security key | 1 × 1 | 0.045 | 1 | Blackpine F04 / Plant security |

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

# Inside Dead Current

In Highcross, search the ground floor of the Tenants’ Union for the travel case, or go upstairs at Outpatients to the blood bank. In Blackpine Works, the timber scales have survey records above the weigh floor and the dormitories have bunks for the garrison.

The [original floor book](tools/studio-rs/src/rooms/addresses.rs), [Highcross directory](tools/studio-rs/src/highcross/addresses.rs) and [Blackpine leases](tools/studio-rs/src/blackpine/tenants.rs) give each of the 589 floors across the five building kits a purpose, two uses and a plan. Eight plan families control how people cross the room. Thirty-four uses supply the furniture, finishes, light and search points. Shells repeat across the districts. Upstairs rooms can change tenants, trade or use completely.

| District | Enterable buildings | Floors | Entrances | Breakable panes | Indoor searches | Upstairs |
|---|---:|---:|---:|---:|---:|---:|
| [Highcross](design/maps/highcross/README.md) | 105 | 170 | 274 | 244 | 878 | 130 |
| [Blackpine Works](design/maps/blackpine/README.md) | 84 | 103 | 254 | 166 | 671 | 38 |
| **Subtotal excluding production halls** | **189** | **273** | **528** | **410** | **1,549** | **168** |

Upstairs searches count towards indoor searches. Blackpine has another 15 production halls with 100 entrances and 45 search points. Including those halls, the active atlas covers 204 enterable buildings, 288 floors and 628 entrances. A raid stocks a selection of the possible locations.

## Blackpine Works

The [Blackpine field guide](design/maps/blackpine/README.md#field-guide) covers all 103 floors and 15 production halls. Visit C01 for civilian gun work or cross the cordon for the military optics benches at F01. The table counts the smaller buildings separately from the halls. A Rasp can cross 88 of the 100 hall openings.

## Highcross

Open the [Highcross field guide](design/maps/highcross/README.md#field-guide) and choose **Plan & floors**. Select an address, then a level. **See inside** opens the view at the arrow. The 170 views use the same building and floor numbers as the [camera list](design/maps/highcross/floors.txt). The letters run from A at North Steps to F at the Heat Works. A03-2 is the radio enthusiast’s room, two flights up in the night nurse’s maisonette.

## Retired building kits for reuse

Use the codes in the [offline floor guide](tools/interiors/README.md). The first letter is the district and the number after the dash counts from 1 at street level. These are room references, separate from the public atlas pin IDs.

| Building type | Buildings | Example room | What to look for |
|---|---:|---|---|
| House | 12 | Y58-1 · Foreman's family house | Box TV facing a sofa, stacked hi-fi, kitchen range, breakfast table and personal effects |
| Terraced house | 6 | M26-1 · Shared reception | A common living room, record table, cooker and sideboard |
| Studio flat | 4 | M23-1 · Courtyard flat | Small kitchen, TV corner, books and travel case |
| Hotel | 5 | Y08-1 · Travellers' lounge | Reception, mail slots, luggage and a coffee counter below three different upper floors |
| Convenience store | 12 | M36-1 · Discount supermarket | Dry goods, a chilled aisle, freezers, checkout and a dispatch area |
| Restaurant | 16 | B18-1 · Pie shop | Hot food counter, hood, fridge, seats and provisions |
| Diner | 12 | B02-1 · Fish fry counter | Fish counter, coffee machine, booths, jukebox and a courier bag |
| Launderette | 13 | M45-1 · Industrial linen | Machines, folding counters, laundry bags and a dispatch desk |
| Video store | 6 | M66-1 · Video returns | VHS drop, rental shelves, CRT wall and cash drawer |
| Arcade | 12 | M01-1 · Championship hall | Paired games, change desk, stacked monitors and a snack bar |
| Bookshop | 14 | Y01-1 · Secondhand rail books | Reading seats, files and a bookseller's PC below a bookbinder's studio |
| Library | 1 | M14-1 · Public stacks | Book runs, a filing wall, reader terminals and local history upstairs |
| Post office | 8 | Y10-1 · Telex parcels | Hand trucks, sorting desks, mail slots, radio and courier bags |
| Relay hall | 1 | M20-1 · Trunk switchboard | Operator island, banks of relays, filing cabinets and the exchange log |
| Pharmacy | 14 | M16-1 · Walk-in surgery | Dispensary, treatment beds, privacy screens, wheelchair and medical trolleys |
| Church | 1 | M27-2 · Aid hall | Screened bunks, two aid points and a wash station above the refuge |
| Garage | 18 | Y05-1 · Coach repair and estimates | Hoist, compressor and service trolley beside the estimates office |
| Workshop | 24 | Y13-1 · Spindle line | Lathes, drill presses, workbenches, parts storage and an armourer's tin |
| Warehouse | 29 | Y16-1 · Cable dispatch | Racks, shipping desks, parts bench, pallet jack and strapped freight |
| Lumber mill | 5 | Y48-1 · Rough timber | Sawhorses, lathe, tools, service kit and outgoing stock |
| Weighbridge | 1 | Y20-1 · Weigh tickets | Ticket counter, shortwave set, twin-floppy PCs and steel files |

### How a room plays

- To find gear, follow the work someone did. Try the till, tool bench, dispatch desk, luggage stand, treatment trolley or an individual shelf. A search has a physical position and a separate place to stand. The floor guide shows both. Unused wall length earns no automatic row of cases.
- A clear window pane admits a sightline and a round. A shot can break more than one pane along the same path. A melee strike breaks the first one in reach. The noise can alert nearby AI. Broken glass stays broken for that raid, including for a joining player. Frames and sills still block movement. The 191 boarded openings stay closed.
- The 1980s hardware includes Type 86 twin-floppy computers, box televisions, tape returns, shortwave sets, photocopiers and relay cabinets. The [print shop](tools/interior-prints.cjs) supplies 48 original designs for 985 wall prints. The [room rules](tools/studio-rs/src/rooms) choose the signs, notices and colours by use.
- A narrow threshold can stop a Rasp. A Night Operator can still follow through a high enough opening. A larger pursuer can try another entrance or approach from outside. A doorway does not stop a shot through the gap.

### Space and movement

The [stair guide](design/maps/circulation/index.html) pairs the native view of each multistorey building with plans of its furnished floors. Start at [Outpatients](design/maps/circulation/index.html#HB01) for the hospital return, [Public Records](design/maps/circulation/index.html#HC03) for a stair that divides and [Furnace Control](design/maps/circulation/index.html#PB01) for the open well. All 68 buildings use [address-specific flights](tools/studio-rs/src/stairs/schedule.rs). The 27 lift shafts have closed doors. Use the stairs to change floors.

The player is 72 cm across. The [walking test](tests/field-clearance.cpp) starts at an entrance or landing and uses the movement solver on a 15 cm grid. With the doors open it reached all 11,805 sampled floor bays in the two active districts. Of those, 10,624 had a route at least 1.10 m across. The tightest sampled routes measured 90.1 cm in Highcross and 90.4 cm in Blackpine. The [stair test](tests/field-stairs.cpp) walks every route up and back with healthy and injured players, including both upper branches in Public Records and Works Canteen. It also visits all 168 upstairs searches. Across the centre and both edges of the walking lane, 11,553 samples passed the movement and 2.30 m headroom checks.

Living Horrors use [individual standing heights and turning radii](src/horror-space.hpp). A route reserves space for the walking pose through the whole turn. This conservative choice can rule out a passage an animal might squeeze through sideways. The same clearance applies to a rush, forced displacement and landing. [Animated contact](src/horror-contact.hpp) limits a reaching limb at solid surfaces. Ordinary patrols require a clear first stride. A luggage ambush needs space for the Porter in the same room as the bag. If no safe position exists the bag remains searchable.

A [leap over a low wall or fence](TRAVERSAL.md#ai-choices) needs room for the full body from takeoff to landing. Every doorway and shutter is excluded from the flight path, even when open. A Horror that cannot walk through an entrance still has to find another way in.

### Which doors work as cover?

The [floor guides](tools/interiors/README.md) label every playable entrance with a letter. The native survey moves each body along a straight line from 1.36 m outside to 1.36 m inside with all gates open. A player can cross all 1,105 entrances. These figures describe the immediate crossing. A pursuer still has to find a route there.

| District | Player | Night Operator | Toll Collector | No Horror crossed |
|---|---:|---:|---:|---:|
| Switchyard | 218 | 145 | 80 | 73 |
| Breakwater | 185 | 128 | 68 | 57 |
| Meridian Ward | 174 | 20 | 13 | 154 |
| Highcross | 274 | 127 | 77 | 147 |
| Blackpine Works | 254 | 169 | 116 | 85 |
| **Total** | **1,105** | **589** | **352** | **516** |

The Collector fits a subset of the Operator’s entrances. The widest building opening measures 2.28 m. All four ordinary Hollow types are wider. Take the Transhipment warehouse at Y18. Entrance C is 2.15 m across. A Rasp stops outside, a Night Operator can follow you in, and a Toll Collector needs to try A, B or D. At Y69 the fourth opening faces deep water. Only three doors lead to walkable approaches.

The [clearance tests](tests/horror-clearance.cpp), [Highcross survey](tests/highcross.cpp) and [Blackpine survey](tests/blackpine.cpp) cover the 1,105 entrances, partial shutters, low headers, alternate routes, deployment, patrols and actual animated vertices. The [window tests](tests/field-windows.cpp) fire through each clear opening from both directions and check the surrounding masonry, break event and network state. These checks sample movement and poses. Tight fights, moving crowds and ragdolls still benefit from playtesting.

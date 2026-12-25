# Raider wardrobe

Press **W** at the safehouse to dress your current raider. To change another raider, press **R**, move to their card and press **W**. Saving a look returns you to the card. **Enter** on the card selects that raider. You can also open the wardrobe from deployment and debrief.

The five raiders share a collection. Each has a separate saved outfit. Night Freight and Floodline are available from the start. Each successful extraction adds one missing piece from the other four collections until you have all 60. Each remaining piece has an equal place in the draw. Collection labels describe the set and have no effect on the odds. Press **W** at a successful debrief to preview your find. A death, a trade or taking equipment off leaves the collection and saved colours intact.

## Try a look

| Control | What happens |
|---|---|
| Up or down | Select a slot on the left. |
| Left or right | Try another style. Original restores that slot's raider design. |
| C | Cycle the selected piece through its factory colour and nine dyes. |
| F | Try the matching ten-piece collection. On Original this restores the whole original outfit. |
| Tab | Cycle through **My kit**, **Try all gear** and **Clothes only**. The first view uses your actual equipment. The other two are for fitting. |
| Drag or A and D | Rotate the model. |
| Wheel or Z | Focus on a slot or return to the full outfit. |
| Backspace | Revert to the saved look. |
| Enter or Esc | Save or cancel. Locked previews cannot be saved. **Remove locked** restores just the unowned slots to their saved choices. |

For a quick headwear check, select the Floodline coat and set the hat slot to Original on Wire Runner. Choose **Clothes only** to see the storm hood. Switch to a Waybill cap to lower the hood. Try all gear and the helmet replaces the cap. Return to **Clothes only** to see the cap again.

## What appears in a raid

Your coat sets the sleeves from shoulder to cuff, including the fabric, dye, folds and trim you see in first person. The jacket shows through the open front. Set **Coat** to **Original** to wear the jacket sleeves. With both slots on **Original**, each raider wears their own colours.

A helmet always takes priority. The selected hat disappears and any hood folds behind the neck. Without a helmet, a hat also lowers the hood. With neither worn, a hooded outfit raises its hood. The Circuit hood is a hood in the hat slot. Mire Runner's original hat follows the same rules as a selected hat. A Visor shows its face shield. Removing it restores the saved headwear.

The gear screen controls the physical helmet, armour, rig, bag and their attachments. A helmet, armour or rig style appears only while the corresponding gear is equipped. A style has no armour value, durability, weight, inventory space or resale value. The ordinary loss rules still apply to carried gear. The preview controls never change the loadout.

## Catalogue

| Slot | Night Freight | Floodline | Civic Patrol | Relay Crew | Kiln Shift | Ghost Circuit |
|---|---|---|---|---|---|---|
| Hat or hood | Waybill cap | Watch beanie | Patrol peak | Aerial cap | Stoker wrap | Circuit hood |
| Helmet | Haul shell | Salvage dome | Riot guard | Radio helm | Foundry helm | Ghost shell |
| Goggles | Road glare | Dive glass | Crowd shield | Scan band | Arc lenses | Phase visor |
| Mask | Half filter | Twin intake | Grid respirator | Vocoder | Dust trap | Blank face |
| Jacket | Dispatch bomber | Float jacket | Duty tunic | Patch jacket | Weld leathers | Vector jacket |
| Coat | Split duster | Storm slicker | Watch overcoat | Relay mantle | Heat shroud | Razor tails |
| Body armour | Transit plates | Buoyancy shell | Riot cuirass | Relay housing | Slag plates | Ceramic scales |
| Rig | Parcel sling | Rescue straps | Patrol belt | Line harness | Tool webbing | Covert rig |
| Boots | Yard stompers | Waders | Patrol boots | Cable climbers | Steel toes | Silent tread |
| Trousers | Cargo fatigues | Oilskins | Dress stripe | Splice cargos | Forge canvas | Night weave |

## Shared playtests

Solo saves use the existing `DC17` profile. [Profile I/O](src/profile.cpp) writes an optional `WR01` section when the collection or an outfit changes. Older profiles begin with the two starter sets. A new build is required to read profiles with a wardrobe section. Back up development profiles before opening them with older builds.

The native multiplayer host saves the wardrobe separately from the guest's session equipment. The client remembers a [guest key](src/wardrobe-save.hpp) for the resolved server address and port. Reconnect from the same local profile to that host to retrieve the wardrobe. Another simultaneous client with the same key has a temporary wardrobe. Changing hosts, losing the key or removing the host save breaks that association. Solo, browser and multiplayer profiles are separate.

## Adding content

[The catalogue](src/wardrobe.hpp) assigns stable codes to slots and collections. Keep codes fixed when changing names. The low four bits of a saved choice identify the collection and the high four identify its colour. Ownership uses one mask per collection. An individual piece and a whole set have distinct grant IDs. A repeated grant leaves the collection unchanged.

- Mark new free sets as `Starter` or `Extraction`. A `Grant` collection stays out of both pools.
- Keep grants on the authority. `Action::Dress` only requests a look for an owned selection outside a raid. A client cannot issue a grant through that message.
- Current keys identify guests in trusted private playtests. They cannot establish purchase ownership. Any future store needs authenticated accounts, purchase verification and a durable entitlement record before invoking the grant path. The current game has no checkout, currency purchase or payment service.

## Checks

Run `ctest --test-dir build/raids -R '^(wardrobe|ragdoll-physics|undertide|traversal)$' --output-on-failure` after building. [The browser test](tools/site/wardrobe.spec.cjs) saves a recoloured outfit, rejects a locked preview, reloads the page, dresses a second raider and deploys.

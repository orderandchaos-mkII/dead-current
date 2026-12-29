# Character editor

Press **W** at the safehouse or deployment screen to edit your [character](captures/roster.webp). On the raid report, **W** also previews your latest clothing drop. **R** opens the voice row with your saved outfit.

Choose a face, hair, voice and clothing independently. Pick a collar, arm detail, utility item and back tool to finish the outfit. For example, you can wear the Tram scarf with a Split duster, the field radio and a pair of climbing poles. Your choices survive death.

## Controls

| Input | Action |
|---|---|
| Up / Down | Move between rows. You can also click a row. |
| Left / Right | Browse choices in the active row. |
| Tab in Outerwear | Switch between jackets and coats. Choosing a piece replaces the other cut. |
| U | Remove the hat, lower any hood and take off goggles and mask. |
| C | Cycle the selected collection piece's colour, or click a swatch. |
| F | Try the collection using the current jacket or coat cut. |
| Drag or A / D | Rotate the model. Back tool starts with a rear view. |
| Wheel or Z | Switch between detail and full views. |
| 1–3 | Listen to your selected voice. In Voice, Tab changes the cue and the bracket keys cycle available lines. |
| Backspace | Restore your saved choices. |
| Enter / Esc | Save / leave without saving. |

The Face and Hair detail views temporarily hide head coverings. Check the full view with **Z** or use **U** to take them off. Select **Shaved** for no hair and **None** in Collar to remove the neck wrap. The Trousers and Boots detail views show the legs on their own so you can see under long coats.

The coat or jacket controls the shoulders, sleeves and cuffs in the editor, on your in-raid model and around the first-person weapon. Arm fittings sit at the wrist or upper arm. The Tram prosthesis changes only the right forearm.

## Equipped gear

Use **Gear + Stash** at home or **Tab** in a raid. Hover over your inventory portrait to check both sides of the model. Other players can see your actual equipment, including transfers made during a raid.

- Shell and Visor helmets hide hats and fold hoods. Without a helmet a hat still folds the hood. Choose **Garment hood** to raise a hood supplied by your clothing, or **None** to keep it down.
- Weave and Carapace sit over your outerwear. A Web rig has its own belt and shoulder straps on clothing. It clips to either type of armour as a shorter magazine panel.
- Satchel, Courier, Survey and Hauler each have their own model. A cosmetic back tool adds no cargo space.
- Other players see the [weapon in your hands](ARMOURY.md#handling) and its fittings as soon as you draw it. They can see when you raise the sights, change weapons or holster.

Protection, storage, weight, wear and loss on death come from inventory items. A saved style has no resale value. The chosen voice stays the same under a different mask or helmet, with the sound filtered to match the face covering.

## Collecting pieces

Night Freight and Floodline supply 14 starter pieces. Each successful extraction unlocks one new piece from the four remaining collections until all 42 are owned. Each collection contains seven pieces. A complete outfit uses six at a time because a jacket and a coat share one slot. The original character pieces and all ten colour choices are available immediately.

You can preview locked pieces. **Remove locked** restores the saved choice in those slots and leaves other changes in place. Death never removes a clothing unlock.

## Catalogue

| Slot | Night Freight | Floodline | Civic Patrol | Relay Crew | Kiln Shift | Ghost Circuit |
|---|---|---|---|---|---|---|
| Hat or hood | Waybill cap | Watch beanie | Patrol peak | Aerial cap | Stoker wrap | Circuit hood |
| Goggles | Road glare | Dive glass | Crowd shield | Scan band | Arc lenses | Phase visor |
| Mask | Half filter | Twin intake | Grid respirator | Vocoder | Dust trap | Blank face |
| Jacket | Dispatch bomber | Float jacket | Duty tunic | Patch jacket | Weld leathers | Vector jacket |
| Coat | Split duster | Storm slicker | Watch overcoat | Relay mantle | Heat shroud | Razor tails |
| Boots | Yard stompers | Waders | Patrol boots | Cable climbers | Steel toes | Silent tread |
| Trousers | Cargo fatigues | Oilskins | Dress stripe | Splice cargos | Forge canvas | Night weave |

## Shared playtests

[Profile I/O](src/profile.cpp) retains the `DC17` profile and writes an optional `WR02` wardrobe. A `WR01` save imports the active character's clothing, dyes, voice and clothing unlocks. When both outer layers were set, the coat wins. Saving drops the four inactive presets and retired equipment skins. The inventory, its equipped items and the sorting table remain separate. Back up a development profile before opening it with a different build.

Use the same game revision on every computer in a shared raid. The motion and storage packets now carry the active appearance and equipped model variants.

The native multiplayer host saves the wardrobe, [personal Horror kills, tolerance and residual scent](HUNTS.md) separately from the guest's session equipment. The client remembers a [guest key](src/wardrobe-save.hpp) for the resolved server address and port. Reconnect from the same local profile to that host to recover those records. The stash, purchased shelves and trader jobs reset on disconnect. Another simultaneous client with the same key has a temporary profile. Changing hosts, losing the key or removing the host save breaks that association. Solo, browser and multiplayer profiles are separate.

## Adding content

[The catalogue](src/wardrobe.hpp) preserves clothing item IDs. Helmet, armour and rig codes 1, 6 and 7 remain retired. The first seven choices use a low nibble for the piece and a high nibble for a collection dye. The remaining choices store face, hair, collar, utility, back tool and arm detail. Voice keeps its original profile byte. An individual item and a whole set have distinct grant IDs. A repeated grant leaves ownership unchanged.

- Mark new free sets as `Starter` or `Extraction`. A `Grant` collection stays out of both pools.
- Keep grants on the authority. `Action::Dress` only requests a look for an owned selection outside a raid. A client cannot issue a grant through that message.
- Current keys identify guests in trusted private playtests. They cannot establish purchase ownership. Any future store needs authenticated accounts, purchase verification and a durable entitlement record before invoking the grant path. The current game has no checkout, currency purchase or payment service.

## Checks

Run `ctest --test-dir build/raids -R '^(wardrobe|device|device-fit|ragdoll-physics|undertide|spoken-dialogue|traversal)$' --output-on-failure` after building. The native tests check sleeve visibility across all 96 combinations of collection outerwear and weapon frames, coat clearance in motion, equipment fit, grip positions and multiplayer updates. [The browser test](tools/site/wardrobe.spec.cjs) checks a locked preview, independent voice selection, uncovering and mixing accessories. It also checks for the saved Oxblood jacket in the first-person view after a reload and deployment.

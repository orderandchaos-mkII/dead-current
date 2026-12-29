# Hunting and using Horror parts

[Field guide](captures/horror-guide.webp) · [Kill breakdown](captures/ui/hunt-report.webp) · [Full stash sheet](captures/stash-items.webp) · [Field kit](captures/ui/dose-pack.webp) · [Mission proposals](design/progression/missions/README.md)

**A kill, a usable body and a safe return are three different outcomes.** A personal kill goes into the running tally even when a raider dies. The kit and the items inside it are still at risk until extraction.

Open the **Horror guide** to see kills by type, the two exclusive finds and how many you have. In a debrief with a Horror kill, press **H** to switch between the breakdown and your injuries. The killing blow belongs to the player who dealt it. Militia, rival raiders and other creatures can leave loot without giving you a kill. Appeasing the Choir and driving off the Undertide earn no kills. The Undertide withdraws and has no death event.

Solo saves keep the stash, extensions, kills and tolerance. In a [private hosted game](WARDROBE.md#shared-playtests), returning guests keep their kill record, tolerance, residual scent and wardrobe on the same host. Their equipment, shelves and trader progress last for that connection.

## Possible salvage

A body rolls for each species part and a shared **Nerve whorl** separately. You can find either part, both, only the whorl, all three or nothing. These are the chances on a fresh body with room to store the finds. The rightmost column is the chance that all three rolls fail. Equipment, carried luggage and ritual gifts are separate.

| Group | First | Second | Whorl | Both species parts | No parts |
| --- | ---: | ---: | ---: | ---: | ---: |
| Hollow forms | 55% | 20% | 8% | 11% | 33.12% |
| Roamers and Night Operator | 65% | 28% | 10% | 18.2% | 22.68% |
| The Choir | 75% | 35% | 14% | 26.25% | 13.98% |

| Type | First part | Effect | Second part | Effect |
| --- | --- | --- | --- | --- |
| Rasp | Split jaw | Pace · 30 s | Rasp hock | Wind · 75 s |
| Venin | Venin gall | Clot · 40 s | Venin fang | Purge · 90 s |
| Halo | Halo eye | Sight · 75 s | Halo filament | Focus · 60 s |
| Canker | Sump mucus | Mend · 15 s | Canker bladder | Clot · 75 s |
| The Choir | Choir larynx | Mend · 40 s | Choir reed | Echo · 16 s |
| Night Operator | Operator cord | Focus · 75 s | Operator node | Heat · 30 s |
| The Listener | Listener horn | Echo · 8 s | Listener drum | Focus · 90 s |
| Relay Hart | Hart antler | Pace · 45 s | Hart heart | Wind · 120 s |
| Lost Property Man | Porter tendon | Strength · 180 s | Porter disc | Guard · 40 s |
| Night Bell | Bell clapper | Guard · 25 s | Bell yoke | Strength · 210 s |
| Transformer Moth | Moth wing | Heat · 20 s | Moth antenna | Sight · 120 s |
| Toll Collector | Collector thumb | Clot · 60 s | Toll gland | Pace · 60 s |
| The Negative | Negative lens | Echo · 12 s | Negative petal | Heat · 35 s |
| Kiln Ox | Kiln rib | Guard · 30 s | Kiln lung | Wind · 90 s |

A Nerve whorl gives **Focus for 45 s**. It can also turn up in a hidden cache. It never identifies a species. The 28 exclusive parts stay out of general cache rolls.

## Risk a dose

During a raid, select a part in your kit and choose **Eat**, use its context menu or bind a ready slot. One unit leaves the stack. The host rolls once. A rejected dose grants no benefit and leaves no new scent. Existing doses keep their original timers. The raider doubles over for 2.8 seconds. They lower the weapon, pull their mask clear with one hand and keep it aside for both heaves. They press it back into place before taking hold of the weapon again. A helmet guard hinges up and closes afterwards. The helmet and goggles stay on. No gear moves in your inventory and protection stays the same. Bare-faced raiders just brace themselves.

The first heave carries farther than the second. Nearby enemies can investigate. The spray and stain are cosmetic. Stains disappear after 48 seconds.

| [Raider view](captures/ui/rejection-first.webp) | [Nearby observer](captures/ui/rejection-third.webp) |
| --- | --- |
| ![The left hand holds the mask clear on the second heave](captures/ui/rejection-first.webp) | ![A nearby raider sees the same mask, lowered weapon and pool on the concrete](captures/ui/rejection-third.webp) |

The first attempt has **25% rejection**. Each three attempts reduce future risk by one percentage point. Successful and rejected doses both count. A blocked action spends nothing and teaches nothing. Tolerance persists across raids.

| Previous attempts | 0–2 | 3–5 | 15 | 30 | 45 | 60 | 66 and up |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Rejection | 25% | 24% | 20% | 15% | 10% | 5% | **3%** |

Different effects can coexist. Leave 2.8 seconds between attempts. An active effect cannot be refreshed by eating another part. The HUD shows the two shortest active timers. Open the field kit for the complete list, the current risk and any delayed scent.

### Treat wounds under pressure

- **Mend** restores two points per second to injured tissue. A disabled limb still needs treatment. Fractures and open wounds remain.
- **Clot** pauses bleeding and prevents new bleeds. Treat existing wounds during the pause. For 20 seconds afterwards untreated or new wounds bleed twice as fast. Another Clot dose is unavailable during this rebound.
- **Purge** clears venom and prevents a fresh poisoning during the effect.
- **Guard** absorbs 20% of qualifying direct damage. It gives no relief from bleeding, falls, exertion or the Choir's song.

### Carry a haul

**Strength** raises the limit from **60 to 120 kg** for three minutes with a Porter tendon or three and a half minutes with a Bell yoke. Movement uses half the carried mass. It adds no pockets or pack space. If the timer expires over 60 kg, the load stays with you. Walk slowly to safety or drop weight to regain sprint and jump. You can extract the haul, but you must be back under the normal limit before deploying again.

**Pace** adds 18% to foot speed. **Wind** halves sprint drain and improves normal stamina recovery. Starvation and dehydration still matter.

### Spot a threat

- **Focus** reduces weapon sway by 70%. Recoil and shot spread still matter.
- **Sight** adds magnification with iron sights. A fitted optic keeps its own magnification.
- [**Heat**](captures/ui/heat.webp) brings exposed bodies out of the dark. A wall still hides someone.
- [**Echo**](captures/ui/echo.webp) briefly shows the last positions of up to four nearby moving hostiles through a thin obstruction. A pulse arrives every four seconds. Each picture freezes and fades in about 1.3 seconds. A still enemy or one over 16 m away leaves no mark.

## The price follows you

A kept dose starts to seep out after about **20 seconds**. More doses make the trail stronger. Running releases scent faster. Rain washes it away outdoors. A creature downwind has a better chance of picking it up. Walls reduce the range. A hunter investigates an old position on the same level. It can lose you. The trail can tip a visible target choice, but it cannot identify you through a wall for an attack.

Each kept part also leaves one persistent trace, up to three. In a later raid that weaker scent builds with the same delay. Spend at least a minute in a raid with no kept dose and finish without abandoning to lose one trace. Permanent tolerance stays.

## Stash extensions

At the safehouse, open **Gear + Stash** and select the [stash header](captures/ui/stash-extensions.webp). The starting grid has 160 cells. Buy 16 cells for 600 CR and a further 16 for 1,600 CR. Three existing [trader jobs](design/progression/CONTRACTS.md) add 64 more. Home visit and Darkroom pay 16 each and Heavy lift pays 32. These rewards stack in either order up to **256 cells**.

## Checking the balance

[Actual drop table](src/gear.hpp) · [Durations](src/specimens.hpp) · [Digestion and scent](src/metabolism.cpp) · [Kill and storage tests](tests/hunts.cpp) · [Dose tests](tests/metabolism.cpp) · [Opening survey and fieldwork proposals](design/progression/missions/README.md)

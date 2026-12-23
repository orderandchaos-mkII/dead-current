# Dead Current · Triage

The first question in a firefight is “Can I keep moving?” A red leg or an empty arm answers that faster than the sum of seven health values. Press **X** for the cause, exact condition and treatment. The simulation keeps running.

## Reading the field display

The runner faces the player. Your left arm appears on the right of the silhouette. Read each region from the bottom up. The solid fill falls as that part takes damage.

| Appearance | Meaning |
| --- | --- |
| Cyan | Above three quarters, with no bleeding or break |
| Amber | At or below three quarters, a light bleed or a fracture |
| Red | At or below one quarter, or a heavy bleed |
| Empty red outline | Disabled |

The most urgent state wins within each region. A bandage can stop the bleeding while the low fill still shows the damage. Colour gives urgency, fill gives remaining capacity. **X** distinguishes injuries of similar severity. No injury names, leader lines or health numerals accumulate during combat.

The arc beside the lungs tracks stamina. Food and water sit below the sightline. The compass gives a bearing for callouts. The lower right groups charge, reserves and the active weapon. Hip fire uses three short arcs around a clear centre. They disappear on aiming in. The instrument artwork is built from original contours in [raid-hud.cpp](../../src/raid-hud.cpp), drawn in the ordinary UI batch after the scene, ink and camera effects.

## Design references

| Reference | Decision for Dead Current |
| --- | --- |
| [Marathon UI interview](https://www.pcgamer.com/games/fps/marathon-ui-designer-declares-himself-the-fontslop-merchant-and-promises-bungie-will-never-remove-the-sauce-from-the-ui/) and [Bungie's feedback changes](https://www.bungie.net/7/en/news/article/marathon_update_1_3_0) | Give the instruments a recognisable silhouette. Reserve detailed explanations for the screen where the player can act on them. |
| [ARC Raiders on enemy feedback](https://www.gamesradar.com/games/battle-royale/arc-raiders-studio-founder-is-an-enemy-health-bar-hater-saying-they-turn-games-into-an-excel-sheet-and-immersion-is-better-than-answers-served-on-a-silver-platter/) | Let the Hollow occupy the frame. Leave its face and gait readable without an enemy bar. |
| [Call of Duty's HUD layouts](https://www.callofduty.com/blog/2024/10/call-of-duty-black-ops-6-accessibility-updates-features) | Keep aiming, interaction and hit confirmation central. Move persistent information into stable corners. |
| [Unreal Tournament GOTY manual](https://www.mogelpower.de/manuals/Unreal_Tournament_Game_of_the_Year_Edition_Manual_Englisch.pdf#page=9) | The body graphic located equipment and hits. Our version ties fill directly to seven independently simulated regions. |
| [DOOM Eternal](https://slayersclub.bethesda.net/en-US/news/doom-eternal-custom-huds) and [DOOM: The Dark Ages](https://slayersclub.bethesda.net/en-US/news/doom-the-dark-ages-accessibility-guide) | Test the display against both a white lightning flash and an unpowered room. Dark contours preserve the small type. |
| [Dead Space creator interview](https://arstechnica.com/video/watch/dead-space-creator-glen-schofield-extended-interview/) and [Dino Ignacio on UI](https://inventinginteractive.com/2013/07/10/interview-dino-ignacio-dead-space/) | Let the weapon carry its own charge readout. Keep reserves visible when hands and recoil obscure it. |
| [Borderlands 2 manual](https://shared.fastly.steamstatic.com/store_item_assets/steam/apps/49520/manuals/BL2_PC_Long_ENG_ManInt_081712_HighRes.pdf#page=5) | Save long names and item comparisons for inspection. Keep the field signal brief. |
| [Deus Ex manual](https://download.deusexnetwork.com/1327/DeusEx-Manual.pdf#page=4) | Show location and severity together. Losing a vital region can end a raid while the rest of the body is healthy. |
| [Radio-Electronics, December 1983](https://www.worldradiohistory.com/Archive-Radio-Electronics/80s/1983/Radio-Electronics-1983-12.pdf#page=66) | Thin illuminated indicators, smoked outlines and short scales give the display its period character. |

## Checks

The [FPS display study by Peacocke et al.](https://www.csit.carleton.ca/~rteather/pdfs/Entertainment-Computing-HUDS.pdf) found benefits to explicit health readouts in its tasks. Keep the exact values one key away. Following [Xbox accessibility guidance on redundant cues](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/103), test fill and empty outlines independently of hue. Distinguishing a break from a bleed still requires the medical screen.

[Health tests](../../tests/health.cpp) exercise the seven regions, isolated injuries, severity precedence, depleted outlines, pickup and aiming. For a visual pass, compare the same pose in rain, a blackout and a lightning flash. Check the hands during a reload and the compass on a narrow viewport. The [field guide](../../INJURIES.md) describes the underlying rules.

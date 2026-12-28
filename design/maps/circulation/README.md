# Dead Current · Stairs, lifts and landings

[Open the interactive study](index.html) · [Compare the stair types](index.html#notes) · [Lift cars and shafts](index.html#lifts) · [Escalators and ramps](index.html#travel)

At [Outpatients](index.html#HB01) the public stair is visible beside reception. The first flight ends at a broad turn on the way to the blood bank. At [Furnace Control](index.html#PB01) a steel stair wraps three sides of the well on the way to the metallurgy lab. In the [boilerman’s cottage](index.html#HA10) a single timber flight suits the short trip upstairs.

Choose a building to see the native game view, its furnished floors and a comparison with the old stair. Where a building has more than two floors the selector moves the pair of plans up the building. Solid dots mark search points and open dots show where to stand. Click a photo or drawing to enlarge it. The plans, photographs and measurements work offline. Each address also keeps its original architectural brief, including suggestions for future routes.

![Outpatients in game and the furnished plans of reception and the blood bank](outpatients.webp)

## What changed

| Playable districts | Highcross | Blackpine Works | Both |
|---|---:|---:|---:|
| Buildings with stairs | 50 | 18 | 68 |
| Floor changes | 65 | 19 | 84 |
| Furnished levels in those buildings | 115 | 37 | 152 |
| Closed lift shafts and hoists | 23 | 4 | 27 |
| Climbs above 50° before | 32 | 8 | 40 |
| Climbs above 50° now | 0 | 0 | 0 |
| Upstairs supply and contract markers | 130 | 38 | 168 |

- **Placement.** Every earlier stair sat 1.50 m from two perpendicular exterior walls. Each [address](../../../tools/studio-rs/src/stairs/schedule.rs) now reserves its own position, orientation, use, flight width and form before room fitting. The [plans](../../../tools/studio-rs/src/stairs/plan.rs) give two private straight flights, 11 straight stairs with intermediate landings, 17 quarter turns, 20 enclosed returns, seven open returns, nine three-sided stairs and two divided stairs.
- **Proportions.** The original 2.16 × 2.36 m well gave each 1.03 m strip just 1.48 m of run. The tallest storeys at [Medical Stores](index.html#HB13), [Parcel Exchange](index.html#HD01), [Vault Intake](index.html#HC10) and [Valve Store](index.html#HF05) were among the worst. Pitches ranged from 46.7° to 61.4°. The new flights have 156–196 mm rises, 250–300 mm goings and pitches of 27.5–38.1°. Width between rails is 1.10–1.80 m and landings are 1.30–2.00 m deep.
- **Movement.** The old 880 mm turn gave the centre of a 720 mm player just 200 mm of freedom, including 40 mm tolerance. On the 2 m landing at Outpatients the same player has 1.28 m before any tolerance. The [movement solver](../../../src/stairs.cpp) supports the player on each flight and landing and keeps them inside the rails.
- **Foot placement.** A [controlled seven-step experiment](https://pmc.ncbi.nlm.nih.gov/articles/PMC7739576/) found smaller goings slowed walking and increased foot overhang. The smallest going tested was 175 mm. Forty-four of the old climbs fell below that value. A [UK evidence review](https://assets.publishing.service.gov.uk/media/6900a48684b816d72cb9aa56/Evidence_to_support_potential_changes_to_Approved_Document_K_guidance_on_domestic_stairs.pdf) also reports more favourable user ratings as going increases. These findings explain the visual cue. They do not measure player performance.

## Which form goes where

These dimensions come from the rebuilt floors. Width is between rails. The rectangle includes landings and 100 mm either side of each lane for rails and hands. Add walls and structure. An L or U can leave usable floor or an open void inside its bounding rectangle.

| Address and route | Form and use | Risers on the first climb | Rise / going | Clear width | Reserved rectangle |
|---|---|---:|---:|---:|---:|
| [H A10 · Boilerman’s cottage](index.html#HA10) | Straight private flight along the hall | 16 | 196 / 250 mm | 1.10 m | 1.30 × 6.35 m |
| [H A03 · Night nurse’s maisonette](index.html#HA03) | Return around a lightwell serving three homes | 10 + 10 | 162 / 290 mm | 1.50 m | 4.90 × 6.01 m |
| [H A01 · Tenants’ Union](index.html#HA01) | Quarter turn from reception towards the waiting area | 12 + 12 | 160 / 300 mm | 1.60 m | 6.90 × 6.90 m |
| [H B01 · Outpatients](index.html#HB01) | Wide enclosed return beside the passenger lobby | 11 + 11 | 161 / 300 mm | 1.80 m | 4.10 × 7.00 m |
| [H C03 · Public Records](index.html#HC03) | Centre flight splits to two public galleries | 12 + 12 per route | 160 / 300 mm | 1.80 m per arm | 6.20 × 7.30 m |
| [H D06 · Railway Hotel](index.html#HD06) | Enclosed stair stacked beside the lift | 10 + 10 | 167 / 290 mm | 1.70 m | 3.90 × 6.41 m |
| [H E01 · Market Hall](index.html#HE01) | Two straight flights to the traders’ office | 11 + 11 | 161 / 285 mm | 1.55 m | 1.75 × 10.95 m |
| [P B01 · Furnace Control](index.html#PB01) | Three sides around a void beside the lab walk | 9 + 9 + 9 | 168 / 285 mm | 1.60 m | 5.88 × 5.88 m |
| [P H01 · Barracks One](index.html#PH01) | Wide return from boot room to dormitory aisle | 10 + 10 | 162 / 290 mm | 1.80 m | 4.10 × 6.61 m |
| [P H02 · Barracks Two](index.html#PH02) | Straight run past a yard window to duty stores | 10 + 10 | 162 / 290 mm | 1.75 m | 1.95 × 11.07 m |

A **corner** earns its place when an enclosed end stair serves several corridors, has daylight on an outside wall and leads straight to a side exit. A **second route** earns its place when the kitchen, yard crew, porters or residents used it for a different purpose. Two wings meeting on one shared landing provide the same point of failure. An open public stair and a separate protected stair serve different roles. [UK guidance on offices and shops](https://www.gov.uk/government/publications/fire-safety-risk-assessment-offices-and-shops/fire-safety-risk-assessment-offices-and-shops-accessible) explains the distinction.

For an **external stair**, give the landing supports, bracing, an upper door recessed clear of the turn, drainage and a credible discharge into the yard. Keep it away from vehicle reversing space. For **winders**, check going on the line people walk. Use them sparingly inside older homes. A **spiral** winds around a centre post, a **helical** stair can wrap an open centre. Reserve such geometry for an exceptional building or maintenance access. A ladder or alternating tread needs a different climbing action. Ordinary crew routes deserve ordinary stairs. See [Approved Document K §§1.25–1.33](https://assets.publishing.service.gov.uk/government/uploads/system/uploads/attachment_data/file/996860/Approved_Document_K.pdf#page=21) and the [US industrial distinction between routine and special access](https://www.osha.gov/laws-regs/regulations/standardnumber/1910/1910.25).

## Sizing from the actual floors

Use modern English guidance for plausible proportions in a fictional 1991 setting. This study does not establish historic code compliance, fire capacity or structural adequacy.

1. Measure finished floor to finished floor. In the [district format](../../../src/trial-data.hpp) the first walkable floor starts 60 mm above base. A nominal 3.60 m storey therefore needs 3.54 m on the first climb and 3.60 m thereafter.
2. Choose a stair class and divide the rise into an integer number of equal risers. For ordinary public access try 150–170 mm rise and 280–300 mm going. Use a private stair only within a single dwelling. Check that twice the rise plus the going falls between 550 and 700 mm. See [Approved Document K, table 1.1 and §§1.11–1.23](https://assets.publishing.service.gov.uk/government/uploads/system/uploads/attachment_data/file/996860/Approved_Document_K.pdf#page=15).
3. Count the upper landing as the final tread. At Outpatients, 3,540 / 22 gives 160.91 mm per riser. Eleven risers per flight give ten separate 300 mm goings, a 3.00 m run and a 28.2° pitch between noses. The older mesh includes a final flush strip. The [eye-level comparison](index.html#HB01) keeps those conventions separate.
4. Reserve the stair and clear landing before walls and furniture. Allow 2.30 m headroom in the blockout measured vertically above the pitch line, checking the lowest beam and upper slab. At a 2 m landing and 1.80 m clear width two 720 mm actors have 360 mm spare across the flight. Test the actual collider on rotated approaches.
5. If the required flights do not fit, change the plan. Move a partition, extend the shell, give the building a projecting stair tower or let a gallery occupy the open part of a tall hall. Avoid inventing a whole upper slab when only the dispatcher needs an office.

## Other ways between levels

| Application | Scale and layout | Dead Current decision |
|---|---|---|
| Passenger lift | A compact example has 1.10 × 1.40 m inside, 0.80 m door and a 1.50 m square approach. [Approved Document M, §§3.28–3.34](https://assets.publishing.service.gov.uk/media/66f6c5eec71e42688b65ee11/ADM__V2_with_2024_amendments.pdf#page=39) | Allow a wider playable door and a queue recess at the hotel and civic hall. Make the lift visible from the main stair. |
| Healthcare lift | General 2.00 × 1.40 m, trolley 1.40 × 2.40 m, bed 1.80 × 2.70 m. The latter two have 1.40 m clear openings in [NHS HTM 08-02, chapter 4](https://www.england.nhs.uk/wp-content/uploads/2021/05/Lifts.pdf#page=24). | Public car at Outpatients. Follow the trolley all the way from the ambulance door to surgery at Burns Centre. A bed lift needs a ward to serve. |
| Freight | A specific [2,000 kg through lift](https://www.kone.co.uk/Images/KONE_TranSys_DX_Visual_Options-brochure_UK_tcm45-86413.pdf#page=10) uses a 1.50 × 2.60 m car, 1.30 m doors and 2.39 × 3.22 m clear shaft. The drawing assumes a 2.40 m car, LF1 ceiling, speed at most 1 m/s, 4.10 m overhead and 1.25 m pit. | Align receiving and storage on opposite sides of the shaft. Model the pit and roof projection. For food between kitchen and club, use a [small service lift](https://www.stannahlifts.co.uk/news/faq-service-lifts-dumbwaiters). |
| Escalator | At 30°, a 3.54 m retail rise takes about 10.85 m between supports. Allow another 2.50 m beyond each end in this example. A 1.00 m step occupies a machine about 1.55 m wide. [Retail drawing](https://www.kone.hr/hr/Images/planning-guide-travelmaster-110_tcm122-18111.pdf#page=2) | Skip it at Market Hall. Its only upper destination is an office. The plausible candidate is a future passenger link at West Ticket Concourse. |
| Ramp and moving walk | At 1 in 20, a 450 mm entrance rise takes 9 m of slope. For 3.54 m, that becomes 70.8 m before landings. [Approved Document M, table 1](https://assets.publishing.service.gov.uk/media/66f6c5eec71e42688b65ee11/ADM__V2_with_2024_amendments.pdf#page=21) | Grade the plaza where possible. Fold a pedestrian ramp along a loading wall. Save a moving walk for a much longer level interchange. |

**The station is a design opportunity.** H D03 has one playable floor. Its 18 × 36 m footprint is close to the [elevated railway](../../../tools/studio-rs/src/highcross/rail.rs). Using the 9.55 m deck datum as an illustrative rise, a [30° transit escalator](https://www.kone.fi/Images/brochure-kone-transitmaster-140_tcm36-18186.pdf#page=12) needs roughly 22.82 m of support span. With 6 m clear each end, reserve about 34.82 m across two levels. A ticket barrier at the foot raises that estimate to at least 36.82 m. Let the machine climb out to a bridge to preserve space in the ticket hall. Set the platform height, check the viaduct, provide a lift and two-way stair, then size the queue space. [Network Rail’s circulation manual](https://www.networkrail.co.uk/wp-content/uploads/2022/11/Vertical-Circulation.pdf) and [capacity guidance, table 3.10](https://www.networkrail.co.uk/wp-content/uploads/2023/12/NR-GN-CIV-100-03-Station-Capacity-Planning-guidance.pdf#page=66) separate equipment choice from clearance for crowds.

## Patterns worth carrying into the art

- [Park Hill, Sheffield](https://historicengland.org.uk/listing/the-list/list-entry/1246881) puts vertical connections at neighbourhood junctions. Let a short gallery lead to several doors. In Highcross use faded stair letters, a pram recess, concrete parapets and one lit landing window to identify home from the yard.
- [Lloyd’s, London](https://rshp.com/projects/office/lloyds-of-london/) separates the visible public interior from towers carrying services and stairs. Put the civic stair in a memorable volume. Place the archive lift and maintenance route at the edge. The facade should reveal both.
- [Fiddler’s Ferry Power Station](https://historicengland.org.uk/listing/the-list/list-entry/1478905) links administration and services with a bridge and gives plant its own working levels. In Blackpine, bracket landings off real columns, route pipes clear of heads and place a steel walk where the operator could inspect something.
- Let sound identify the route. A muted office door, an echo in a concrete return and a ringing open steel walk say different things about the next room. Give a powered lift a relay click, travel sound moving between floors and a short delay before the doors part. For a blackout use a closed car entrance with a legible stair route.

## Playable routes and verification

1. The [room solver](../../../tools/studio-rs/src/wfc_solver.rs) reserves the [flights, landings](../../../tools/studio-rs/src/stairs/build.rs) and [lift bays](../../../tools/studio-rs/src/stairs/lift.rs) across the stack. Wall openings, furnishings and shelf positions use those reservations. [Stock placement](../../../tools/studio-rs/src/stock.rs) keeps the interaction position separate from the item or container. Five ground-floor candidates were lost and two upstairs searches were added. The atlas now has 1,687 possible searches.
2. The [district export](../../../tools/studio-rs/src/game_export.rs) supplies the run geometry to the native game, browser game and guides. Visual treads and handrails, slab openings, [movement](../../../src/stairs.cpp), [vault exclusions](../../../src/traversal.cpp) and [footstep material](../../../src/rooms.cpp) all use the new stairs. Lifts have fixed doors and no passenger travel. The ticket hall has no second playable destination for an escalator.
3. The [geometry tests](../../../tools/studio-rs/src/stairs/tests.rs) check the plans. The [walk test](../../../tests/field-stairs.cpp) takes both routes where a stair divides, travels each stair up and back with and without a leg injury and visits all 168 upper searches. It also samples the centre and both sides of each flight and landing at intervals of at most 150 mm. All 11,553 samples allowed movement with clearance to 2.30 m above the pitch line. The [room test](../../../tests/field-clearance.cpp) samples each floor separately, including the approaches to the stairs.
4. The two field guides draw the exported runs in each room. The [atlas](../../../docs/atlas/index.html) links searches to their own building and shows both arrivals where a stair divides. The [illustrated comparison](index.html) keeps the old positions and uses the live exports for the furnished plans. The eye-level drawings use the [standing eye](../../../src/game.hpp) and [unzoomed focal scale](../../../src/render.cpp) with simplified walls. The photographs come from the native game.

## Rebuild the guide

Use the current, two-district release build in `build/raids` with `district-survey` and the refreshed atlas. The image pass needs native graphics and `cwebp`. The browser check uses the Playwright installation under `tools/site`.

```sh
node design/maps/circulation/floors.cjs
node design/maps/circulation/views.cjs
node design/maps/circulation/survey.cjs --update --browser
node design/maps/circulation/views.cjs --check --standalone
```

The last command makes `build/raids/Stairs.html` with the pictures embedded. To check existing work without refreshing it, run the floor and view scripts with `--check` and the survey with `--browser`. Keep the pink comparison plans tied to the original corner positions.

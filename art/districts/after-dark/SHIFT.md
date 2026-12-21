# The night shift

These are the current design sources for Dead Current. Open a **study** to see the painted brief. The **street** and **inside** links open actual Ultra frames from the playable maps. The [first colour keys](PROMPTS.md) and [early landmark sheets](WORKS.md) document earlier versions.

[![Tide Chapel concept painting](carillon.png)](carillon.png)

The question for each street was what somebody did here on the night the relay went silent. Start outside with the load, the passenger or the signal. Follow it through the door. The lights should tell you which part of the building still works.

The four full paintings use the ink and print palette of our [Floodline](../../campaign/floodline.png) and [Airwaves](../../campaign/airwaves.png) covers. The nine three-panel studies started from text. All thirteen were made with the built-in image generator. The models, camera positions and lighting are authored in the [district builder](../../../tools/studio-rs/src/mesh_builder.rs). We use the paintings for design and colour. We check dimensions, access and gameplay in the world itself.

| [Pine Lodge](vacancy.png) | [Cold Bunker](cold-room.png) | [Charcoal retort](ember.png) |
| --- | --- | --- |
| [![Capsule motel](vacancy.png)](vacancy.png) | [![Refrigerated refuge](cold-room.png)](cold-room.png) | [![Retort under the viaduct](ember.png)](ember.png) |

## Switchyard

| Landmark | Study | In game | What to look for |
| --- | --- | --- | --- |
| [Switch House](../../../docs/atlas/index.html#map?district=Y&pin=Y01) | [routing](auto-routing.png) | [Street](../../../docs/atlas/views/Y-front0.webp) · [Inside](../../../docs/atlas/views/Y-inside0.webp) | Signal heads over the door echo the illuminated track diagram on the operator’s desk. |
| [Parcel Depot](../../../docs/atlas/index.html#map?district=Y&pin=Y02) | [routing](auto-routing.png) | [Street](../../../docs/atlas/views/Y-front1.webp) · [Inside](../../../docs/atlas/views/Y-inside1.webp) | The sorting belt passes through a scanner. The van bays belong to the parcel depot. |
| [Canal Warehouse](../../../docs/atlas/index.html#map?district=Y&pin=Y03) | [routing](auto-routing.png) | [Street](../../../docs/atlas/views/Y-front2.webp) · [Inside](../../../docs/atlas/views/Y-inside2.webp) | A projecting lifting beam serves the waterside store. The dispatch terminal faces the working aisle. |
| [Spindle Works](../../../docs/atlas/index.html#map?district=Y&pin=Y04) | [mills](auto-mills.png) | [Street](../../../docs/atlas/views/Y-front3.webp) · [Inside](../../../docs/atlas/views/Y-inside3.webp) | High windows light the upstairs ring frames. Keep the bobbins, drives and service aisles together on the spinning floor. |
| [Relay 09](../../../docs/atlas/index.html#map?district=Y&pin=Y05) | [industry](auto-industry.png) | [Street](../../../docs/atlas/views/Y-front4.webp) · [Inside](../../../docs/atlas/views/Y-inside4.webp) | Dishes break the roofline above a bench of patch cords and a green scope. |
| [Pump House](../../../docs/atlas/index.html#map?district=Y&pin=Y06) | [industry](auto-industry.png) | [Street](../../../docs/atlas/views/Y-front5.webp) · [Inside](../../../docs/atlas/views/Y-inside5.webp) | Tank and pipe runs lead back to a level display and handwheel. |
| [Tithe Barn](../../../docs/atlas/index.html#map?district=Y&pin=Y07) | [industry](auto-industry.png) | [Street](../../../docs/atlas/views/Y-front6.webp) · [Inside](../../../docs/atlas/views/Y-inside6.webp) | A pair of hoppers and a grain sampler explain what the farm delivers here. |
| [Weighbridge](../../../docs/atlas/index.html#map?district=Y&pin=Y08) | [freight](auto-freight.png) | [Street](../../../docs/atlas/views/Y-front7.webp) · [Inside](../../../docs/atlas/views/Y-room4.webp) | The office looks across the deck. A driver can read the weight without getting out. |

The [west siding](../../../docs/atlas/views/Y-track.webp) is a transfer point between a wagon and a parallel road bay. The gantry spans both. The box uses [20-foot freight dimensions](https://www.hapag-lloyd.com/content/dam/website/downloads/pdf/17038_Update_Container_Specification_engl_sRGB.pdf#page=4) and the spreader meets the [four top corner fittings](https://wiki.unece.org/spaces/TransportSustainableCTUCode/pages/23101982/3%2BTransfer%2Bby%2Blifting). The [weighbridge](../../../docs/atlas/views/Y-works.webp) borrows the 15 × 3.35 m footprint from [UK steel deck specifications](https://www.averyweigh-tronix.com/en-gb/wp-content/uploads/sites/2/2021/11/bridgemont-bms_spec_uk500291.pdf). The [charcoal retort](../../../docs/atlas/views/Y-kiln.webp) takes its loading door and flue from a [working retort](https://www.local-devon-biochar-charcoal.co.uk/wp-content/uploads/2015/08/Learning-pack-14.4MB.pdf#page=19).

Spindle Works uses three frames with 156 spindles each. The [machine table](https://www.gutenberg.org/files/38301/38301-h/images/i155.jpg) gives the frame size at a 3¼-inch gauge. [Mill plans](https://www.gutenberg.org/files/57586/57586-h/57586-h.htm) and a [surviving spinning mill](https://historicengland.org.uk/listing/the-list/list-entry/1384527) guided the floor layout and window rhythm. The powered controls are a fictional retrofit.

## Breakwater

| Landmark | Study | In game | What to look for |
| --- | --- | --- | --- |
| [Cold Store 7](../../../docs/atlas/index.html#map?district=B&pin=B01) | [tide](auto-tide.png) | [Street](../../../docs/atlas/views/B-front0.webp) · [Inside](../../../docs/atlas/views/B-inside0.webp) | The high condenser rack vents outside. Inside, pressure dials and a compressor panel share the service wall. |
| [Sounding Pier](../../../docs/atlas/index.html#map?district=B&pin=B02) | [tide](auto-tide.png) | [Street](../../../docs/atlas/views/B-front1.webp) · [Inside](../../../docs/atlas/views/B-inside1.webp) | The radar clears the parapet. A paper chart unrolls beneath the depth display. |
| [Bonded Stores](../../../docs/atlas/index.html#map?district=B&pin=B03) | [quay](auto-quay.png) | [Street](../../../docs/atlas/views/B-front2.webp) · [Inside](../../../docs/atlas/views/B-inside2.webp) | A customs sign identifies the store. Water levels are recorded inside and read off a staff at the quay. |
| [North Ice](../../../docs/atlas/index.html#map?district=B&pin=B04) | [tide](auto-tide.png) | [Street](../../../docs/atlas/views/B-front3.webp) · [Inside](../../../docs/atlas/views/B-inside3.webp) | A rounded insulated canopy shelters the collection bays. Inside, two cold dispensers feed the tubs. |
| [Net Shed](../../../docs/atlas/index.html#map?district=B&pin=B05) | [tide](auto-tide.png) | [Street](../../../docs/atlas/views/B-front4.webp) · [Inside](../../../docs/atlas/views/B-inside4.webp) | A suspended net drops between two roller assemblies over a catch tray. |
| [Saw Mill](../../../docs/atlas/index.html#map?district=B&pin=B06) | [mills](auto-mills.png) | [Street](../../../docs/atlas/views/B-front5.webp) · [Inside](../../../docs/atlas/views/B-inside5.webp) | Follow the guarded saw bed to the extraction duct and cyclone. |
| [Ferry Shed](../../../docs/atlas/index.html#map?district=B&pin=B07) | [quay](auto-quay.png) | [Street](../../../docs/atlas/views/B-front6.webp) · [Inside](../../../docs/atlas/views/B-inside6.webp) | A hoist serves the work bay. Banded lifebuoys hang on a rescue board. |
| [Drain Works](../../../docs/atlas/index.html#map?district=B&pin=B08) | [quay](auto-quay.png) | [Street](../../../docs/atlas/views/B-front7.webp) · [Inside](../../../docs/atlas/views/B-room8.webp) | Ventilators and intake louvres distinguish the plant. Five bars report sump levels. |
| [Red Sluice](../../../docs/atlas/index.html#map?district=B&pin=B09) | [quay](auto-quay.png) | [Street](../../../docs/atlas/views/B-front8.webp) · [Inside](../../../docs/atlas/views/B-room10.webp) | The [gate pair](../../../docs/atlas/views/B-quay.webp) stands in the outfall. The wheel and status screen stay in the control house. |

The harbour separates tide measurement from flow control. Compare the [tide staff](https://journals.lib.unb.ca/index.php/ihr/article/download/27821/1882520576/1882520823#page=4) with the location of the [gate gear on a sluice](https://historicengland.org.uk/listing/the-list/list-entry/1392608). The mill’s [saw guard](https://www.hse.gov.uk/woodworking/ripsaw.htm) sits over the cutting line.

## Meridian Ward

| Landmark | Study | In game | What to look for |
| --- | --- | --- | --- |
| [Meridian Exchange](../../../docs/atlas/index.html#map?district=M&pin=M01) | [streets](auto-streets.png) | [Street](../../../docs/atlas/views/M-front0.webp) · [Inside](../../../docs/atlas/views/M-inside0.webp) | A hooded tape island and switchboard break the sightline across the exchange. Look back from the [operator’s chair](../../../docs/atlas/views/M-reverse.webp). |
| [Night Press](../../../docs/atlas/index.html#map?district=M&pin=M02) | [broadcast](auto-broadcast.png) | [Street](../../../docs/atlas/views/M-front1.webp) · [Inside](../../../docs/atlas/views/M-inside1.webp) | A pink dispatch sign faces the street. Feed rollers and a control screen identify the press line. |
| [East Arcade](../../../docs/atlas/index.html#map?district=M&pin=M03) | [broadcast](auto-broadcast.png) | [Street](../../../docs/atlas/views/M-front2.webp) · [Inside](../../../docs/atlas/views/M-inside2.webp) | The curved marquee carries the two cabinet colours outside. Vortex and Vector have distinct attract screens. |
| [Hi Fi Service](../../../docs/atlas/index.html#map?district=M&pin=M04) | [broadcast](auto-broadcast.png) | [Street](../../../docs/atlas/views/M-front3.webp) · [Inside](../../../docs/atlas/views/M-inside3.webp) | The amber level meters above the workshop repeat the signal on the test bench. |
| [Tide Chapel](../../../docs/atlas/index.html#map?district=M&pin=M05) | [carillon](carillon.png) | [Street](../../../docs/atlas/views/M-front4.webp) · [Inside](../../../docs/atlas/views/M-inside4.webp) | Concrete fins frame the resonator. The last voice plays back inside and its trace runs across the garden glass. |
| [Cold Bunker](../../../docs/atlas/index.html#map?district=M&pin=M06) | [cold room](cold-room.png) | [Street](../../../docs/atlas/views/M-front5.webp) · [Inside](../../../docs/atlas/views/M-inside5.webp) | Nested pressure ribs lead to the numbered cold rooms. The red light identifies the live door. |
| [Pine Lodge](../../../docs/atlas/index.html#map?district=M&pin=M07) | [vacancy](vacancy.png) | [Street](../../../docs/atlas/views/M-front6.webp) · [Inside](../../../docs/atlas/views/M-inside6.webp) | A neon pine marks a bank of sleeping pods. Room 03 has a magnetic card waiting in the dispenser. |

## Return Array

[Three phases of the portal](auto-passage.png) · [Station and lift studies](auto-streets.png)

| Charging | Open |
| --- | --- |
| [![Keep clear of the red ring](../../../captures/routes/switchyard-charging.png)](../../../captures/routes/switchyard-charging.png) | [![Jump between the coils](../../../captures/routes/switchyard-leaving.png)](../../../captures/routes/switchyard-leaving.png) |

The two projector heads define the crossing plane. A wide pad lets you defend the station while your portal forms. The red core hurts anyone who gets too close. Leave the pad and the arc collapses. After four seconds, jump through the turquoise opening to get out. The lift uses the same sequence in a smaller space.

## Generation briefs

The shared direction precedes each individual scene brief. These are production notes. The table above records the decisions taken in the game.

### Cover paintings

<details>
<summary>Shared direction</summary>

A new location edition of DEAD CURRENT key art. Repaint the two supplied Dead Current cover paintings as a wide, single continuous full bleed environment, in their EXACT printing technique. Retain the thick expressive pools of Indian ink, torn flecks of dry brush, fine tapering diagonal hatch cuts biting into shadows, misregistered grain of ink over paper, electric rose against blue-black with a tiny hit of poisoned mint. Replace every character, all architecture and the composition entirely. No figures, no lettering unless specified, no frame, no collage. Adult 1980s sci-fi noir comic cover meets exceptional hand-painted cel animation from 1988. Heavy designed shapes; let quiet areas of ink breathe. Imagine a future designed in 1986. Scary, beautiful, rain-soaked. Deep photographic staging and graphic silhouettes, a punch in the gut at thumbnail size. 16:9 horizontal.

</details>

<details>
<summary>Carillon</summary>

[Open the study](carillon.png)

TIDE CHAPEL. A place where you can still hear the voices of the dead. The signal from this cemetery has been broadcasting for forty years. Reaching it at blue hour. A small futuristic brutalist memorial building shaped like an enormous tuning fork sinking into the mud. Two tall asymmetrical transverse blades of aged bone-white pre-cast concrete lean towards each other as they rise from its flat roof. The black slit of sky between them contains a suspended bank of slender vertical platinum resonator pipes, lit blood pink from inside the cleft. These make a strange unearthly electronic carillon. The heavy low nave is a black-glass slab on a plinth between gravestones, dark ribs streaked by rain. Deep in its shadow a single open rectangular entrance, mint neon seeping across five wide wet steps. A pink horizontal band of broken audio waveform across its black side window. ZERO historical church features, no gable, no spire, no gothic forms, no fantasy or ornament.

Low human viewpoint on the cemetery path. A few huge leaning gravestones in pitch black cut into the foreground. The path bends through water and tufted black reeds, razor sharp reflections of the lit slit. Chapel at three quarters silhouetted on the middle right against an infinite cold violet floodplain. In the distance one frail line of pylons dissolves into the rain. Sliver of radioactive red afterglow under a bruised violet sky torn by squalls. The sick light on the pipes is the focus. Lonely, tragic, completely still.

</details>

<details>
<summary>Vacancy</summary>

[Open the study](vacancy.png)

PINE LODGE. A deserted self-service capsule motel at the last stop before the exclusion zone. The seductive, optimistic pop future of 1986 abandoned in the middle of a black pine forest. Two low storeys of streamlined retrofuturist Japanese sleeping cabins, a horizontal stack of eight projecting, gently chamfered bone-white enamel pods set into a dark petrol blue frame. One long smoked visor window per pod with inset venetian blind, one blind buckled, two lit a strange warm tangerine. Elegant silver flutes. A broad swept crimson aerofoil canopy projects far into the rain above the dark glass lobby. A single green CRT automatic check-in terminal is still offering a key in the empty forecourt. On its near corner one tall iconic freestanding enamel pylon with a giant simple graphic of three overlapping pink neon triangles forming a pine tree, underneath it one legible small hot pink neon word 'VACANCY'. Unmistakably advanced technology. NO rustic construction, no wood or cottages, no pitched roofs.

A human eye view walking along the wet roadside, looking diagonally towards the strip of light on the horizon. The sign burns through the black branches in the left foreground, its cracked, bleeding reflection stretching all the way across a flooded pothole almost to your feet. The motel recedes steeply into the blue shadows on the right. Massive black conifers loom over it, their crowns lost in a cold purple night sky. A strand of snapped bunting clings to the barrier. Behind the motel the pale silhouettes of trees dissolve in violet rain over the marsh. Empty, seductive, sinister. One great establishing shot. No parked vehicles. Let the eye rest in generous dark negative space.

</details>

<details>
<summary>Cold room</summary>

[Open the study](cold-room.png)

COLD BUNKER. A cryogenic emergency ward on the floodplain has just started waking its occupants. We see the exterior of a low submerged-looking slab of dark steel and brutalist concrete in the chalk-blue hour before dawn. A massive stepped, hexagonal entrance projects from the left, built from four nested pale ceramic armoured pressure ribs bevelled across the top corners, the sides sloping in at the shoulders. Inside it, the person-sized black automatic door is halfway open on a blinding mint-lit sterile passage. One blood-red emergency bar above. Red stencilled number '06' on the flank of the bright forward shell. A small black hand reader is freestanding beside the recess. Powerful frost-white console light in the windblown spindrift of escaping vapour rolling along the tarmac. The whole building is designed around this one hell of an opening. It's an irresistible trap.

To the right like two giant oxygen bottles, a pair of sweating opaque insulated cryogenic storage vessels, delicate service ladder, curved heads, heavy black hoses snaking into the wall, liquid icing up their feeds. Long dark radiator banks receding behind them. We have slipped through a tear in a barbed wire perimeter fence, ink-black wire framing the picture, a small overturned wheelchair abandoned in pools of water. Strong perspective at shoulder height, off-axis, a dramatic low silhouette to the architecture, sky hardly visible. The long pale twin shadows of the distant forest almost lost in the driving downpour. The moment before something moves. No fantasy, no modern hospital glass, no people or eyes.

</details>

<details>
<summary>Ember</summary>

[Open the study](ember.png)

SWITCHYARD. THE CHARCOAL WORKS. Hidden behind the railway clinic, one sinister piece of 1980s future technology is still eating wood in the rain. Tight view, seen at street level at three quarters from near the open gate. A blackened industrial charcoal retort. The whole unit stands on a scarred steel skid placed in a cracked concrete yard. Two large round horizontal retort drums side by side built into a single long squat rectangular body with chamfered corners clad in midnight petrol enamel. At the near end, two soot darkened circular insulated loading doors facing us, sealed by heavy vermilion locking beams and dogs, with one small inset slit of glowing coals in the separate firebox far below and between them. A pair of tall thin flues rise from the top at the rear and bleed smoke across the vacant sky. Small built-in console with a single green oscilloscope on the flank. A ghostly strip of hot magenta light spills from underneath a battered awning over the controls. Thin hot sparks blowing sideways in the wind. Convincing mass and working mechanical design, bold angular impact.

A heap of split alder and a dented steel skip in the near dark foreground. Abandoned brick mill and freight signal emerge from violet rain over the wall. Ragged power lines. A slender glow like the last spark in a cigarette catching on the ridges of black standing water. Exquisite pulp print with silhouettes melting into black and sharp cuts of pink and sea green. No characters, no text, no signage, no fantasy.

</details>

### Three-panel studies

<details>
<summary>Shared direction</summary>

Original art direction sheet for the extraction horror game DEAD CURRENT. 1986 CYBERPUNK. An automated British floodplain abandoned for decades after an impossible radio incident. Near future imagined in the 1980s, hand-painted science fiction animation backgrounds, crisp indigo ink contours, graphic flat gouache shadows, lush skies with deep violet storm clouds, black eclipsed sun rimmed in pink, pools of reflected turquoise and hot coral in rain-slick asphalt. Used technology: recessed high contrast CRT telemetry, ecru and petrol blue chamfered enamel covers with dark panel seams, orange mechanical joints, radiant pink horizontal optical readers in black slots, heavy neatly bundled cables. Give the machines unmistakable functional silhouettes at believable scale. Few strong luminous accents, no indiscriminate strips. Tense, quiet, windswept. Art-directed, graphic and uncluttered with striking perspective. No humans, weapons, franchise imagery, logos, captions or big symbols. Portrait 2:3 sheet of THREE separate edge-to-edge wide screen paintings in equal horizontal bands stacked vertically with hairline midnight dividers. Three full environments seen at eye level. No frames, diagrams, labels, interface or white space.

</details>

<details>
<summary>Freight</summary>

[Open the study](auto-freight.png)

TOP. Look diagonally along a single rail line with an empty concrete lorry bay immediately alongside it. Across BOTH lanes a huge ochre bridge crane, wide legs planted outside the two lanes. A sloping suspended control pod with black wraparound teal glass, catwalk and sensor bar, beside the overhead track. A single low skeletal railway wagon with proper wheels and two protruding buffers carrying ONE ribbed teal shipping container. Four vertical black suspension ropes lead from the overhead trolley to a rectangular orange lifting frame perfectly seated on the corners of the container. Four magenta lock lights and corner ID scanning optics. Show corrugated side and double end doors. No single hook. Red signal on a post.

MIDDLE. A low road weighbridge with a flush uninterrupted lorry deck, long dark worn steel plate with a black perimeter slot set into the wet yard. Looking along the tyre marks, little inset cyan alignment lamps at the sides. A pair of asymmetrical waist-to-head high wedge shaped axle scanner pylons flank the lane at one end, glowing red scan slit, control cobras. NO canopy overhead. One small 1980s weigh office set back to the left, shallow layered roof, chunky angled white sunshades, warm band of control room windows, one mint dot matrix weight display on the side facing the road.

BOTTOM. Inside the tiny office with a waist-high control desk against a big window overlooking that truck lane. Bulky deep cream CRT industrial terminal with a vivid green vector outline of a lorry and segmented axle load graph on its black curved screen. Rows of chunky orange and teal mechanical keys, horizontal dot matrix printout slit with concertina ticket paper, punched cards, coiled lead and a chunky orange emergency stop button. Ribbed cabinet, overhead task light. No floating holograms.

</details>

<details>
<summary>Mills</summary>

[Open the study](auto-mills.png)

TOP. Exterior of a solid two-storey red brick textile mill, long bands of high gridded factory windows, two chimney stacks and low roofline, retrofitted with new wave automated freight hardware. One vertical bay of loading shutters in a ribbed blue-green case with a yellow overhead loading arm, magenta optical reader and lit stack of indicators beside it. Short side canopy, chunky pipe run entering the wall, cool lamps and ground-level service doors. Absolutely no yarn, spools, spindles, or symbolic objects outside.

MIDDLE. The functioning spinning floor of that factory. Deep perspective looking down the aisle between long ranks of slim machines. Modernised ring-spinning frames. Two tiers of hundreds of little upright ivory spindles and neatly threaded yarn cops below a high creel full of aligned cream cylindrical roving packages. Tiny lights above each bank. Bold chamfered indigo and ivory drive housings on the ends of machines with amber vent grilles and green oscilloscope CRT displays on dark raised fascias. A coral inspection carriage rides a straight rail along the machine. Tall grid windows with cold dawn coming through and overhead cable trays. Clear walking aisles, textured floor, no big wheels.

BOTTOM. The neighbouring saw mill. A low heavy power saw with real steel feed rollers, a compact enveloping tangerine guard, a chunky metal dust hose rising up to the ceiling, a sensor with a very fine magenta cut-position line across a wooden plank. Worn off-white and blue motor cabinet with inset green controls. Clearly recognisable stacked timber sticks in the yard beyond, roof-mounted extraction cyclone visible through a high open industrial bay. No giant blades or logos.

</details>

<details>
<summary>Quay</summary>

[Open the study](auto-quay.png)

TOP. Breakwater, a brutalist concrete tidal outfall on a shipping basin. Two actual red steel lifting gates descend into dark tidal water at the quayside, on either side of a central concrete pier. Thick hydraulic struts and polished vertical lifting pistons run down to the gates. Two small angular crimson mechanical gearbox pods with inset turquoise gauge windows and ribbed black hoses. Yellow handrail along the platform. Unoccupied low glazed gatehouse behind them has one horizontal red alarm light. Rain rippling on oily black water.

MIDDLE. A bonded customs shed on the edge of the docks, huge corrugated sliding doors, chunky blue shipping scanner arch round a loading door with little white optical readers and a single magenta bar. A modest wall-mounted turquoise stepped LED water level indicator on one side and a striped staff dropping into the actual water. Amber clerestory glazing. Mooring ropes, chipped quayside, lonely tug lights offshore.

BOTTOM. Inside a ferry maintenance shed with battered pressure doors and stained concrete. Open bay with a short overhead monorail and a compact orange overhead trolley with hanging engine lifting chain just at the entrance. Stowed orange survival rings, ribbed breathing hoses, angular life support cabinet, recessed green control screen. Seen across the street is the dark Drain Works with blue industrial louvres and chunky ventilator cowls. Thin acid green work lights, warm caged lamp and hazard yellow floor stripes. No large decorative emblems.

</details>

<details>
<summary>Industry</summary>

[Open the study](auto-industry.png)

TOP. A cramped unmanned relay station interior in an abandoned switching yard. Heavy smoke blue ribbed walls, thick bundles of trunk cables passing through the ceiling neatly into two ecru and gunmetal 19 inch server cabinets. Small green vector oscilloscope, plugged patch board, gridded rose status lights, black handset, segmented amber analog indicators. A single cyan task light behind protective mesh. Real floor clearance. Cold humid tunnel light behind an open door.

MIDDLE. Underground pump gallery. Utility horror. Two big turquoise supply and return pipes with flanged elbows, gaskets and bolts connected to a compact orange valve actuator, a little red emergency handwheel, recessed mint flow readout on an angled enamel control pod, two amber warning blocks, metal floor grating. Dense deep aubergine industrial shadows, hard white work lights, pools of rust.

BOTTOM. In the outskirts, a timber grain receiving barn retrofitted in 1986 with an automatic grain sampling station and a metal feed tube. A ribbed weather shelter and angular ochre ticket reader beside a proper loading shutter, slender glowing cyan weighing sensors, magenta optical bar under the eave. Through a bay door, three small feed hoppers descending to a continuous metal auger with a narrow glowing terminal. Distant viaduct. Darkness broken only by the last pieces of working machinery. No gears, wheels, emblems or ornaments over the door.

</details>

<details>
<summary>Streets</summary>

[Open the study](auto-streets.png)

TOP. Meridian Ward. Head-on oblique view of a small derelict entertainment strip, optimistic consumer technology as imagined in 1986. A night bus stop with a glass windscreen, chunky ivory angled canopy, brightly lit pink rim, inset teal route diagram, glowing yellow stop number. The electric bus is long gone. Staggered rectangular shopfronts across the road. One aqua outlined marquee, luminous coral fin sign, a row of ticket machines and a dark printing office. Unfamiliar, specific street silhouette. No flying vehicles or holograms.

MIDDLE. A small municipal service lift set into the ground of a rain soaked freight yard. A single freestanding low rectangular concrete airlock headhouse, closed weathered dark shutter with two heavy vertical guide rails. A chunky ivory and blue chamfered steel frame, silver piston housings, mustard-and-black hazard markings on the threshold, roof winch cover, twin dark vent slots, thick ducting and tiny projecting reader with a pool of pink status light. Compact rescue call unit and a rectangular illuminated DEEP green down chevron over the door. Clearly the entrance to underground service tunnels.

BOTTOM. At the floodplain edge, an abandoned automated evacuation stop on a concrete platform. Two narrow tall chipped apricot steel antenna posts with a low illuminated sign bridge spanning between. Diagonal white alignment stripes and a circular embedded pressure pad painted on the wet ground under the gate, mint arrow strips, a recess of stubby emergency analog CRT controls and a horizontal red strobe on one side post. Credible emergency architecture. Old pines and the layered silhouette of the city in the background, one communication tower with a radio mast.

</details>

<details>
<summary>Routing</summary>

[Open the study](auto-routing.png)

TOP. Switch House in the British rail town of Switchyard. The staffed room in a corrugated industrial control hall. A run of duck-egg mechanical cabinets supports a luminous dark green track mimic board with branching paths, amber switch lamps, a row of settable toggle handles, beige waxed work lamp, a squat CRT and conduit rising to a slotted cable tray overhead. No tactical map or LED wall, worn hard physical controls.

MIDDLE. Interior of a parcel sorting warehouse. Thick beige scan portal with a bright red reading line cast on a taped, stamped cardboard box on the powered conveyor with a shallow steel roller conveyor returning from the high wall to a mesh cage. A stack of other parcels, hanging green cathode display, orange pneumatic belt drive. One strong central feature, running lights against cold concrete.

BOTTOM. Tiny warehouse by a British canal. Old industrial brick with a corrugated gable roof. A modernised canal-side loading shutter, weathered teal retractable weather seal, enclosed sheave block on an angular beam projecting above, row of yellow and black bumpers, numbered amber stencil on the left pillar. Rusty jib control under an enamel shelter. Night sky, deep storm purple. Wet slip with a mooring bollard and short dark reflections of a warm worker lamp.

</details>

<details>
<summary>Tide</summary>

[Open the study](auto-tide.png)

TOP. A dockside refrigerated warehouse seen at night. Blue-grey insulated concertina curtains around a square recessed loading door. A pink slash of light high above the entrance, blue spill from a freezer inside, heavy frost on the latch and twin large silver pipes lagged in banded insulation returning to a bank of square condenser fans on the roof. Teal wet concrete, rusty trucks out of focus.

MIDDLE. Sounding Pier, a dark hydrographic workshop on the quay, a waist-high rounded enamel-console echo sounder and paper chart recorder. Round olive green CRT with a glowing graticule depth trace of a V-shaped channel in cross section, with amber cursor and two knobs. Accordion paper trace curling over feed rollers. A blue cable coil holds the metal transducer next to the chart recorder, green locker and concrete columns beyond.

BOTTOM. Net Shed. Automated repair and hauling station for fishing nets. High clerestory windows with sea-green reflected starlight, tall battered orange and blue twin pinch roller stands with splined motors, suspended fishing mesh curtains in loose catenaries hanging neatly from an overhead travelling track to dry. Small yellow floats, two mallets, violet green nylon twine. Believable compact industrial space, eye level view.

</details>

<details>
<summary>Broadcast</summary>

[Open the study](auto-broadcast.png)

TOP. Night Press. A late-edition newspaper printing floor. An enormous ivory paper roll mounted perfectly straight between two orange winding towers, an exposed sheet running up and over a stack of offset rollers deep inside a petrol-blue ribbed cast machine, control plinth with analog registration marks and two rows of four colour keys. Black ink trails on the factory tiles, amber fluorescent work lights. A sharp red emergency strip under the hood.

MIDDLE. East Arcade in Meridian Ward. The exuberant optimistic futurism of a 1980s night street. Store corner with deeply recessed entrance flanked by glass reflecting lights, a stepped fluted turquoise, melon pink and ivory arched geometric marquee with one individual coral fin raised on the edge, three narrow light dashes above a row of token machines at the side. Bright energy and fun from an abruptly abandoned future. Small low-rise building, no decorative crowds.

BOTTOM. Hi Fi Service after hours in a converted workshop. A test rack of sleek black brushed-metal 1980s amplifiers with paired amber backlit VU needles, silver dials, paired speaker monitors with woofers and midrange cones, a reel of fine braided patch cables, one bright turquoise inspection oscilloscope. All neatly arranged on a long ivory test bench with a red under-shelf light. Cyan reflected in polished concrete floor, garage bay windows. No dwelling or furniture showroom.

</details>

<details>
<summary>Passage</summary>

[Open the study](auto-passage.png)

Three different angles and different moments of the same original emergency teleport station on the rain-wet quay. Unit is called the RETURN ARRAY. Its look is 1980s analogue electronics, survey instruments, radio waves and an unstable rip in the sky. Two sculpted chestnut-orange and ivory, heavy coil projectors, each slightly taller than a person on opposing sides of a circular steel apron. Each is a forward-canted forked pylon with an inset bank of tightly wound exposed copper bands and black fins around a bright glass vertical fluorescent discharge tube. A short control cabinet is integrated in the base of the closest pylon with a marine CRT charge gauge. Ribbed cables bolted into cable ducts in the asphalt. Slim black illuminated station name lightbox joining the pylons above head height. Identical pylons and black sign bridge in all three. On the ground, an inset circle of icy cyan and ivory approach lights on a seven metre diameter pad, a bright inner danger line in red dashes, clear strip of ground leading to the step-through. Wet reflections on the ground. No symbols floating in the air.

TOP: quiet before activation, from a couple of metres outside the circular pad. Show the whole machine. A background of black silhouettes of abandoned buildings and pine trees. Blue-green tiny beacons.

MIDDLE: from three metres away. A hot vermilion electrical arc is beginning to rip open an UPRIGHT gap in the air between the pylons. Broken red concentric arcs and inward sparks. The glass tubes glow hot red. Volatile and clearly dangerous. No floor vortex.

BOTTOM: close to the threshold, at eye level. Ready to cross. A person-sized vertical eye of shimmering aqua light, perfectly elliptical and taller than wide, floats between the machines a short distance above the floor. Mint-white rippling edge with razor fine concentric orbit lines and waveform ticks like a giant broadcast dial. Inside the aperture a luminous turquoise horizon surrounded by receding fading nested rings leading into a dark cobalt void like a glowing tunnel of analogue radio waves. Loose flecks streaming into the gap. Both pillars now show cool mint-white glass charge bars. Poignant, thrilling and inviting. Luminous colours reflect in the steel deck. No humans, text only on physical signage.

</details>

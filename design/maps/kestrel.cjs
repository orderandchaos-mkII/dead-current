// Kestrel. Survey in metres east and south, north up. Named points join
// explicitly. An altitude change (for example the ramp under the tracks)
// never creates a spurious turn at the point where ink lines overlap.
'use strict'
module.exports=({site,way,trail})=>{
  const road=(path,name,why)=>way('road',path,name,why)
  const car=(path,name,why)=>way('service',path,name,why)
  const dirt=(path,name,why)=>way('track',path,name,why)
  const walk=(...lines)=>lines.forEach(s=>trail(s))
  // The district began as a railhead. The lorry road crosses behind the
  // shunting throat, then runs south of the line past the pump canopy.
  way('rail','A0 head@122,30 156,49 180,75 link@195,109 207,146 arch@216,193 230,238 points@249,267 273,282 309,291 spur@361,294 c4@434,294 W2',
    'Freight main','A long approach bends around the refrigerated estate. Access to the bonded shed is under the ballast at the old signal arch.')
  road('curb@18,310 bail@70,318 south@140,322 forms@212,323 241,331 railRoad@271,349 301,359 pump@368,360 farGas@411,357 c6@431,355 W3',
    'Lorry road','The carriageway connects the scales, service station, bridge and dock. Keep the pass between the scales and the tracks open.')
  car('A0 47,43 snow@88,44 130,41 161,56 milk@177,90 milk2@180,141 belt@177,157 cold@155,157 front@81,153 48,155 gate@14,156',
    'Ice docks loop','Refrigerated vans queue at the back of the packing line. The wash area is lower than the cold rooms.')
  car('front bay@81,195 heel@84,249 court@86,288 bail','Bonded lane','Garages back onto the old west wall. The customs hall faces the loading court.')
  car('belt northBond@201,181 209,224 stamp@214,255 wheel@219,287 forms','Seals road','A weigh office at the yard protects the cage. The rolling shutter opens towards the short platform.')
  car('court lorry@144,290 wheel')
  car('gate iron@14,233 16,271 curb')
  dirt('cold 160,150 184,150 collar@211,158 228,158 241,140 bend@260,130 violet@311,117 pick@371,111 ret@439,104 c0@467,98 W0',
    'Old orchard','A service road passes below the rail embankment. The old relay feeds the frost plant and the canal warning lamps.')
  car('violet horn@286,96 275,66 pine@278,34 behind@328,27 401,25 dish@431,44 ret',
    'Signal road','Maintenance vans circle the dish. Keep road drainage off the transmitter earth mat.')
  car('bend mill@252,183 machine@259,235 266,254 switcher@281,275 317,282 pit@359,283 quay@430,282 461,272 cranes@465,230 c2@450,192 winder@447,154 451,131 ret',
    'Foundry yard','The two halls have an apron at the south end. Service doors open to the crane rail along the water.')
  car('violet red@309,142 office@367,144 coal@405,147 winder')
  car('coal cokes@399,206 join@397,258 quay')
  car('heel 70,276 42,276 25,266 iron')
  dirt('south square@140,359 garage@131,403 low@139,429 green@194,421 base@250,414 gas@292,393 334,389 back@394,390 425,386 c8@424,436 W4',
    'Old mill lane','The old carriage road bends behind the scale houses and the orchards. Cows once crossed it below the weighbridge.')
  car('curb 32,348 28,387 lower@21,430 68,440 ash@105,437 low','Shop row','The rear of the shop row opens into back-to-back courtyards. Open steps connect them to the allotments.')
  car('bail h1@53,352 43,381 h2@87,412 ash')
  car('h1 square apron@198,359 237,378 base')
  car('green 201,392 apron forms')
  dirt('A1 25,486 lane@68,462 orchard@140,459 loft@195,463 hook@254,461 273,464 285,443 fold@313,442 field@371,442 c8',
    'Stock road','The road serves a cattle pen and threshing floor. Field boundaries follow the old irrigation ditch down to the ash conveyor.')
  dirt('base hook 274,489 seat@281,522 land@364,524 c10@410,504 W5')
  dirt('low orchard')
  dirt('railRoad 266,375 gas')
  // Starting views. Follow the edge of a property, with a choice before
  // committing to the first auction floor or the open apron.
  walk('P0 75,99 ice@86,95 93,67 snow','P0 75,121 75,144 front',
       'P1 69,237 69,211 bay','P1 69,259 69,281 court',
       'P2 92,376 116,374 square','P2 92,398 h2',
       'T0 22,85 gate','T1 26,461 lower','head snow','ice 143,96 milk','ice 94,120 144,125 cold',
       'bay 132,188 northBond','northBond arch','stamp arch','stamp points','wheel points','lorry south',
       'link 223,89 247,61 pine','arch mill','machine points','switcher railRoad','spur pump','quay c4','quay c6',
       'mill red','pick office','behind horn','dish 464,65 c0',
       'c0 459,119 B0','c2 B1','c2 W1','c4 B2','c4 c6','c6 B3','c6 440,402 c8','c8 B4',
       'c8 414,476 c10','c10 B5','field land','hook loftWindow@228,514 144,505 lane','loft green',
       'railRoad base','pump gas','pump back','farGas back','apron garage','h2 garage','h2 lower')
  // Arrival at each room uses three independent portals in cadastral order.
  car('K0 379,100 pick')
  walk('K0 339,62 behind','K0 419,62 dish')
  car('K1 357,244 pit')
  walk('K1 357,162 office','K1 cokes')
  trail('K2 151,255 120,257 108,243 109,207 131,204 131,190 bay')
  car('K2 190,278 203,283 wheel')
  dirt('K2 190,221 northBond')
  walk('K4 350,479 field','K4 312,511 seat')
  dirt('K4 268,479 hook')
  // The apartment courts, dock feeders and clinic return are on the
  // eastern bank. Low strips of service housing line the station throat.
  way('rail','E2 c5@555,294 relay@592,289 630,277 687,275 under@745,286 tram@822,299 887,294 dockRail@916,287',
    'Siding fan','The main line ends at the dock. Walk along the luggage subway or expose yourself on the broad platform.')
  road('E3 c7@553,346 cut@599,334 645,324 over@701,324 775,340 fork@832,346 877,340 dockRd@919,334 ramp@963,334',
    'East bank road','Ambulances turn before the tank farm. Repair lorries use the back dock gate. Keep the view between the unloader and the station short.')
  dirt('E0 c1@542,97 579,91 quarry@636,89 671,103 lime@702,104 knot@732,98 turn@795,109 bulk@841,122 yard@924,132 955,124 952,55 A2',
    'Ballast ramp','Ferry traffic follows the high road. Stacked chalk bins hide the west side of the queue from the coal quay.')
  car('turn 808,76 795,36 yardN@856,28 906,28 929,40 A2','Pier loop','A freight boat takes the long ramp. Drivers return above the stone heaps, beyond the old station wall.')
  car('knot 682,138 663,162 end@666,201 frontSt@661,254 street@717,263 midSt@771,264 stop@839,263 eastSt@899,258 920,249 trunk@936,222 932,163 yard',
    'Exchange road','The outer line skirts the housing courts and serves the shops. The street under the station runs down to the quay.')
  car('c1 565,104 625,103 rust@652,126 652,161 pumpBay@626,179 595,190 c3@540,190 E1',
    'Pressure road','The settling tanks are reached from the gravel ramp. Close the handrail along the intake.')
  car('end park@708,180 flat@750,148 home@801,162 837,149 flat2@879,164 trunk')
  car('home meter@798,212 midSt')
  car('stop 856,222 847,176 flat2')
  car('trunk depot@967,258 969,306 ramp')
  car('eastSt dockRail dockRd southDock@918,355')
  car('c3 544,229 box@561,258 c5')
  car('over odd@728,386 741,449 admit@721,495 health@656,508 br@576,500 539,466 c9@515,431 E4',
    'Ward drive','The ambulance road goes around the earth cover. The rear ward has separate access above the intake.')
  dirt('c7 spire@528,382 c9 519,474 c11@488,503 E5',
    'Windlass road','A cart track follows the waterline to the raised steam pipe. Moorings and an overflow ledge run beneath it.')
  car('cut 570,366 hill@569,391 crest@628,379 bendE@690,378 odd')
  car('fork 775,374 tank@772,414 785,469 smith@796,516 slip@852,518 872,480 tire@880,416 line@872,370 southDock',
    'Shipyard','The slipways end in the floodway. Keep pump huts beside the valves. Separate the return of the crane from the queue of repair vans.')
  dirt('A3 908,504 slip','Sluice access','The flood gate has a service strip between the basin and floodway, with a separate stair under the dock wall.')
  walk('P3 900,98 868,94 bulk','P3 900,120 yard','P4 897,246 eastSt','P4 897,268 dockRail',
       'P5 890,361 line','P5 890,383 tire',
       'T2 967,83 yard','T3 956,483 960,390 ramp',
       'c1 D0','c3 D1','c5 D2','c7 D3','c9 D4','c11 D5',
       'c1 522,125 521,172 c3','c3 599,209 gateE@623,247 box','gateE frontSt','gateE end',
       'box 580,265 relay','relay cut','cut gateE','c5 c7','street under over','midSt tram fork','dockRail ramp',
       'lime rust','lime flat','bulk home','flat2 yard','park street','meter market@815,239 midSt','home market',
       'c11 br','hill spire','hill c9','health 644,451 landing@663,437 711,441 admit',
       'landing bendE','admit smith','odd tank','tire tank','line fork','stop tram')
  // Three faces of the bunker, the shop arcade and the wet intake.
  trail('K3 623,452 592,458 br')
  car('K3 crest')
  trail('K3 577,417 c9')
  walk('K5 704,212 end','K5 742,175 flat')
  car('K5 783,212 meter')
  trail('K6 521,147 c3')
  car('K6 557,110 c1')
  trail('K6 600,147 pumpBay')
  walk('C0 behind','C1 red','C2 machine','C3 farGas','C4 land','C5 lime',
       'C6 knot','C7 gateE','C8 odd','C9 health')
  way('board','boat c7')
  way('board','boat c9')
}

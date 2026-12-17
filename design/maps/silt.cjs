// Silt Marsh. Survey in metres east and south, north up. Mill above
// the weir, reclaimed fields up on the western terrace, fish offloaded at
// the mouth. The clinic and the tide gates share a short flood defence.
'use strict'
module.exports=({way,trail})=>{
  const road=(path,name,why)=>way('road',path,name,why)
  const car=(path,name,why)=>way('service',path,name,why)
  const dirt=(path,name,why)=>way('track',path,name,why)
  const pier=(path,name,why)=>way('board',path,name,why)
  const walk=(...lines)=>lines.forEach(s=>trail(s))

  road('A0 soot@75,66 128,90 black@167,109 207,118 stoke@227,141 251,185 tack@267,196 wheel@324,207 c4@353,219 W2',
    'Charcoal road','The kilns face the slope. Wagons load below the fires before the road falls away down to the intake.')
  car('soot scuttle@30,81 25,139 cinders@50,165 117,179 fang@158,178 195,168 stoke',
    'Ash row','The backs of the low houses open into the cart yard. Light the route by the three charcoal hoods on the rise.')
  car('black coals@127,120 peel@132,157 fang')
  dirt('black 179,78 lodges@226,42 265,35 lean@319,37 360,46 sap@387,70 door@437,84 grips@503,83 bloom@541,59 c0@568,49 W0',
    'Fell lane','Bunks and mess huts line the old upper coach route. A single climb to the charcoal spit passes through the bark yards.')
  dirt('stoke 255,120 rose@269,99 292,106 grove@352,112 365,97 sap','Orchard drive','A gravel drive loops around the fruit trees and the low porch. A walled lane leads towards the sluice.')
  car('grove inlet@360,153 drain@405,173 fan@470,178 turbine@514,165 547,147 c2@547,111 W1',
    'Drain works','The haul road stays above the flood line. Three double pipes point back down to the silted intake.')
  car('sap pail@383,122 inlet')
  car('grips pipes@498,126 turbine')
  dirt('tack 249,239 bus@254,275 ford@240,307 leaf@253,343 234,378 bier@212,429 226,448 last@244,464 c10@264,465 W5',
    'Funeral lane','The road serves the threshing floor and bends at the end of the long orchard. The hearse turns at the end of the church wall.')
  dirt('bus hands@180,243 huts@114,232 straw@60,236 26,254 ox@21,290 hay@47,318 barn@145,327 tail@193,326 ford',
    'Wagon track','A raised margin keeps carts away from the soft field. Two spurs serve the granary and feed store.')
  dirt('huts 125,206 fang')
  dirt('straw 48,202 cinders')
  car('A1 49,471 vicar@85,454 129,450 lane@159,466 183,471 last',
    'Parish road','Keep a dry spine between the old quay, cemetery and the net loft. The waterfront is almost at the level of high water.')
  car('vicar 60,447 yew@18,435 17,382 turn@47,369 wake@123,391 hush@168,407 bier')
  dirt('hay turn')
  dirt('barn 169,354 wake')
  dirt('bier 273,410 under@275,389 271,365 leaf')
  dirt('bus c6@280,313 W3')
  dirt('last 278,444 318,435 c8@335,379 W4')
  // The ruins occupy the old ridge. At the low bend the ladders are
  // staggered. Neither the procession path nor the boat bypasses a span.
  walk('P0 87,99 94,91 soot','P0 87,121 coals','P1 74,255 huts','P1 74,277 97,277 112,295 barn',
       'P2 82,407 wake','P2 82,429 vicar','T0 scuttle','T1 yew',
       'coals soot','coals blackTop@126,99 black','peel cinders','rose lodges','grove 360,78 lean',
       'lean door','c0 B0','c0 553,71 c2','c2 B1','pipes c2',
       'stoke inlet','drain wheel','tack inlet','turbine 507,184 429,188 c4',
       'c4 B2','c4 319,243 288,278 c6','wheel bus','hands stoke','c6 B3','c6 ford',
       'ford barn','tail leaf','c6 leaf','hush tail','hush lane','wake vicar',
       'leaf 286,358 302,367 c8','c8 B4','under last','c10 B5','lane 199,496 c10')
  dirt('S0 265,394 under')
  walk('S0 302,418 320,425 last','S0 302,369 leaf')
  car('S1 442,162 drain')
  walk('S1 442,94 door','S1 pipes')
  dirt('S2 169,281 145,282 145,257 165,252 hands')
  walk('S2 207,313 229,319 ford','S2 239,281 bus')
  trail('S4 274,73 rose')
  dirt('S4 321,104 grove')
  trail('S4 348,73 sap')

  // East side. The highway climbs behind the sluice. The canal and the
  // river meet below it. The hillside track past the mill stays dry.
  road('E2 c5@465,251 bridge@524,260 red@588,247 638,224 hill@674,218 713,230 knee@747,272 westEnd@801,294 HS@841,316 890,336 jetty@936,334',
    'High road','The original bus route crosses on stilts and rises towards the town. Traders set up between the pelican crossing and the ferry turn.')
  car('knee stand@754,226 787,206 keep@867,177 929,180 978,206 pier@983,277 967,312 jetty',
    'Coopers’ ring','Keep houses uphill of the harbour road. The loop connects the edge of the cliff to the low chandlery.')
  car('stand loop@812,247 tape@889,256 926,268 pier')
  car('westEnd loop 815,213 keep')
  car('HS 857,296 bell@916,301 jetty')
  car('bell tape sapper@903,205 keep')
  car('hill 707,191 bundle@748,167 saw@805,150 blade@867,134 mud@948,126 975,99 A2',
    'Timber road','Full loads use the eastern ramp. Split logs raft down from the north and come ashore below the counting house.')
  car('saw 845,155 929,168 mud')
  car('blade stack@868,76 890,39 ridge@869,35 bank@777,30 728,43 log@712,65 715,102 mill@732,123 bundle',
    'Mill ring','The ramp keeps the logging trucks above the saw pit. Separate the log deck from the potholed road to the gate.')
  dirt('E0 c1@693,56 700,39 735,18 bank')
  pier('E1 c3@655,102 683,105 mill','Boom head','The cable haul goes over the raft pass. Cross with a view down into the green water.')
  dirt('rafts@754,94 795,88 ash@845,89 stack')
  car('E5 c11@382,462 423,460 roll@463,448 519,463 553,450 inn@610,455 647,459 catchPier@701,451 gut@747,425 knife@825,404 867,410 919,382 rim@968,393',
    'South causeway','The bus stops facing the ticket window. The ice lorry carries fish along the top of the sea wall to the smokehouse.')
  car('gut 733,452 753,479 shed@813,486 keel@869,483 hatch@921,486 A3',
    'Landing road','A separate return lane leaves room for the packing line. Three piers project over the fishing reach.')
  car('knife 806,420 salt@785,448 shed')
  car('jetty 913,362 893,386 net@868,401 knife')
  dirt('E4 c9@456,397 491,378 548,371 rush@606,378 659,383 688,411 catchPier',
    'Levee','Maintenance trail on an old levee. The pillbox under the turn is dry for two hours at low water.')
  pier('E3 c7@383,313 heron@446,339 elbow@524,346 564,333 spill@601,321 642,314 tap@705,332',
    'Chain walk','A timber path rises above the pump outflow. The eel racks along it mark a fast turn away from the chain.')
  dirt('red cab@582,283 557,295 pipe@527,299 bench@484,285 c5')
  car('knee 713,284 guard@685,277 675,254 hill')
  walk('P3 885,79 stack','P3 885,101 874,118 blade',
       'P4 916,237 sapper','P4 916,259 902,271 bell',
       'P5 904,437 net','P5 904,459 891,468 hatch','T2 mud','T3 961,438 rim',
       'c1 D0','c1 log','log c3','c3 D1','log rafts','rafts mill','rafts bank','ash ridge','ash saw',
       'saw stand','blade keep','keep tape','westEnd bell',
       'guard westEnd','guard tap','guard red','red 608,204 638,193 bundle',
       'bridge bench','c5 D2','c5 c7','bench heron','pipe elbow','cab spill','tap catchPier',
       'elbow c9','elbow rush','rush 574,401 566,437 inn','rush spill','heron c9','c9 roll','c9 D4','c11 D5',
       'net keel','salt keel','catchPier shed','hatch 884,482 net')
  pier('c7 D3')
  pier('boat c5')
  pier('boat c7')
  car('S3 642,247 red')
  walk('S3 674,287 guard','S3 cab')
  dirt('S5 718,144 mill')
  walk('S5 686,116 c3','S5 686,175 hill')
  trail('S6 584,421 inn')
  dirt('S6 665,421 catchPier')
  trail('S6 624,389 rush')
  walk('C0 lean','C1 inlet','C2 bus','C3 c8','C4 leaf','C5 log','C6 bundle',
       'C7 guard','C8 tap','C9 catchPier','C10 bridge','C11 c9')
}

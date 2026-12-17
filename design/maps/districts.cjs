// Dead Current. Original route blockouts. Units in metres east and south
// from the NW corner. No data from these plans is shipped to a client.
'use strict'
const {locations}=require('../progression/balance.js')
const world=require('../../tools/world.cjs')
const lots=require('../../tools/loot-sites.cjs')
const districts={
  K:{
    name:'Kestrel',terrain:'Freight canal',strap:'The last train went through here with every carriage full of water.',
    // East, south and channel width at surveyed bends.
    cut:[
      [536,0,29],
      [525,52,23],
      [499,103,23],
      [488,150,22],
      [494,192,29],
      [510,247,28],
      [500,294,27],
      [488,353,24],
      [470,407,21],
      [458,454,21],
      [442,500,17],
      [449,550,19]
    ],
    water:[["Eastern floodway",38,[[1010,0],[996,40],[1010,120],[1010,292],[1003,352],[991,426],[985,492],[982,550]]],["Quayside",12,[[-4,0],[-6,62],[-12,92]]],["Dock 3",25,[[937,483],[936,440],[935,397]]],["Dock 2",18,[[903,478],[897,438]]],["Steam main",4,[[348,247],[415,241],[481,241]]]],
    spans:[
      [[484,98],[515,98],[476,114],[510,115],"track",12,"501,98","493,121"],
      [[474,191],[515,189],[476,170],[513,171],"board",5,"","493,165"],
      [[470,294],[524,294],[476,277],[527,275],"rail",4,"","503,279"],
      [[456,355],[509,355],[461,373],[506,371],"road",3,"","475,378 496,378"],
      [[438,447],[479,449],[447,426],[485,424],"track",6,"","452,421 472,420"],
      [[423,511],[461,511],[427,491],[463,490],"board",16,"439,520","439,486 453,493"]
    ],
    bends:[
      ["c0","c1"],
      ["c2","c3"],
      ["c4","c5"],
      ["c6","c7"],
      ["c8","c9"],
      ["c10","c11"]
    ],
    anchors:[
      [379,62],
      [357,208],
      [190,255],
      [623,417],
      [312,479],
      [742,212],
      [557,147]
    ],
    drops:[
      [316,34],
      [326,132],
      [252,256],
      [403,321],
      [373,513],
      [669,48],
      [703,135],
      [646,265],
      [699,364],
      [650,528]
    ],
    starts:[
      [41,110],
      [35,248],
      [58,387],
      [934,109],
      [931,257],
      [924,372]
    ],
    exits:[[21,33],[17,512],[952,34],[937,522]],
    boat:[490,386,"Cable tender"],
    stops:{"ice":"Ice docks","garage":"Scale Row","pump":"Filling station","stamp":"Clearance office","home":"Signal flats","turn":"East ferry terminal","ramp":"Dry dock","tram":"Platform nine","health":"Maternity ward","market":"Exchange market","lime":"Ballast ramp","loft":"Tithe farm"},
    notes:["The freight line sweeps round the west sheds and crosses above the lorry road. A convoy has blocked the far siding. Both banks have work worth doing.","Listen for the hoist under the mill cranes and the click of the scale house. Use the dish to keep north. The clinic sits above the new cut."],
    rows:[
      ['Pine culvert','Dry needles','Squeeze through the inspection pipe in single file. A runner kicks the loose grille.','Rail signal','Burnt orchard','Pine switchback','Lime quarry'],
      ['Black ice','Bottle glass','The old glass conveyor has a blind halfway landing. Take the ladder to the return belt if the first span is watched.','Power cut','Fuse yard','Flood garden','Cold frame'],
      ['Line three','Ballast','A loaded train blocks the long view. Crouch beneath the couplings or risk the steel walk.','Dead tram','Winder','Pylon bank','Tram loop'],
      ['Weighbridge','Steel grate','The customs shutters leave a view of the deck. A gap behind the scales drops onto a maintenance stair.','Car wash','Lorry park','Infirmary','Coach depot'],
      ['Siphon','Floodwater','There is a dry ledge under the hot pipe. The flooded overflow is faster and carries sound.','Brick kiln','Blue tanks','Scrapyard','Milk round'],
      ['Ash towpath','Reeds','Stay under the conveyor shadow. The cinder path above it gives away a heavy pack.','Clay pit','Tow shed','Rag market','Ash tip']
    ],
    exitNames:[0,3,2,1],
    // Breach reveal, depth to hold, return height on plan, left/right
    // cheeks. Distinct silhouettes, not identical map-edge arches.
    holds:[
      ['Signal hut','Brick',15,5,12,16,'The line crosses a loading dock. Walk round the brick signal box beneath the green aspect. A coal bin screens the timber stair.'],
      ['Loading pen','Earth',14,4,13,11,'An open cattle gate leads into a sunken loading pen. A high bank protects the old weighing stall. One rail has come loose over the ditch.'],
      ['Ticket booth','Block',17,5,11,17,'Queue lanes split at the ferry booth. A baggage cart fills the opening under the counter. Steel hull plates hide the last few metres.'],
      ['Valve recess','Flood wall',12,4,12,12,'Follow the dry return under the red gate or step over the low handrail to the service grille. The concrete valve block stops a shot across the stairs.']
    ],
    dress:['A snapped boom hangs below the pine signal. The rails run out of the district.','A cattle gate with both wheels sunk to the hubs. Look for a bale caught in the hinge.','A car ferry with the ramp down. Its mast light is caught in a tyre.','A red vertical sluice. The escape is through its split service grille.'],
    places:[
      // Hazard, landmark, exposed choice, withdrawal, optional relic.
      ['post','Dish above the pink lintel','The freight crate sits under a run of green screens. A raider can see the electrical bench through the strip window.','Duck under the cable trays to the orchard, or break the window’s view behind the tram.', ['Amber',35,5.5]],
      ['surge','A split sawtooth roof','The vault rings through the press line. The left catwalk sees both jaws, but a guard can get behind it.','The red fire door reaches Line three. The belt trench doubles back to the lorry park.', ['Pearl',71,1.4]],
      ['post','Half-raised roller shutter','The duffel is behind a raised shutter. From the dispatch office a rival sees the rack and one half of the aisle.','Duck through the wicket into the side yard or scramble over the forklift breach to the tank road.', ['Idol',74,2.7]],
      ['surge','An overgrown concrete wedge','The sample case is wedged in the oxygen rack. A raider behind the partition can see the trolley through the observation slot.','Go out beneath the oxygen manifold, or close the decon door behind you and cut to the scrapyard.', ['Pearl',76,1.2]],
      ['drift','A pink barn and a dead tractor','The farm bench sits below the loft. A loose strip of zinc taps the west ladder.','Drop to the dung yard under the hay chute, or follow the stone wall out to the trees.', ['Idol',87,2.5]],
      ['quiet','Pink blade above the corner shop','The back shelf is blind from the road. Split the beads at the till and everyone in the arcade can hear it.','The broken projection booth leads out to the tip. The loading dock faces the market.', ['Amber',79,4]],
      ['nest','A pump pipe wider than the door','The dry rotor sits above a turning shaft. The pump stutters just before the Hollow comes under the grating.','Take the boiler bypass to the rock cut or climb through the feeder duct to the pylon bank.', ['Amber',56,5]]
    ],

  },
  S:{
    name:'Silt Marsh',terrain:'Drowned valley',strap:'When the tide turns, the bell can be heard from under the road.',
    cut:[
      [660,0,36],
      [666,39,37],
      [588,87,31],
      [579,107,28],
      [635,155,33],
      [606,185,39],
      [426,212,42],
      [406,243,31],
      [323,300,27],
      [312,325,21],
      [387,369,44],
      [385,399,33],
      [317,453,34],
      [303,481,41],
      [315,513,34],
      [295,550,46]
    ],
    water:[["Mill pond",28,[[600,85],[642,80],[669,82]]],["Old channel",26,[[646,319],[700,334],[780,360],[919,361],[1003,381]]],["Reed reach",39,[[1010,553],[946,558],[882,524],[805,514],[668,517],[600,531],[573,573]]],["Fishing quay",34,[[-5,538],[75,531],[143,541],[196,516]]],["Spillway",6,[[512,206],[511,235],[528,287],[596,307],[654,313]]]],
    spans:[
      [[615,52],[681,54],[599,63],[674,69],"board",14,"643,39 662,41","620,70 652,58"],
      [[562,109],[614,113],[584,128],[632,123],"board",6,"601,117","606,132 626,132"],
      [[375,228],[443,244],[353,252],[419,266],"road",5,"403,237","382,255 403,262"],
      [[298,319],[345,313],[312,340],[356,333],"board",6,"324,309","334,343"],
      [[335,393],[422,388],[330,413],[407,408],"board",7,"367,381 389,395","351,403 384,419"],
      [[291,463],[355,465],[275,485],[345,491],"service",19,"320,459","294,494 333,494"]
    ],
    bends:[
      ["c0","c1"],
      ["c2","c3"],
      ["c4","c5"],
      ["c6","c7"],
      ["c8","c9"],
      ["c10","c11"]
    ],
    anchors:[
      [302,394],
      [442,131],
      [207,281],
      [642,287],
      [321,73],
      [686,144],
      [624,421]
    ],
    starts:[
      [53,110],
      [40,266],
      [48,418],
      [919,90],
      [950,248],
      [938,448]
    ],
    exits:[[40,36],[28,487],[967,38],[943,502]],
    drops:[
      [349,21],
      [364,167],
      [274,255],
      [317,365],
      [282,351],
      [687,39],
      [705,204],
      [650,251],
      [700,349],
      [662,475],
      [532,273],
      [419,431]
    ],
    boat:[386,269,"Bell skiff"],
    stops:{"coals":"Charcoal Row","huts":"Hut line","vicar":"Tide parish","last":"Wake yard","barn":"Tithe yard","ridge":"East lookout","mill":"Saw mill","HS":"High Street","knife":"Cannery","hatch":"Fish landing","inn":"Ferry station","bridge":"Long bridge"},
    notes:["The timber river folds twice. Reeds and dead channels hide the route onto the south causeway. The churchyard and the smokehouse sit on opposite shores.","The bell is low in the flooded chantry, separate from the church spire in the village. The mill silo stands above the boom. Look for the red wheel on the clinic dam."],
    rows:[
      ['Charcoal spit','Cinders','Walk behind the charcoal kilns or take the rock shore. The shore shows a silhouette from the log boom.','Woodshed','Chalk pits','Ash pier','Kiln village'],
      ['Log boom','Hollow timber','The log pile screens the north end. Roll over the boom quickly or stay low behind the cutters’ cradle.','Bee yard','Gauging hut','Winch line','Log piles'],
      ['Intake','Running pump','Cross in the roar of the intake. Every third stroke stops and leaves the walkway silent.','Sapling lot','Intake fan','Tar road','Eel smokehouse'],
      ['Bell chain','Hanging chains','Touch the rigging and ring the bell. The lower boardwalk leaves by the old cage and the upper enters the sluice.','Sack yard','Punt jetty','Signal box','Net racks'],
      ['Drowned street','Knee-deep water','A drowned bus gives cover from the road. Climbing through the windows avoids the water.','Reed mill','Bus queue','Landing steps','Oil tanks'],
      ['White stakes','Soft peat','The white poles lead to the long blind channel. The planks at the final dogleg clatter under a sprint.','Peat works','Net loft','Boat grave','Salt house']
    ],
    exitNames:[0,3,2,1],
    holds:[
      ['Excavator bay','Earth',13,4,14,16,'The two scoops face the old stone sorter. Spoil rises behind their teeth. Take the machine track or squeeze through the sluiced gravel.'],
      ['Kiln throat','Brick',14,4,13,16,'Burnt posts end at old brickwork. The pyre chimney has fallen across the centre of the kiln. Either side leads under the lip.'],
      ['Stop log','Flood wall',16,5,14,13,'The broken latch hangs over a concrete stop log. There is a walkway behind the wheel and a lower inspection shelf beside the screen.'],
      ['Ferry cage','Log crib',14,4,11,15,'The sail is visible over the stacked mooring timbers. Climb either end of the slip to get behind the capstan.']
    ],
    dress:['A road cut through dredge spoil. Walk between the two beached scoops.','A line of funeral lamps stops at a gap in the burnt fence.','The chain on the small blue gate is snapped. The big red sluice inland is still bolted.','A yellow sail hangs between the posts. Leave by the gangplank.'],
    places:[
      ['post','Round green chapel window','Check the altar from the side. Both stairs lead to the organ loft and the length of the aisle lies open below it.','Use the bell stair behind the stalls or step off the broken wall into the reeds.', ['Idol',75,3]],
      ['surge','Twin elbow pipes in the reeds','The inspection landing overlooks the motor rack. Rifles at the vault cover the steel ramp.','Take the pipe bends to the bee yard, or slip past the back of the intake fan.', ['Pearl',76,1.4]],
      ['post','A windpump above the open barn','The repair bench is in the line of the wagon gate. Every step crunches husks underfoot.','Use the loading breach or take the stile out onto the wagon track.', ['Amber',78,5]],
      ['surge','Red valve wheel under the control room','The trolley faces the control booth. The second lift cage blocks the view from the tar road.','The eel racks break the long line east. A spillway runs back under the upper gate.', ['Pearl',80,1.2]],
      ['quiet','A steep A-frame and a rose porch light','The family shelf is beneath the stairs. The venetian blind rattles when anyone uses the parlour window.','Go out along the old orchard wall, or take the cellar past the beehives.', ['Idol',48,2.2]],
      ['nest','A tall conical dust silo','The joinery bench sits in the saw pit. The rack above has an open view of both ladders.','Cut under the drive belt towards the ash pier, or dip behind the bark stacks to the log piles.', ['Amber',83,5.5]],
      ['drift','A timber pier with a single pink tube','The ticket office is glazed on three sides. A runner on the dock can see the turnstile from below.','The steps by the winch lead to the slip. A hatch beside the ticket counter drops to the old fender ladder.', ['Amber',84,4]]
    ],

  }
}
for(const [key,d] of Object.entries(districts)){
  const m=key==='K'?world:world.createSilt()
  const sites=lots.plan(m,key==='S')
  d.key=key
  // Backwaters are continuous with the river or the edge of the plan.
  // Maintain the old roads on causeways where the water has risen.
  const channels={
    K:[
      ['Ice wharf',17,[[-7,85],[27,85]]],
      ['Ferry basin',17,[[807,-5],[808,23],[812,51],[812,64]]],
      ['Aeration tanks',13,[[487,133],[530,131],[538,138]]],
      ['Dock caisson',14,[[937,486],[950,496],[986,496]]]
    ],
    S:[
      ['Intake',18,[[433,166],[438,189],[427,219]]],
      ['Pump forebay',29,[[434,163],[468,165]]],
      ['Cutwater',14,[[397,239],[370,241]]],
      ['Parish flood',32,[[299,397],[326,395],[384,391]]],
      ['Chapel pool',29,[[303,385],[301,404]]],
      ['Timber boom',14,[[629,167],[675,164],[710,164]]],
      ['Weir channel',12,[[633,316],[659,309],[679,275]]],
      ['Ferry cut',12,[[686,326],[652,348],[625,378],[623,414]]],
      ['Slip pool',22,[[620,414],[626,426]]],
      ['Salt berth',17,[[835,513],[836,476],[855,473]]]
    ]
  }
  d.water.push(...channels[key])
  d.exits=d.exits.map(([x,y],i)=>{
    const [stop,material,reveal,slit,left,right,detail]=d.holds[i],s=i<2?1:-1,t=i%2?-1:1
    // Outer wings and inner return face away from the district. Wide
    // approaches end at the apron. Both final approaches are on foot.
    const depth=reveal+4
    const at=(u,v)=>[x+s*u,y+t*(v-depth)]
    const walls=[
      [at(-left,depth-6),at(-left,-4)],
      [at(-left,-4),at(right,-4)],[at(right,-4),at(right,depth-6)],
      [at(4-left,slit),at(right-4,slit)],
      [at(4-left,slit),at(4-left,depth+4)],
      [at(right-4,slit),at(right-4,depth-6)]
    ].map(b=>b.flat())
    return {x,y:y-t*depth,apron:[x,y],stop,material,detail,walls,
      outer:[at(right-2,0),at(right-2,depth)],inner:[at(2-left,0),at(2-left,depth+5)],
      name:m.exits[d.exitNames[i]].name,sign:d.dress[i]}
  })
  d.places=d.places.map(([danger,landmark,decision,retreat,[relic,socket,chance]],i)=>{
    const id=key+i
    const a=locations[id],s=sites[socket],[x,y]=d.anchors[i]
    if(!s.sx || !s.pool || Math.abs(s.sx-m.rooms[i].x)>m.rooms[i].w*.5+3 ||
      Math.abs(s.sz-m.rooms[i].z)>m.rooms[i].d*.5+3)throw Error(id+' misplaced relic '+s.kind)
    // Preserve fixture identities and footprint dimensions. The proposed
    // room layout seats the fixtures on actual supports in fittings.js.
    const originalRoom=m.rooms[i]
    const image=['relay-09-approach','spindle-works','bonded-store','cold-bunker','tithe-barn','exchange','pump-house',
                 'tide-chapel','drain-works','tithe-barn','red-sluice','pine-lodge','saw-mill','ferry-shed'][i+(key==='S'?7:0)]
    return {id,x,y,danger,landmark,decision,retreat,name:a.name,
      image:'../../art/districts/'+(key==='K'?'kestrel':'silt-marsh')+'/'+image+'.png',
      size:[originalRoom.w,originalRoom.d],
      family:a.family,relic,socket,chance,holder:s.kind,
      surface:sites[a.surface].kind,
      box:sites[a.container].kind}
  })
  d.network=require('./network.cjs')(d,require(key==='K'?'./kestrel.cjs':'./silt.cjs'))
  require('./fittings.js').attach(require('./routes.js').map(d))
}
module.exports=districts

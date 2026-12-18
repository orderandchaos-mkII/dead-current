// The north-west corner of the smaller playable window is (120, 66) on
// the engineering drawing. The road numbers below are stable edge IDs.
// Each row names a working address, its clear floor (x, south, width,
// depth, degrees), and the secondary work that belongs on that street.
// Vehicles are given a side of the street and a setback, never an XY roll.
'use strict'
const K=[
  ['Ice Docks','Unload the fish vans',[167,149,18,16,0],
    'A hand truck can cross the cold store apron. The queue turns behind the packing shed. Leave a view up to the fan.',
    [35,36,37,38,39,40,41], '36 van 37 car 38 pallet 41 truck 35 sign 40 lamp 39 chest'],
  ['Bonded Store','The customs queue',[223,263,26,14,0],
    'Inspect cargo under the shutter. The fence keeps one approach in sight while the lean-to covers the back lane.',
    [42,43,44,45,46,47,48,49], '42 car 43 truck 44 tyres 45 van 46 sign 47 pallet 49 car 48 drum 43 lamp'],
  ['Scale Row','Sunday market',[207,341,14,11,-13],
    'Keep the space at the public scale clear. Fold the stalls away on the side with the awnings. Deliveries approach along Old Mill Lane.',
    [83,84,85,86,92,93,94], '83 car 84 seat 85 van 86 car 92 sign 93 crates 94 bin 93 seat 84 lamp'],
  ['Relay 09','Dish service ramp',[394,133,13,11,-8],
    'The maintenance truck reverses through the mesh gate. A cable drum, cut trunks and the open wire return leave a low flank.',
    [54,55,56,57,58,59,60,61,62,63,64,65], '56 repair 57 sign 58 car 59 drum 61 seat 62 van 63 cable 64 repair 65 pipes 55 sign 60 lamp'],
  ['Tithe Barn','Threshing floor',[334,423,14,12,18],
    'Stock Road follows the lower edge of the orchard. An empty threshing strip meets two broken hedges. The cattle path misses the arch.',
    [103,104,105,106,107,108,109], '103 sign 104 tractor 105 stack 106 car 107 tractor 108 crates 109 pipes 106 sign'],
  ['Spindle Works','Crane lane',[382,249,20,10,-8],
    'Leave the overhead crane a clear travel line. Separate the fuel trolley from the pipes. A press wall breaks the view across the rail cut.',
    [66,67,68,69,70,71,72,73,74], '66 sign 67 car 68 cable 69 truck 70 drum 71 pallet 72 ruin 73 van 74 repair 68 lamp'],
  ['Weighbridge','Check the tare',[537,339,23,10,-9],
    'A truck needs a clean run onto the scale. Broken lane dividers and the stopped queue belong behind the lifting arm. The booth sees the truss.',
    [27,28,29,30,31,32,33,34,184,185], '27 sign 28 car 29 van 30 tyrework 31 truck 32 car 33 sign 34 lamp 184 lamp 185 divider 32 bin'],
  ['Pump House','Dewatering trench',[562,175,10,15,0],
    'Service access turns around the settling tanks. The delivery includes a spool, a length of pipe and its chocks. The wet bank stays tied to the spillway.',
    [208,209,210,211], '208 sign 209 pipes 210 pump 211 repair 208 lamp 210 car'],
  ['East Ferry','Loading ramp',[769,136,16,13,0],
    'Keep the ferry apron open from the pier gate. Drivers wait in a lay-by. Benches look towards the basin across the boarding lane.',
    [190,191,192,193,194,195,196,197,198,199], '190 lamp 191 ruin 192 pipes 193 sign 194 van 195 seat 196 car 197 cab 198 seat 199 chest 196 lamp'],
  ['Exchange','Postal court',[704,247,17,17,-9],
    'The cable lorry works behind the telephone exchange. Benches and letterboxes belong at the front. Preserve the long slant to the civic tower.',
    [200,201,202,203,204,205,206,207], '200 car 201 cable 202 drum 203 van 204 seat 205 car 206 bin 207 cab 201 lamp 205 lamp'],
  ['Cold Bunker','Ward clearing',[598,364,15,11,0],
    'Let the dark entrance read across the cutting. Park a failed service van on the ward drive. Fallen concrete covers the longer walk past the vents.',
    [227,228,229,230,231,232,233,234,235,236], '227 sign 228 car 229 van 230 seat 231 ruin 232 pipes 233 repair 234 rubble 235 sign 236 pump 228 lamp'],
  ['Dry Dock','Keel blocks',[784,401,14,23,-3],
    'Leave a straight lift to the dock. The western service edge holds the oxy bottles, spare tyres and winch parts. One sightline follows the slip.',
    [241,242,243,244,245,246,247], '241 car 242 welder 243 truck 244 pallet 245 tyrework 246 repair 247 sign 245 lamp'],
  ['Siding fan','Freight transfer',[608,307,25,10,0],
    'Shunters cross between the exchange and the quay. Keep the running rails free. Break up the yard with rejected bridge spans and a short culvert.',
    [186,187,188,189], '186 ruin 187 truck 188 car 189 sign 187 lamp'],
  ['Old mill lane','Millrace',[357,343,18,7,6],
    'The freight yard hands off to the farm road through the broken mill. The gravel turnout fits a trailer, with a clear strip beside the pen.',
    [87,88,89,90,91], '87 sign 88 pipes 89 van 90 tractor 91 pump']
]
const S=[
  ['Charcoal Row','Kiln yard',[199,193,13,13,0],
    'Ox carts turn below the kiln doors. Stack charcoal under cover. Let the last row of timber cut the slope and leave a crossing at the smoke line.',
    [27,28,29,30], '27 cab 28 stack 29 truck 30 car 29 lamp 30 sign'],
  ['Threshing Yard','Grain turn',[263,300,18,12,2],
    'Keep the central threshing strip bare. A tractor can enter from the dry side. The last two wagons wait under the low hedge.',
    [62,63,64,65,66,67,68,69], '62 tractor 63 car 64 stack 65 van 66 tractor 67 sign 68 car 69 pallet 64 sign 66 lamp'],
  ['Tide Parish','Procession',[169,392,16,10,-28],
    'The road climbs away from the drowned parish. Leave a clear line from the bell to the gate. The shelter and a stone wall mark the turn.',
    [55,56,57,58,59,60,61,72,73,74], '55 sign 56 cab 57 stack 58 car 59 seat 60 van 61 sign 72 car 73 seat 74 lamp 72 sign'],
  ['Pine Lodge','Fell clearing',[343,118,13,10,-8],
    'The cut widens to turn a timber lorry. Pine trunks screen the high side. Stumps preserve the downhill view through the lower branch.',
    [34,35,36,37,38,39,40,41,42,43,44], '34 stack 35 truck 36 car 37 sign 38 stack 39 repair 40 pipes 41 lamp 42 tractor 43 car 44 cable'],
  ['Drain Works','Screen beds',[416,171,15,10,-2],
    'Set the waste pipe beside the intake. Keep the length of the screen accessible from both ends, with a pump trailer on the dry shoulder.',
    [45,46,47,48,49,50], '45 van 46 pump 47 cab 48 pipes 49 drum 50 repair 47 lamp'],
  ['Intake Bridge','Weir head',[360,235,11,10,21],
    'The road from the kilns carries a bus and log traffic. A stranded lorry has pulled in above the intake. Keep the last approach visible.',
    [20,21,22,23,24,25,26,140,141,142], '20 sign 21 car 22 van 23 tyrework 24 truck 25 sign 26 lamp 140 lamp 141 car 142 divider'],
  ['Drowned Chapel','Church pool',[328,363,15,9,7],
    'The tide has taken the churchyard. Leave open water for the reflection. Broken gate piers and reeds follow the last dry causeway.',
    [195,196,197], '195 pump 196 ruin 197 repair'],
  ['Saw Mill','Log deck',[663,179,13,11,10],
    'Timber floats to the pond. Crosscut stacks run parallel to the boom, with a clear lane to the dust tower. The gatehouse watches the stacks.',
    [162,163,164,165,166,168,169,170,171,172,173,176,177],
    '162 stack 163 truck 164 stack 165 car 166 sign 168 van 169 drum 170 stack 171 tractor 172 car 173 stack 176 pump 177 stack 162 lamp 168 lamp'],
  ['Red Sluice','Hoist apron',[594,266,14,10,0],
    'The tow motor hauls the gate upstream. Control cable and pump housing face the winch. A truss hides the low path beside the sluice.',
    [143,144,198,199,200,201,202], '143 repair 144 car 198 pump 199 sign 200 pipes 201 cable 202 welder 143 lamp'],
  ['High Street','Last bus',[754,273,12,12,-17],
    'Give the queue a sheltered bench. Deliveries use the lane at the rear. Stop the view along the shopfronts with a row of staggered cars.',
    [145,146,147,148,149,150,151], '145 cab 146 car 147 bin 148 tyrework 149 car 150 van 151 car 145 lamp 147 seat 151 lamp'],
  ['Ferry Shed','Pontoon head',[613,394,13,7,0],
    'The boarding lane ends in reeds. A payphone and salvaged bench face the water. Space the service stock back from the flood gate.',
    [180,181,182,183,184,185,186], '180 sign 181 pipes 182 repair 183 car 184 seat 185 cab 186 truck 183 lamp'],
  ['Cannery','Washdown bay',[743,425,10,11,0],
    'Keep the yard between the ice doors and the berth open. Park packing vans beside the loading bay and leave the brine line accessible.',
    [187,188,189,190], '187 van 188 crates 189 car 190 truck 188 lamp 190 sign']
]
// One destination on each map. The shelter faces its staggered return
// across the carriageway. The Kestrel run serves the change of shift,
// the Silt run terminates at the shops above the landing.
const transit={
  K:[['Spindle',31,.5,-1]],
  S:[['High Street',147,.43,-1]]
}
const plan=(key)=>(key==='K'?K:S).map(([name,use,open,brief,edges,source],index)=>{
  const tokens=source.split(' '),calls=[]
  for(let i=0;i<tokens.length;i+=2){
    const id=Number(tokens[i])
    if(!edges.includes(id))throw Error('Unknown address '+id)
    calls.push([id,tokens[i+1]])
  }
  return {name,use,open,brief,edges,calls,index}
})
module.exports={plan,transit}

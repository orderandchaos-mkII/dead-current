// Street positions are junctions or points on a surveyed road used to
// time routes. A bearing is clockwise from map north. Aim is the focal
// point of a drawing, not a claim of unobstructed line of sight to loot.
'use strict'
const Cameras = (()=>{
  const set={
    K:[
      ['ice-docks','Ice Docks','front',[67,80],'Cold store doors','A fan turning behind a broken louvre. Frost on the rubber curtain under the loading light.','Walk into the refrigerated hall or follow the van lane behind the ice plant.'],
      ['bonded-store','Bonded Store','lorry','K2','Weigh court','The open shutter faces the lorry court. The first strip of light on the concrete ends at the cage.','Cross in the open or work up the garage backs to the small wicket.'],
      ['scale-row','Scale Row','square',[90,384],'Street corner','The clock over the scales has stopped. Listen for footsteps coming through the tiled arcade.','Take the shop passage or stay in the road where the alleys are visible.'],
      ['relay','Relay 09','violet','K0','Orchard turn','The dish hangs over the fruit trees. A pink lamp comes on each time the transmitter keys.','The van gate gives a short approach. Stay behind the earth mat to find the cable run.'],
      ['tithe-barn','Tithe Barn','hook','K4','Field wall','Two doors in the barn. Only one has fresh tyre tracks. The grass under the stile has been trampled.','Take the tractor gate or cut past the boundary hedge towards the chute.'],
      ['spindle','Spindle Works','quay','K1','Crane apron','The hook swings free over empty concrete. The press hall behind it is still getting power.','The service door is under the loading rail. The belt trench keeps you below the windows.'],
      ['weighbridge','Weighbridge','c7',[411,357],'East tollbooth','The pink stripe belongs to the petrol station. The shapes on the right are boxcars on the higher bridge.','Go straight over the scale deck or duck down the stair to the maintenance walk.'],
      ['pump-house','Pump House','c1','K6','Intake turn','The wall carries a high-water mark above the door handle. The aerator starts with a hard metallic cough.','Follow the wall towards the bay gate or get below the pressure pipe at the outlet.'],
      ['east-ferry','East Ferry','turn',[855,52],'Ballast ramp','A loading ramp with no boat. A cold strip of light under the ticket roof shows the far end of the queue.','Go up through the ticket hall or turn along the ballast piles below the yard.'],
      ['exchange','Exchange','midSt','K5','Station steps','A line of green light circles the upper walkway. The projection room still has glass in its windows.','Take the covered shopfronts or go round the bins where the arcade overlooks the lane.'],
      ['cold-bunker','Cold Bunker','crest','K3','Earth cutting','The hill has a concrete seam. Cold air crawls from the gap under a lamp the colour of mouthwash.','Go through the ambulance entrance or skirt the bank to the decontamination steps.'],
      ['dry-dock','Dry Dock','line',[921,454],'Crane turn','A ship sits below street level on two lines of blocks. The keel frames a strip of white light.','Go down the slip or stay up by the oil tanks for a view of the gate road.']
    ],
    S:[
      ['charcoal-row','Charcoal Row',[104,120.575],[67,150],'Char burner’s track','One kiln is drawing smoke in through its mouth. The weigh beam creaks on its own.','Go between the kilns or take the cart lane below the cottages.'],
      ['threshing-yard','Threshing Yard','barn','S2','Wagon road','The windpump is high enough to see over the barn. The east door hangs clear of the threshing floor.','Stay low beside the cabbage rows or cross the yard to the open gate.'],
      ['tide-parish','Tide Parish','vicar',[38,420],'Funeral road','The church on the hill still has a steeple. The old bell came out of the flooded settlement upriver.','Climb between the graves or keep the sea wall at your back and take the quay.'],
      ['pine-lodge','Pine Lodge','stoke','S4','Orchard fork','Above the cut, a triangle of tin roof shows between two black pines. The porch lamp is on.','Take the gravel drive or stay down in the trees and come up by the broken cellar rail.'],
      ['drain-works','Drain Works','drain','S1','Motor ramp','Twin pipes go into the concrete. The one on the right shudders before the pump kicks in.','Follow the motor ramp or drop under the elbows onto the inspection steps.'],
      ['intake-bridge','Intake Bridge',[342,214.45],'E2','West abutment','The bus road goes over the steel intake. A white stream of foam below it marks the first few rungs.','Cross high with the road or take the steelwork below while the pump is running.'],
      ['tide-chapel','Drowned Chapel','under','S0','Procession wall','A green rose window marks the old chapel. The bell rope runs outside the wall and into the water.','Climb through the washed-out corner or follow the procession wall round to the gate.'],
      ['saw-mill','Saw Mill','bundle','S5','Log ramp','The dust silo is taller than anything on this bank. A line of logs bumps against the chain.','Use the light under the trimmers or follow the slope down to the timber boom.'],
      ['red-sluice','Red Sluice','C7','S3','Chain keeper’s gate','Above the weir is a red wheel big enough to walk through. The first aid room looks out across the chain.','Take the short run to the control room or stay below the spillway windows.'],
      ['high-street','High Street','loop',[878,287],'Terrace steps','Fish crates drip on the tram rails. The passage under the flats has a clean line to the harbour lights.','Take the road between shops or go down the cooper’s steps to the chandlery.'],
      ['ferry-shed','Ferry Shed',[665,421],'S6','Last bus stop','Empty turnstiles under one pink tube. There is a gap in the floor where the ticket clerk used to stand.','Cut through the office or creep round the winch past the handrail.'],
      ['cannery','Cannery','shed',[846,444],'Fish landing','A conveyor disappears between corrugated sheds. The line of hooks above it runs all the way to the wharf.','Cross the landing under the line or work back through the salt racks to the road.']
    ]
  }
  const angle=(a,b)=>(Math.atan2(b.x-a.x,a.y-b.y)*180/Math.PI+360)%360
  const compass=deg=>['N','NE','E','SE','S','SW','W','NW'][Math.round(deg/45)%8]
  const bearing=deg=>String(Math.round(deg)%360).padStart(3,'0')+'° '+compass(deg)
  const to=(g,aim)=>{
    if(!Array.isArray(aim))return g.nodes[aim]
    const [x,y,scale]=g.d.frame||[0,0,1]
    return {x:x+aim[0]*scale,y:y+aim[1]*scale}
  }
  function list(g){
    const k=g.d.key
    return set[k].map(([slug,name,source,aim,position,signal,decision],i)=>{
      const id=k+String(i+1).padStart(2,'0')
      const {x,y}=to(g,source)
      const target=to(g,aim),direction=angle({x,y},target)
      const path=id.toLowerCase()+'-'+slug+'.png'
      return {id,name,source,slug,x,y,target,direction,position,signal,decision,path,
        image:'../../art/districts/street/'+path,aim:typeof aim==='string'?aim:null}
    })
  }
  return {list,bearing,compass,angle,height:1.64,fov:90}
})()
if(typeof module!=='undefined')module.exports=Cameras

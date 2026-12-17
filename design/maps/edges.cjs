// Material rules for plotting, collision review and the artist's model kit.
// Height and thickness in m. Bay is a preferred maximum between supports.
'use strict'
const R=require('./routes.js')
const assert=require('node:assert/strict')
const materials={
  'Mesh':[2.30,.075,2.6,'#9cc2d3','Galvanised diamond mesh, concrete toe, corner braces and drooping tension line.','See and shoot through the diamonds. Treat the frame separately.','A taut gate rings. A cut panel chatters against one post.'],
  'Brick':[2.65,.34,3.4,'#e18d7f','Double brick with a coping strip and deep pilasters. Leave the former roof line above the old door.','Full cover in a sound bay. Isolate hollow infill and damaged teeth.','A blunt impact with grit falling down the dry face.'],
  'Concrete':[2.55,.25,3.25,'#bdc3d4','Lift-in precast slabs on an exposed plinth. Rust follows the lifting eyes. Finish the returns with a channel post.','A slab is hard cover. Exposed reinforcing bars stay open.','A short bright crack and chips skipping off the slab.'],
  'Earth':[2.85,.88,3.8,'#c5a780','A retained bank. Pair formwork scars with weep holes and taper the wall into the grade.','The bank stops fire. Loose parapet metal only obscures the body.','A low report with a second tick from the drain.'],
  'Wire':[1.12,.055,3.5,'#cfbc87','Three strained wires on split oak. Double strainer posts at gates, a pinned stile, a heel rut in wet grass.','A silhouette break at grass level. Pass shots between wires.','An uneven metallic twang followed by wood knocking.'],
  'Block':[2.20,.22,3,'#cf999a','Painted hollow block, capped mortar edge, patched service chase. Return to the building line at each end.','High concealment. Treat the core and concrete pilasters separately.','A hollow pop and two dry impacts down the alley.'],
  'Flood wall':[3.10,.54,4.2,'#82bcc1','Battered river face on a continuous base, tide line below service level, stop logs at the throat.','Full cover above grade. Railings and stairs leak fire and sound.','A tight concrete slap with a lower tail from the water.'],
  'Stone':[1.34,.52,2.5,'#a4bb9a','Tapered fieldstone and standing capstones. A flared gate for a turning cart. Lichen only on the damp side.','Crouch cover. Gaps below missing capstones break the sightline irregularly.','A heavy strike followed by a small cascade of loose stone.'],
  'Split rail':[1.25,.12,2.9,'#dea878','Two peeled timbers through mortises. Vary rail ends and tie the rotten bay with orange baler twine.','See and shoot between rails. No solid sheet collision.','A creak under load and a sharp dry split.'],
  'Log crib':[2.44,.72,3.3,'#c48e6d','Stacked sleepers around compacted spoil with square returns and black dogs. Run the long side down the slip.','The filled core stops a shot. Loose logs at the opening count as timber.','A soft thud with a second rattle from the dogs.'],
  'Rail':[1.07,.075,2.1,'#83d7d7','Timber waterside railing on plated uprights, a low kick board, a rope scar below the winch.','Open between boards. Keep the water visible under the top rail.','A short knock and a mooring chain ticking on timber.']
}
const profiles=Object.fromEntries(Object.entries(materials).map(([k,[h,thick,bay,colour,form,cover,sound]])=>[k,{h,thick,bay,colour,form,cover,sound}]))
// The entrances relate to their local economy. The camera looks down a
// 35.7 m open path. Distances are from the player's starting point.
const starts={
  K:[
    ['Cold store cutting','Concrete',1,16,28,'Set the frost wall parallel to the track bed. The road bends away from the old ice dock towards the orchard.'],
    ['Scale lane','Mesh',1,17,29,'The chain link belongs to the weigh office. Its open gate faces the lorry road. Stay below the rust stripe for the quieter approach.'],
    ['Stock pond','Wire',-1,14,30,'The fence runs from the pump back to the cow shed. The landing side is clear all the way to the bent oak.'],
    ['Ballast ramp','Earth',1,14,24,'A poured retaining cheek holds up the approach to the quarry. Loose chalk marks the footpath under the bench.'],
    ['Garage wash','Block',-1,15,27,'The end of a wash bay frames the coach road. The brick end of the office hides the rail spur on the left.'],
    ['Dock stairs','Rail',1,17,32,'Return the waterside handrail into the dry dock steps. The salt line on the handrail shows where the street flooded.']
  ],
  S:[
    ['Char burner','Split rail',1,13,30,'The charcoal stack sits inside an old animal run. The sound end post faces the ascending track.'],
    ['Hut line','Log crib',-1,18,30,'The bunkhouse stood on sleepers. The remaining cheek holds its pad up above the new water line.'],
    ['Funeral orchard','Stone',-1,13,28,'The old orchard wall follows the procession lane. A pair of gate stones remains where the cart road bends.'],
    ['Trimmer’s yard','Log crib',1,15,33,'The return is a log stop below the timber ramp. Its outer sleepers point to the counting house.'],
    ['Winch approach','Mesh',-1,16,29,'The mesh protects an old capstan where the work line goes under the road. The service gate faces the chain shed.'],
    ['Salt rack','Rail',1,15,32,'A landing rail turns into the drying rack. The boards are green where the ferry swell washed the fasteners.']
  ]
}
// Labels for the three surveyed openings at each property, in portals order.
const entries={
  K:[['Van gate','Cable run','Mesh wicket'],['Press delivery','Fire door','Belt trench'],
     ['Cage wicket','Lorry entrance','Forklift strike'],['Pipe trench','Ambulance ramp','Decon stair'],
     ['Hay chute','Field stile','Tractor gate'],['Bin alley','Projection stair','Delivery gate'],
     ['Outlet stair','Bay gate','Duct stair']],
  S:[['Procession gate','Washed wall','Bell stair'],['Motor ramp','Inspection stair','Drain stair'],
     ['Wagon gate','Stile','Loading breach'],['Clinic ramp','Chain stair','First aid door'],
     ['Garden gate','Porch drive','Cellar rail'],['Skidway','Bark stair','Belt stair'],
     ['Winch step','Ticket ramp','Slip step']]
}
function startLots(g) {
  return starts[g.d.key].map(([name,material,j,start,end,detail],i)=>{
    const [x,y]=g.d.starts[i],s=i<3?1:-1
    const at=(m,n)=>[x+s*m,y+j*n]
    const wall=(a,b)=>[...at(...a),...at(...b)]
    // The solid return is on the outside of the fork, with a 5 m shoulder.
    const a=Math.floor(start*11/34)+6,b=Math.ceil(end*11/34)+6
    return {id:'P'+i,name,material,detail,face:j<0?0:1,walls:[wall([start,a],[end,b]),wall([start,a],[start,a+5])]}
  })
}
function assemble(g,parcels){
  const yards=startLots(g)
  for(const [i,p] of parcels.entries())for(const [j,o] of p.openings.entries())o.name=entries[g.d.key][i][j]
  const counts={}
  for(const a of [...parcels,...g.d.exits,...yards]){
    const key=a.material
    assert.ok(profiles[key],key)
    const r=counts[key]??={metres:0,bays:0}
    for(const [x,y,u,v] of a.walls){
      const m=Math.hypot(x-u,y-v)
      assert.ok(m>=1.59,key+' sliver')
      r.metres+=m
      r.bays+=Math.ceil(m/profiles[key].bay)
    }
  }
  for(const r of Object.values(counts))r.metres=R.round(r.metres)
  return {yards,counts}
}
module.exports={profiles,assemble}

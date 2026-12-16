// Matched switch cabinets and gate crowns, in metres. The status lens is
// opaque black in the bake. Its face is 0.268 forward and 1.42 above grade.
'use strict'
const source=require('node:path').resolve(__dirname,'../art/circuit')
const limits={'service-panel':960,'circuit-badge':120}
function build(name,{palette,tri}){
  const faces=require('./blender-props.cjs').load(name,palette,source)
  if(!faces)throw Error('Missing Blender mesh art/circuit/'+name+'.json')
  for(const {points,key} of faces)tri(...points,key)
}

function plan(world,silt,{put,small,art,N,S,W}){
  const exit=world.exits[silt?1:3]
  const switches=silt ? [[68.55,44,W],[56.12,60,W]]
                      : [[-41.5,54,S],[-57.8,59,N]]
  for(const [x,z,yaw] of switches){
    const p=put('service-panel',x,z,yaw)
    // Seat the plinth in the hillside, or on two steel feet in the reeds.
    art(x,z,.84,({terrain,box})=>{
      const y=terrain.height(x,z),iron=[.057,.069,.102]
      box(x,y-.187,z,p.w-.036,.211,p.d-.036,iron)
      if(silt)for(const side of [-1,1])
        box(x-.333,y-.129,z+side*.341,.316,.177,.102,[.237,.189,.142])
    })
  }
  const {x,z}=exit
  // One enamel sign visible from both sides of the existing upper rail.
  for(const side of [-1,1])
    small('circuit-badge',x,z+side*.187,side<0?N:S,3.54,2.18)
  art(x,z,1,({box})=>box(x,3.58,z,.798,.946,.395,[.061,.067,.099]))
}
module.exports={limits,build,plan}

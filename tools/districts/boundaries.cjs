// A gap in the survey is a real service opening, gate or wicket. Park a
// sliding leaf against its neighbouring bay and keep the opening clear.
'use strict'
const {C}=require('./mesh.cjs')
const {joinery}=require('./series.cjs')
const kit={Mesh:'weldmesh',Wire:'weldmesh',Concrete:'precast',Block:'tin',
  Brick:'brick',Rail:'guard-rail','Split rail':'guard-rail','Log crib':'log-crib',
  'Flood wall':'flood',Stone:'brick',Earth:'precast'}
function boundaries(ctx){
  const {b,d}=ctx
  const join=joinery(ctx)
  for(const a of [...b.fabric.parcels,...b.fabric.yards,...d.exits]){
    const type=a.material
    for(const [j,line] of a.walls.entries()){
      const [x,z,u,v]=line
      const gate=a.openings?.find(g=>g.role==='service'&&
        Math.min(Math.hypot(x-g.x,z-g.y),Math.hypot(u-g.x,v-g.y))<g.r+.04)
      const atStart=gate&&Math.hypot(x-gate.x,z-gate.y)<Math.hypot(u-gate.x,v-gate.y)
      join.run(line,(i,n)=>{
        let id=kit[type],post
        const style={value:.92+.048*((i+j)%3)}
        if(!id)throw Error('Missing boundary material '+type)
        if(id==='weldmesh'&&gate&&i===(atStart?0:n-1))id='yard-gate'
        else if(type==='Wire'&&j%3===0)id='tin'
        if(type==='Concrete'&&a.openings&&n>=4&&j%3===0&&i===n-2)id='breach'
        if(type==='Earth')style.paint={cast:C.moss,dust:C.leaf,stone:C.wood,pink:C.smoke}
        if(type==='Stone')style.paint={wood:C.smoke,brick:C.iron,rust:C.smoke,base:C.tar}
        if(type==='Split rail'){
          style.paint={fuel:C.wood,tide:C.clay,zinc:C.moss,lip:C.wood}
          post='wood-post'
          style.postHeight=.627
        }
        if(type==='Log crib'){style.height=1.64;style.postHeight=.931}
        return {id,style,post}
      })
    }
  }
  join.commit()
}
module.exports={boundaries}

// The district tail is reserved for dead drops. The lid is geometry, not a
// loot crate. Every mark belongs to the ground and remains unlit.
'use strict'
const source=require('node:path').resolve(__dirname,'../art/hides')
const limits={'service-cover':340,'silt-grate':260,'courier-knot':130}
function build(name,{palette,tri}){
  const faces=require('./blender-props.cjs').load(name,palette,source)
  if(!faces)throw Error('Missing Blender mesh art/hides/'+name+'.json')
  for(const {points,key} of faces)tri(...points,key)
}
module.exports={limits,build,plan}

// World x,z, then the offset of the knotted switch from the cache centre.
// The two layouts are independent. Intentional detours lie just off a path,
// on the blind side of the cut or in the lee of a larger landmark.
const freight=[
  [-51,-64,.43,-.51],       // Below the old rail path.
  [-75.5,-8.5,-.46,-.42],   // Freight 01, south of the broken brickwork.
  [-52.5,-11.5,.52,.38],    // Behind the first bonded-store turn.
  [34,-4.5,.59,.28],        // East of Spindle, below the inspection road.
  [61,-49.5,-.48,-.41],     // Back of the northern flats.
  [-31.5,-43,-.58,.26],     // Long side of the farm fence.
  [-35.5,61.5,-.32,.59],    // The hill above the relay road.
  [27.5,48.5,.25,-.58],     // Just short of the plank walk.
  [52.5,40.5,-.55,.26],     // Rear verge of the Pump house.
  [13.5,-57,.41,-.43]       // Pine cover east of the Exchange.
]
const marsh=[
  [-45.5,57.5,.51,.41],     // Pyre path through the pines.
  [-70.5,12.5,-.51,.42],    // Marsh 01, uphill at the timber break.
  [-44.5,13.5,-.57,-.33],   // Below the ditch wall.
  [5,13.5,.39,-.51],        // Inside the central dogleg.
  [47.5,-55.5,.21,-.61],    // Old mill trail.
  [-58.5,-19.5,.58,.25],    // Behind the lodge turn.
  [26.5,51,.49,.38],        // Back of the flood tanks.
  [20,-29.5,-.36,.55],      // Shadow of the drain works.
  [66.5,19,-.46,-.39],      // Dry bank before the east crossing.
  [-33.5,-47,.39,.54],      // Back trail from the lodge.
  [7.5,-64.5,.44,-.47],     // Mill perimeter.
  [-21,38,-.48,.35]         // West verge of the chapel path.
]

function plan(world,silt,{art}){
  for(const [i,[x,z,dx,dz]] of (silt?marsh:freight).entries()){
    const fixture=i%2?'silt-grate':'service-cover'
    const cover={x,z,kind:'Dead drop',fixture,sx:x,sy:0,sz:z,axis:0}
    world.caches.push(cover)
    art(x,z,1.08,({terrain,prop,tri,vertexCount})=>{
      const {height}=terrain
      // Fit a rigid tangent plane to the local verge. The skirt disappears
      // below the soil without levelling a whole two-metre terrain cell.
      const gx=(height(x+.44,z)-height(x-.44,z))/.88
      const gz=(height(x,z+.44)-height(x,z-.44))/.88
      const u=1/Math.hypot(1,gx),v=1/Math.hypot(1,gx,gz)
      const right=[u,gx*u,0],up=[-gx*v,v,-gz*v]
      const along=[-gx*gz*u*v,gz*u*v,v/u]
      const tilt=([a,b,c])=>right.map((k,j)=>k*a+up[j]*b+along[j]*c)
      const base=height(x,z)-.07
      const at=p=>{
        const [a,b,c]=tilt(p)
        return [x+a,base+b,z+c]
      }
      const angle=Math.atan2(dx,dz)
      // Preserve just this span of the baked mesh for centre-screen picking.
      cover.first=vertexCount()
      require('./prop-kit.cjs').place((a,b,c,col,n,k)=>tri(at(a),at(b),at(c),col,tilt(n),k),
        fixture,0,0,0,1,angle+.18)
      cover.vertices=vertexCount()-cover.first
      prop('courier-knot',x+dx,height(x+dx,z+dz)-.057,z+dz,1,angle+Math.PI/2)
    },1)
  }
}

// These base meshes are exported from a Blender scene. Keep artist overrides
// in their usual location so a new bake cannot replace anyone's local edit.
'use strict'
const source=require('node:path').resolve(__dirname,'../art/life')
const limits={'lost-pram':1200,'wheelchair':1150,'stitched-rabbit':540,'toy-tug':420,
              boombox:550,letterboxes:400,'returned-mail':150}
function build(name,{palette,tri}){
  const faces=require('./blender-props.cjs').load(name,palette,source)
  if(!faces)throw Error('Missing Blender mesh art/life/'+name+'.json')
  for(const {points,key} of faces)tri(...points,key)
}

function dress({put,small,N,W},silt){
  if(silt){
    // The last passengers never made the crossing. The toy from the
    // lodge turns up again by the waiting-room bench, out of its pram.
    put('lost-pram',46.955,57.05,N+.71)
    small('toy-tug',46.27,56.16,N+.37)
    small('stitched-rabbit',-55.63,-33.38,N-.27,.514)
    small('toy-tug',-54.81,-34.24,.71)
    small('returned-mail',-56.11,-33.395,N+.36,.514)
  }else{
    // Beyond the cold-room access aisle. The dropped correspondence
    // matches a bundle waiting in the sorting rack at Relay 09.
    put('wheelchair',45.869,-26.957,W+.23)
    small('returned-mail',45.23,-25.82,.292)
    small('letterboxes',5.69,56.799,N,1.01)
    small('returned-mail',5.88,56.121,N-.561)
    small('returned-mail',-7.27,55.829,N+.082,.81,.82)
    // Keep the middle slat free for the existing search point.
    small('boombox',-9.84,48.84,W+.062,.456)
  }
}
module.exports={limits,build,dress}

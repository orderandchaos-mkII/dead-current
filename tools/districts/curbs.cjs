// Street elevations. Build the returns and corners in one graph with
// the factory walls. Keep road furniture on the hard side of each plot.
'use strict'
const {frontage}=require('./verges.cjs')
const {C}=require('./mesh.cjs')
const rail={
  'timber-run':'log-crib','dry-wall':'field-stone','brick-run':'brick',
  'verge-rail':'guard-rail','mesh-run':'weldmesh','screen':'tin',
  'short-screen':'tin','compound-wall':'precast'
}
const PI=Math.PI
function furnish(id,i,{part,old,wall}){
  const s=i%2?1:-1
  const field=i%3===0
  const tone=i%3===0?{enamel:C.moss,metal:C.leaf,red:C.plum,cab:C.rust}:i%3===1?
    {enamel:C.smoke,tide:C.iron,fuel:C.rust,cab:C.cream}:{}
  const flood=(x,z,a)=>part('flood-tripod',x,z,a,0,field?{paint:{led:C.mint}}:{})
  const bay=(x,z)=>{
    part('inspection-bay',x,z,0,0,{paint:tone})
    // A desk has two open approaches, sheltered by the back wall.
    wall(i%2?'tin':'weldmesh',x-1.72,z-1.63,x+1.72,z-1.63)
    part('sandbank',x-.46,z+.786)
    old('crate',x+1.141,z-.63)
    if(field)old('fuel-can',x-.485,z-.659)
    else old('toolbox',x-.736,z-.821)
  }
  if(rail[id]){
    const a=frontage[id][0]*.5-.484
    // Leave two human-scale breaches through the long enclosures. Keep
    // the joins centred on the missing panel's real end posts.
    if((id==='compound-wall'||id==='screen')&&i%3!==1){
      const u=i%2?-3.74:0,v=u+3.74
      wall(rail[id],-a,0,u,0)
      if(id==='compound-wall')wall('breach',u,0,v,0)
      wall(rail[id],v,0,a,0)
    }else if((id==='dry-wall'||id==='timber-run')&&i%3===0){
      wall(rail[id],-a,0,-1.74,0)
      wall('field-gate',-1.74,0,1.74,0)
      wall(rail[id],1.74,0,a,0)
    }else wall(rail[id],-a,0,a,0)
    return
  }
  switch(id){
    case 'inspection-post':
      bay(-2.673,0)
      part('boom',.672,.117)
      part('sandbank',3.861,1.248)
      if(field)part('danger-post',4.103,-1.029)
      else flood(3.967,-.733,-.373)
      break
    case 'lit-bay':
      bay(-.646,0)
      part('danger-post',2.302,.089)
      break
    case 'checkpoint':
      part('boom',-.439,-.083)
      part('danger-post',-1.42,.488)
      break
    case 'warning':part('danger-post');break
    case 'searchlight':
      flood(-1.263,-.338,.273)
      part('sandbank',.986,.32,-.146)
      break
    case 'site-power':
      part('gen-trailer',-.957,-.201,0,0,{paint:tone})
      if(field)part('danger-post',1.993,-.5)
      else flood(1.931,-.56,-.41)
      old('fuel-can',1.483,.783,0,.36)
      break
    case 'sandbags':part('sandbank');break
    case 'picket':
      part('sandbank',-2.497,.372)
      part('sandbank',-.321,.376)
      part('boom',1.434,-.416)
      break
    case 'caution':case 'road-barrier':
      part('danger-post',-1.833,0)
      part('divider',.751,.029)
      break
    case 'scrap-wall':
      wall('precast',-5.79,-1.257,-1.96,-1.257)
      wall('breach',-1.96,-1.257,1.93,-1.257)
      wall('precast',1.93,-1.257,5.79,-1.257)
      part('tyre-pile',-3.282,.291)
      part('tyre',-4.492,.612)
      part('spall',3.513,.591,.113)
      break
    case 'brick-return':
      wall('brick',-4.489,-1.351,4.489,-1.351)
      wall('brick',s*4.489,-1.351,s*4.489,1.342)
      part('park-seat',s*2.295,-.386,0,0,{paint:tone})
      part('handbills',s*1.143,.684,.399)
      break
    case 'yard-return':
      wall('precast',-8.12,-1.934,3.82,-1.934)
      wall('weldmesh',3.82,-1.934,8.12,-1.934)
      wall('tin',-8.12,-1.934,-8.12,1.95)
      wall('weldmesh',8.12,-1.934,8.12,1.95)
      part('dustcart-bin',-6.573,-.851,.12,0,{paint:tone})
      part('sacks',-5.153,.362,.032)
      part('pipe-pair',5.893,-.568,PI/2)
      if(!field)old('cable-reel',5.268,.863)
      break
    case 'pasture':
      wall('field-stone',-6.138,-.628,-1.856,-.628)
      wall('field-gate',-1.856,-.628,1.856,-.628)
      wall('field-stone',1.856,-.628,6.138,-.628)
      old('milk-crate',s*2.97,.374)
      old('milk-crate',s*3.94,.412)
      break
    case 'refuse':
      part('dustcart-bin',-.801,-.384,.053,0,{paint:tone})
      part('sacks',1.109,.033,-.133)
      part('handbills',-.42,.752,-.431)
      break
    case 'recycling':
      part('roll-cage',-1.373,-.32)
      part('sacks',.082,.532)
      old('bin',1.468,-.368)
      old('bottle-crate',1.333,.485)
      break
    case 'rest':
      part('park-seat',-.438,-.198)
      old('bin',1.875,-.17)
      part('handbills',.813,.39,.127)
      break
    case 'hold':
      part('twin-seat',-.533,-.3)
      old('milk-crate',.596,.439)
      break
    case 'oil-store':
      for(let j=-2;j<=2;j++)old('drum',.914*j,-.478)
      old('fuel-can',-1.193,.633,0,.183)
      old('fuel-can',-.484,.616)
      part('tyre',1.515,.648)
      break
    case 'pump-repair':
      part('tow-pump',-.859,-.19)
      part('tyre-pile',1.191,-.437)
      old('toolbox',1.113,.817)
      break
    case 'chocks':
      part('pipe-pair',-1.994,-.287,PI/2)
      part('tyre-pile',2.768,-.283)
      old('pallet',1.067,-.244)
      old('fuel-can',2.135,.771)
      break
    default:throw Error('Missing frontage '+id)
  }
}
module.exports={furnish}

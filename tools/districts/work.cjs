// Reuse the old game kit at its measured scale. Dimensions come from
// the same vertices as the mesh. Ground-level props have a solid foot,
// stacked pieces can only intercept above the object underneath.
'use strict'
const props=require('../prop-kit.cjs'),{install}=require('./catalogue.cjs')
const {chain}=require('./series.cjs')
const {C,tint}=require('./mesh.cjs')
const sizes=new Map(),PI=Math.PI
function legacy(ctx,f,id,x=0,z=0,y=0,turn=0,size=1,solid=true){
  let dims=sizes.get(id)
  if(!dims){
    const pts=props.mesh(id).flatMap(t=>t.points)
    dims=[0,1,2].map(j=>{
      const a=pts.map(p=>p[j])
      const hi=Math.max(...a),lo=Math.min(...a)
      return {a:lo,b:hi,c:(lo+hi)*.5,d:hi-lo}
    })
    sizes.set(id,dims)
  }
  const [w,h,d]=dims,g=f.local(x,z,turn,y-h.a*size)
  const [a,b,c]=g.pt(0,0,0)
  ;(ctx.stock??=[]).push([id,a,c,g.theta,w.d*size,d.d*size,b])
  g.prop(id,0,0,0,size)
  if(solid&&h.d*size>.27)
    ctx.hull(g,w.c*size,d.c*size,w.d*size*.9,d.d*size*.91,h.d*size*.96,y)
  return y+h.d*size
}
function yardBox(ctx,f,x,z,yOffset,pool){
  ;(ctx.yardContainers??=[]).push({f:f.local(x,z),yOffset,pool})
}
const bounds={car:[6.72,2.41],van:[6.49,2.91],truck:[7.71,3.29],seat:[2.44,1.03],sign:[2.44,.52],
  lamp:[.62,.72],divider:[6.28,1.11],tractor:[4.35,2.47],cab:[2.48,1.57],drum:[3.8,1.83],
  welder:[3.71,1.99],repair:[4.31,2.14],bin:[2.18,1.32],pallet:[4.59,2.31],tyres:[2.13,1.18],
  tyrework:[4.61,2.55],pump:[3.87,2.44],stack:[5.34,2.78],pipes:[4.55,3.04],
  ruin:[7.42,4.12],rubble:[3.27,2.4],cable:[3.84,2.01],crates:[3.61,1.64],chest:[3.89,2.03],
  stop:[6.23,2.46],flag:[3.56,1.1],pole:[.7,.78],bore:[9.06,3.21],outfall:[5.03,3.2],arch:[6.91,4.13]}
const cars=[
  {},{enamel:C.iron,bleached:C.smoke,pink:C.cream,red:C.gold},
  {enamel:C.moss,bleached:C.leaf,pink:C.cream,red:C.chalk},
  {enamel:C.clay,bleached:C.rust,pink:C.gold,red:C.plum},
  {enamel:C.smoke,bleached:C.blue,pink:C.chalk,red:C.iron}]
function work(ctx,f,id,index=0){
  const {hull}=ctx
  const part=(id,x=0,z=0,turn=0,y=0,style={})=>install(ctx,f.local(x,z,turn,y),id,style)
  const old=(...args)=>legacy(ctx,f,...args)
  const s=index%2?1:-1
  const frame=(x,z,w,d)=>{const [i,,j]=f.pt(x,0,z);ctx.shadow(i,j,w,d,1.24,.51)}
  switch(id){
    case 'stop':
      part('shelter',-.536)
      part('stop-07',2.28,.55)
      break
    case 'flag':
      part('stop-07',.96,.23)
      part(index%3?'park-seat':'twin-seat',-.617,-.092)
      break
    case 'lamp':part('swan-lamp');break
    case 'sign':part('fingerpost');break
    case 'pole':part('line-pole',0,0,PI/2);break
    case 'seat':part(index%4?'park-seat':'twin-seat');break
    case 'car':
      // The search position 3.204 m behind the hinge stays in the bay.
      part('saloon-86',s*.76,0,s*PI/2,0,{paint:cars[index%cars.length]})
      frame(0,0,3.8,2.18)
      break
    case 'van':
      part('line-van',s*.535,0,s*PI/2)
      part('tyre-pile',-s*2.394,.014,s===-1?0:PI)
      break
    case 'truck': {
      const g=f.local(0,0,s*PI/2)
      install(ctx,g,'flatbed')
      if(index%4===1){
        const box=g.local(0,.821,0,1.219)
        install(ctx,box,'pipe-pair',{scenery:true})
        hull(g,0,.821,1.18,2.811,2.367,1.219)
      }else if(index%4){
        for(let j=0;j<3;j++){
          const z=-.391+j*1.18
          const y=legacy(ctx,g,'pallet',0,z,1.219)
          legacy(ctx,g,'crate',0,z,y)
        }
      }
      break
    }
    case 'divider':chain(ctx,f.local(-3.086,0),['divider','divider'],'right','left');break
    case 'tractor':old('tractor',0,0,0,s*PI/2);break
    case 'live-booth':case 'cab':{
      const wired=id==='live-booth'
      legacy(ctx,f,'phone-booth',-.526,0,0,0,1,!wired)
      if(wired)require('./switchboard.cjs').booth(ctx,f.local(-.526,0))
      old('bin',.787,.19,0,.14)
      ctx.lamp(f,-.47,.42,2.04,2)
      break
    }
    case 'bin':
      old('bin',-.602,.016)
      old('trash',.411,.243,0,.12)
      old('milk-crate',.63,-.36)
      break
    case 'tyres':part('tyre-pile',-.62);part('tyre',.623);break
    case 'tyrework':
      old('motorbike',.57,-.29,0,PI/2+.11)
      part('tyre-pile',-1.721,-.37)
      part('tyre',-.91,.62)
      old('oil-pan',.69,.67)
      break
    case 'repair':case 'welder': {
      old(id==='repair'?'generator':'welder',-.14,.16,0,.074)
      old('gas-bottle',1.28,-.18)
      old('gas-bottle',.846,-.27)
      const y=old('rolling-cabinet',-1.183,-.35)
      yardBox(ctx,f,-1.165,-.323,y,'Service')
      break
    }
    case 'drum':
      // These are 720 mm steel drums. A normal shipping pallet holds one
      // across this axis. Four on a single pallet would hang in the air.
      for(const x of [-1.25,0,1.25]){
        const y=old('pallet',x,-.318)
        if(x===0)yardBox(ctx,f,x,-.318,y,'Drum')
        else old('drum',x,-.318,y,x*.53)
      }
      old('fuel-can',-.664,.54,0,.34)
      old('fuel-can',.124,.54,0,-.18)
      break
    case 'pallet':case 'chest':case 'crates':
      for(const x of [-1.045,.267]){
        let y=old('pallet',x,-.29)
        if(id==='pallet')for(let n=0;n<2;n++)y=old('pallet',x,-.29,y)
        if(x>0&&id!=='pallet'){
          yardBox(ctx,f,x,-.29,y,'Freight')
        }else{
          y=old('crate',x,-.29,y)
          if(x<0)old('crate',x,-.29,y)
        }
      }
      old('hand-truck',1.385,.234,0,-.25)
      old('bottle-crate',-.517,.452)
      break
    case 'pump':
      old('water-pump',.886,.316)
      old('generator',-.946,-.3)
      old('fuel-can',-.52,.594,0,.284)
      break
    case 'cable':
      old('cable-reel',-1.17,-.449)
      old('cable-reel',.147,-.36)
      old('service-lamp',1.143,.2)
      yardBox(ctx,f,-.515,.526,0,'Service')
      break
    case 'pipes':
      part('pipe-pair',0,-.727,PI/2)
      old('cable-reel',.73,.721)
      old('drum',-.79,.716)
      break
    case 'ruin':case 'arch':
      part('viaduct',-.375,.022)
      if(id==='ruin')part('rubble',1.1,.64)
      break
    case 'rubble':part('rubble');break
    case 'bore':case 'outfall':{
      const active=id==='bore'
      chain(ctx,f.local(active?-3.903:-2.333,0,-PI/2,1.173),
           active?['drain-straight','main-bore']:['grate','main-bore'])
      break
    }
    case 'stack':{
      // Crossed sleepers, four layers and triangular chocks, two stamped ends.
      for(const x of [-1.77,1.77])f.box(x,0,0,.294,.178,2.755,C.wood,13)
      for(let j=0;j<4;j++)for(let i=0;i<5-j;i++){
        const y=.407+.391*j,z=(i-2+j/2)*.457,x=(((i*3+7*j+index)%7)-3)*.057
        f.pipe([x-2.38,y,z],[x+2.38,y,z],.225,tint(C.wood,.751+.11*((i+j)%4)),13,8)
        for(const r of [-1,1]){
          const a=x+r*2.38
          f.pipe([a,y,z],[a+.019*r,y,z],.196,C.clay,13,7,.187,true)
          if((i+j)%4===1)f.box(a+r*.034,y-.044,z,.026,.088,.189,C.gold)
        }
      }
      hull(f,0,0,4.91,2.287,1.072)
      hull(f,0,0,4.88,1.324,.41,1.072)
      hull(f,0,0,4.88,.46,.347,1.482)
      break
    }
    default:throw Error('Unknown job '+id)
  }
}
module.exports={bounds,legacy,work,yardBox}

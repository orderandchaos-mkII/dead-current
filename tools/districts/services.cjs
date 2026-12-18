// Occupied plots between the marked premises. Each entry in pads.cjs has
// an address and a use. The local search may slide along this block to
// clear doors, drives and the drainage ditch. It cannot move across town.
'use strict'
const {pads}=require('./pads.cjs')
const {verges,frontage}=require('./verges.cjs')
const {furnish}=require('./curbs.cjs')
const {C}=require('./mesh.cjs')
const {legacy,work,bounds}=require('./work.cjs')
const {install}=require('./catalogue.cjs')
const {chain,joinery}=require('./series.cjs')
const {wire}=require('./spans.cjs')
const PI=Math.PI
const lots={
  ...frontage,
  sub:[11.4,8.2],line:[5.85,4.75],circuit:[5.4,4.3],grid:[4.2,4.55],end:[2.7,1.12],
  fuse:[3.42,1.19],monitor:[3.47,1.53],plant:[6.49,4.64],rack:[4.12,1.96],
  racks:[3.82,1.97],rings:[4.28,1.47],winch:[3.96,2.02],tow:[3.7,2.68],
  low:[12.74,1.03],gatefarm:[13.15,1.06],gate:[12.98,1.1],
  shell:[10.03,4.42],mill:[10.19,7.41],factory:[10.34,8.08],spall:[5.1,2.7],
  cold:[6.1,6.73],stacked:[6.02,6.91],freight:[4.76,6.89],container:[6.9,3.04],
  inspection:[5.34,3.94],office:[4.5,3.39],cabin:[4.96,3.62],bay:[9.25,4.87],
  tower:[4.17,2.86],steam:[17.62,2.1],gantry:[10.52,2.07],silo:[4.91,4.19],
  grain:[6.88,4.15],foundry:[7.11,4.81],burner:[4.35,3.67],boxes:[4.28,2.09],
  fold:[9.8,5.57],shedfarm:[7.17,5.04],coop:[4.34,3.82],fruit:[3.92,2.06],
  bales:[7.6,3.83],paper:[4.37,3.2],shop:[4.42,2.84],trolley:[3.18,1.97],
  bikes:[4.33,2.47],letter:[3.36,1.34],bottles:[3.26,2.26],cooler:[3.43,2.37],
  garage:[7.16,5.28],shed:[7.19,5.18],kiln:[6.88,7.19],windpump:[9.97,4.26],
  haycart:[3.41,6.21],graves:[3.86,2.88],plots:[8.2,3.13],votive:[2.06,1.57],trough:[3.81,1.86],
  sleepers:[3.1,1.02],'home-signal':[1.45,1.87],skip:[2.55,4.43],
  'live-booth':bounds.cab,'call-post':[2.81,3.15],dispatch:[3.31,3.38],'trip-post':[1.76,3.26],hoist:[4.26,5.91],
  'quay-spur':[27,3.91],'bond-spur':[21,3.91]
}
const alias={pallets:'pallet',booth:'cab',wood:'stack',weld:'welder'}
const widthOf=id=>lots[id]||bounds[alias[id]||id]
function stage(ctx,fences,f,id,index){
  const part=(id,x=0,z=0,theta=0,y=0,style)=>install(ctx,f.local(x,z,theta,y),id,style)
  const old=(...a)=>legacy(ctx,f,...a)
  const job=(id,x=0,z=0,t=0)=>work(ctx,f.local(x,z,t),id,index)
  const wall=(id,x,z,u,v)=>{
    const [a,,b]=f.pt(x,0,z),[c,,d]=f.pt(u,0,v)
    fences.run([a,b,c,d],()=>({id}),4)
  }
  const feed=(x,z,rx,rz)=>{
    for(let j=-1;j<=1;j++)
      wire(f,[x+j*1.094,7.366,z+.119],[rx+j*.694,3.072,rz+.329],.44,.028,C.tar,5)
  }
  const variant=[{}, {enamel:C.moss,bleached:C.smoke,red:C.gold},
    {enamel:C.rust,teal:C.iron,bleached:C.cream},{enamel:C.iron,bleached:C.smoke,red:C.rust}]
  const paint=n=>({paint:variant[(index+n)%variant.length]})
  if(frontage[id])return furnish(id,index,{part,old,wall})
  switch(id){
    case 'sub':
      // Three sides screened. The way in on the fourth is on the left
      // so the transformer blocks a shot from the lane to the cable pit.
      wall('weldmesh',-5.35,-3.76,5.35,-3.76)
      for(const x of [-5.35,5.35])wall('weldmesh',x,-3.76,x,3.76)
      wall('weldmesh',5.35,3.76,-.86,3.76)
      part('switch-hut',-2.57,-.927)
      part('distribution',2.16,-.518)
      part('line-pole',2.16,-2.84)
      feed(2.16,-2.84,2.16,-.518)
      part('street-fuse',3.67,2.28)
      part('pillar',2.045,2.36)
      part('porcelain',.41,2.72,0,old('pallet',.41,2.72))
      chain(ctx,f.local(-2.55,1.489),['cable-duct'])
      break
    case 'line':case 'circuit':
      part('distribution',-.803,.489)
      part('line-pole',-.803,-1.636)
      feed(-.803,-1.636,-.803,.489)
      if(id==='line')part('street-fuse',1.889,.347,PI/2)
      else {
        part('porcelain',1.767,.423,PI/2)
        old('cable-reel',1.686,-1.125)
      }
      break
    case 'grid':part('switch-hut',0,-.238,0,0,paint(0));break
    case 'end':
      part('pillar',-.895,0)
      part('pillar',-.092,.057)
      part('pillar',.865,-.11)
      break
    case 'fuse':
      part('street-fuse',-.589,-.049)
      part('pillar',.893,.026)
      break
    case 'monitor':
      part('street-fuse',-.649,-.28)
      old('service-lamp',.811,.278)
      old('toolbox',1.011,-.432)
      break
    case 'plant':
      part('tide-house',-.95)
      part('tide-gauge',1.887,1.83)
      break
    case 'rack':
      part('flood-rack',-.538,-.176)
      old('drum',1.308,.198)
      break
    case 'racks':
      old('parts-rack',-1.086,-.322)
      old('parts-rack',.405,-.322)
      old('hand-truck',1.471,.181,0,-.311)
      old('toolbox',-.338,.531)
      break
    case 'rings':
      part('ring-stand',-.372,-.263)
      part('tide-gauge',1.697,.281)
      old('milk-crate',-.455,.396)
      break
    case 'winch':
      part('chain-winch',-.784)
      part('tide-gauge',1.413,-.487)
      old('fuel-can',1.144,.438)
      break
    case 'tow':
      part('tow-pump',.69,-.241)
      old('drum',-1.064,-.446)
      old('fuel-can',-1.026,.52)
      break
    case 'gate':case 'gatefarm':case 'low':{
      const mid=id==='gate'?'service-gate':id==='low'?'field-stone':'field-gate'
      const side=id==='gate'?'brick':'field-stone'
      for(const s of [-1,1])wall(side,s*2.098,0,s*6.071,0)
      wall(mid,-2.098,0,2.098,0)
      break
    }
    case 'shell':case 'mill':case 'factory':{
      const d=id==='shell'?1.411:2.787
      part('shell',0,-d)
      if(id!=='shell')part('shell',0,d,PI)
      else part('rubble',-2.688,.781,.073)
      if(id==='factory')job('welder',-2.559,-.43)
      if(id==='mill')job('stack',1.767,.214)
      break
    }
    case 'spall':
      part('spall',0,-.736)
      part('tyre-pile',-1.471,.376)
      part('tyre',-.36,.7)
      old('trash',1.482,.493)
      break
    case 'cold':case 'stacked':case 'freight':case 'container':
      if(id==='container')part('freight-box',-.067,0,PI/2,0,paint(0))
      else if(id==='freight'){
        part('freight-box',-.924,-.185,0,0,paint(0))
        old('pallet-jack',1.347,1.765)
        for(let j=-1;j<=0;j++)old('crate',1.339,j*1.464-.54)
      }else{
        part('freight-box',-1.399,-.16,0,0,paint(0))
        part('freight-box',1.399,-.091,PI,0,paint(1))
        if(id==='stacked')part('freight-box',-1.399,-.16,0,2.591,paint(2))
      }
      break
    case 'inspection':case 'office':case 'cabin':{
      part('weigh-office',-.59,0,0,0,paint(0))
      if(id==='inspection'){
        old('parking-meter',1.713,-1.202)
        old('market-scale',1.724,.542,old('crate',1.724,.542))
      }else if(id==='office')old('bin',1.629,-.3)
      else old('cigarette-machine',1.746,.605)
      break
    }
    case 'tower':part('beam-stand',-.312);old('fuel-can',1.698,-.626);break
    case 'steam':case 'gantry':{
      const n=id==='steam'?2:1,h=n*3.51
      chain(ctx,f.local(-h,0,0,3.954),Array(n).fill('steam-rack'),'right0','left0')
      // Flanged risers drop into a common trench on each end.
      for(const s of [-1,1]){
        const x=s*(h+.775)
        f.box(x,0,0,1.837,.276,1.321,C.iron,13)
        ctx.hull(f,x,0,1.783,1.218,.294)
        for(let i=0;i<3;i++){
          const y=3.954+i*.482,u=s*(h+.244+i*.519),c=[C.rust,C.moss,C.chalk][i]
          f.pipe([s*h,y,0],[u,y,0],.228,c,13,10)
          f.pipe([u,y+.169,0],[u,.184,0],.228,c,13,10,.228,true)
          f.pipe([u,.314,0],[u,.543,0],.257,C.smoke,13,10)
          f.pipe([u,1.41,0],[u,1.63,0],.236,C.gold,13,10)
          ctx.hull(f,u,0,.452,.452,y+.19)
        }
      }
      break
    }
    case 'silo':case 'grain':
      part('hopper',id==='grain'?-1.449:-.532,-.091)
      if(id==='grain')old('crate',1.752,.19,old('pallet',1.752,.19))
      else old('drum',1.808,.42)
      break
    case 'foundry':
      part('spall',-1.014,-1.718)
      old('boiler',-1.691,.492)
      job('welder',1.566,.822)
      break
    case 'burner':
      old('boiler',-.692,-.161)
      old('gas-bottle',1.132,-.811)
      old('gas-bottle',1.579,-.948)
      old('fuel-can',1.08,.377)
      break
    case 'boxes':
      job('crates')
      break
    case 'fold':case 'shedfarm':case 'shed':case 'garage':case 'bay':{
      const left=id==='fold'?-1.377:id==='bay'?-1.021:0
      part('implement-shed',left,0,0,0,paint(0))
      if(id==='bay'||id==='garage'){
        old('workbench',left-1.154,-1.108)
        old('motorbike',left-.733,.722,0,PI/2)
        old('oil-pan',left+.746,1.57)
        if(id==='bay')old('rolling-cabinet',3.442,-.76)
      }else if(id==='fold'){
        part('rolls',left-.842,-.167)
        part('coop',3.373,-.898)
      }else if(id==='shedfarm'){
        old('tractor',left-.868,.017)
      }else job('crates',left-.854,-.731)
      break
    }
    case 'coop':
      part('coop',-.794,-.621)
      part('windfalls',1.219,.422)
      old('milk-crate',.969,-.34)
      break
    case 'fruit':
      part('windfalls',-.713,-.26)
      part('windfalls',.837,-.26,0,0,paint(1))
      old('milk-crate',-.31,.585)
      old('milk-crate',.52,.537)
      break
    case 'bales':
      part('rolls',-1.831,-.381)
      part('rolls',1.71,.366,-.07)
      break
    case 'paper':case 'shop':
      part('news',-.697,-.339)
      if(id==='shop')old('cigarette-machine',1.269,.013)
      else {old('folding-chair',1.319,.619,0,.26);old('carton',1.212,-.362)}
      break
    case 'trolley':
      part('roll-cage',-.884,-.293)
      part('roll-cage',.486,-.18,-.189)
      old('shopping-basket',.679,.611)
      break
    case 'bikes':
      for(let j=-1;j<=1;j++)old('motorbike',j*1.379,0,0,.158-.111*j)
      break
    case 'letter':
      f.box(-.537,0,-.12,1.677,1.672,.44,C.plum,13)
      ctx.hull(f,-.537,-.12,1.63,.439,1.67)
      old('letterboxes',-.54,.33,.588,0,1,false)
      old('bin',.97,0)
      break
    case 'bottles':
      part('redemption',-.913,-.211)
      for(let j=-1;j<=0;j++)old('bottle-crate',.72,j+.376)
      break
    case 'cooler':
      old('chest-freezer',-.734,-.482)
      old('chest-freezer',.973,-.482)
      old('milk-crate',-.108,.617)
      break
    case 'call-post':case 'dispatch':case 'trip-post':case 'hoist':
      require('./switchboard.cjs').live(ctx,f.local(0,id==='hoist'?-.991:-.553),id)
      break
    case 'kiln':case 'windpump':case 'haycart':case 'trough':case 'votive':
    case 'graves':case 'sleepers':case 'home-signal':case 'skip':
      part(id,0,0,0,0,id==='skip'?paint(1):{});break
    case 'plots':
      part('graves',-2.048)
      part('graves',2.048,.024,0,0,{paint:{cast:C.smoke,basalt:C.ink}})
      break
    case 'quay-spur':case 'bond-spur':require('./waterfront.cjs').siding(ctx,f,id);break
    default:job(alias[id]||id)
  }
}

function closest(roads,x,z){
  let nearest,q=Infinity
  for(const r of roads){
    const dx=r.p.x-r.a.x,dz=r.p.y-r.a.y
    const t=Math.max(0,Math.min(1,((x-r.a.x)*dx+(z-r.a.y)*dz)/(r.length*r.length)))
    const u=r.a.x+t*dx-x,v=r.a.y+t*dz-z
    const gap=Math.hypot(u,v)-r.w/2
    if(gap>=q)continue
    const theta=r.theta+(v*dx-u*dz>0?0:PI)
    nearest={theta,gap,id:r.id}
    q=gap
  }
  return nearest
}
function sites(key){
  const list=[]
  for(const [area,rows] of [...Object.entries(pads[key]),...Object.entries(verges[key])])for(const [id,x,z,a] of rows){
    const [w,d]=widthOf(id)
    list.push({area,id,x,z,w,d,theta:a*PI/180})
  }
  return list
}
function reserve(ctx){
  for(const [[u,v],,theta] of ctx.rows.cameras)
    ctx.claim(ctx.mesh.frame(500-v,u+275,theta).local(4.2,0),9.8,3.76)
  for(const {area,id,x,z,w,d,theta} of ctx.pads){
    const f=ctx.mesh.frame(x,z,theta)
    if(!ctx.footprint(f,w,d))throw Error('Occupied plot '+[area,id,x,z])
    if(!ctx.flat(f,w,d))throw Error('Grade at '+[area,id,x,z])
    ctx.claim(f,w,d)
  }
}
function services(ctx){
  const fences=joinery(ctx)
  for(const [i,{area,id,x,z,w,d,theta}] of ctx.pads.entries()){
    const f=ctx.mesh.frame(x,z,theta)
    const edge=closest(ctx.line,x,z)
    ctx.groups.push([id,x,z,w,d,theta,edge.id,area])
    ctx.mesh.begin(0,'service lots')
    stage(ctx,fences,f,id,i)
  }
  fences.commit()
}
module.exports={reserve,services,closest,sites}

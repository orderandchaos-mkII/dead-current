// The corner shop (K-066) and its island share a driveway. The old
// calibration stripe runs around the canopy and over the cashier's hatch.
'use strict'
const {C}=require('./mesh.cjs')
const {legacy}=require('./work.cjs')
const {pavements}=require('./addresses.cjs')
const PI=Math.PI
function cashier(ctx,f,w,d,H,mass){
  const len=d-.29,centre=(d-len)/2,u=(w-.29)/2
  mass(u,centre,.29,len,1.03)
  mass(u,centre,.29,len,H-2.59,2.59)
  for(const s of [-1,1])mass(u,centre+s*(len-2.09)/2,.29,2.09,1.56,1.03)
  const hatch=f.local(w/2,centre,-PI/2)
  for(const j of [-1,0,1])hatch.box(j*(len-4.18)/2,1.04,0,.078,1.55,.31,C.ink,13)
  hatch.box(0,.977,0,len-3.83,.093,.71,C.rust)
  hatch.box(0,2.59,0,len-3.89,.136,.91,C.ink)
  hatch.box(0,2.573,.33,len-4.14,.046,.12,C.mint,1)
  hatch.box(0,3.19,.079,d,.192,.229,C.rose,1)
  hatch.prop('terminal',-1.1,1.07,-.13,.67,PI)
  ctx.lamp(hatch,0,-.28,2.36,2)
}
function forecourt(ctx){
  if(ctx.key!=='K')return
  const {mesh,hull,claim}=ctx
  const corner=ctx.b.plan.houses.find(h=>h.id==='K-066')
  const x=corner.x+11.93,z=corner.y+.49
  const f=mesh.frame(x,z)
  mesh.begin(0,'filling station')
  const w=12.33,d=7.7,H=4.16
  // Pump faces look down the two through lanes, leaving both entrances
  // wide enough for the long fuel lorry and a footpath to the station.
  claim(f,12.91,10.77)
  pavements(ctx,f,18,11.8)
  f.box(0,-.009,0,w+.7,.028,11.38,C.smoke,11)
  for(const s of [-1,1]){
    f.box(0,.019,s*4.42,w+.28,.012,.09,C.chalk)
    for(let j=-1;j<=1;j++)
      f.box(j*4.17,.019,s*3.19,2.31,.014,.081,C.gold)
  }
  f.box(0,.013,0,10.48,.118,1.25,C.iron,3)
  f.box(0,.131,0,10.42,.042,1.21,C.chalk,3)
  for(const s of [-1,1]){
    const col=s*4.26
    f.box(col,.16,0,.52,H-.16,.68,C.chalk,55)
    f.box(col,.17,0,.62,.58,.77,C.tar,13)
    f.box(col,.75,0,.62,.12,.77,C.rose,13)
    hull(f,col,0,.65,.78,H)
    legacy(ctx,f,'fuel-pump',s*1.92,0,.173,s<0?PI:0,1.07,false)
    hull(f,s*1.92,0,1.03,.76,1.98)
    // Bollards protect the vulnerable corners of each fuel island.
    for(const sign of [-1,1]){
      const u=s*4.98,v=sign*.45
      f.pipe([u,.16,v],[u,.99,v],.09,C.ink,13,6,.09,true)
      f.pipe([u,.73,v],[u,.91,v],.097,C.gold,13,6)
      hull(f,u,v,.18,.18,.99)
    }
    f.box(0,.036,s*.617,10.47,.062,.047,C.rust)
    f.box(0,H-.136,s*2.01,5.6,.136,.59,C.iron,13)
    f.box(0,H-.17,s*2.01,5.24,.037,.36,C.mint,1)
    ctx.lamp(f,0,s*2.03,H-.43,2)
  }
  const band=(y,h,edge,paint,m)=>{
    const u=w/2+edge,v=d/2+edge,r=.49
    const a=[[-u,-v+r],[-u+r,-v],[u-r,-v],[u,-v+r],[u,v-r],[u-r,v],[-u+r,v],[-u,v-r]]
    for(let j=0;j<8;j++){
      const [x,z]=a[j],[X,Z]=a[(j+1)%8]
      f.rect([x,y,z],[x,y+h,z],[X,y+h,Z],[X,y,Z],paint,m)
      if(y===H)mesh.tri(f.pt(0,H,0),f.pt(x,H,z),f.pt(X,H,Z),C.iron,[0,-1,0])
      if(y+h>=H+.786)mesh.tri(f.pt(0,y+h,0),f.pt(X,y+h,Z),f.pt(x,y+h,z),C.tar,[0,1,0])
    }
  }
  band(H,.096,0,C.tar,13)
  band(H+.096,.148,.019,C.rose,1)
  band(H+.244,.476,0,C.cream,13)
  band(H+.72,.074,.069,C.tar,13)
  hull(f,0,0,w,d,.81,H)
  ctx.rows.cover.push([...ctx.world(f,0,0),w,d,0,1])
  // The price totem on the road ends the view from the bus shelter.
  const sign=f.local(5.71,4.9)
  sign.box(0,.014,0,.43,5.87,.41,C.iron)
  hull(sign,0,0,.45,.44,5.87)
  sign.box(0,2.49,0,1.85,3.91,.47,C.tar,13)
  sign.box(0,5.03,0,1.63,1.19,.54,C.cream,13)
  sign.box(0,5.68,0,1.48,.26,.589,C.rose,1)
  for(const y of [2.81,3.55,4.29])for(const dir of [-1,1]){
    sign.box(-.52,y,dir*.251,.23,.34,.049,y<3?C.mint:C.gold,1)
    for(let j=0;j<3;j++)sign.box(-.062+j*.286,y,dir*.251,.173,.327,.052,C.smoke,13)
  }
  ctx.groups.push(['forecourt',x,z,w,d,0,31,'Filling station'])
  ctx.fuel={f,x,z,corner}
}
module.exports={cashier,forecourt}

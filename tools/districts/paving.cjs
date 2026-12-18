// Make each side of a street independently. Never run a sill or
// white stripe across the mouth of another street or a siding.
'use strict'
const {C,tint}=require('./mesh.cjs')
const {install}=require('./catalogue.cjs')
function paint(f,a,b,y,z,w,c){
  if(b-a<.09)return
  f.rect([a,y,z-w/2],[a,y,z+w/2],[b,y,z+w/2],[b,y,z-w/2],c,3,[0,1,0])
}
function motorway(ctx,f,l){
  const on=l.deck,y=on?.078125:.015625
  // Suppress centre markings on narrow yard drives with no second
  // running lane. Worn road paint has no extruded side faces.
  if(l.w>6)for(const [start,end] of l.dashes){
    const count=Math.max(1,Math.round((end-start)/6.35))
    const period=(end-start)/count,len=Math.min(2.83,period*.62)
    for(let j=0;j<count;j++){
      const pos=start+period*(j+.5)
      paint(f,pos-len/2,pos+len/2,y,0,.141,j%3?C.chalk:tint(C.chalk,.86))
    }
  }
  for(const {side,v,kerb,edge} of l.verges){
    if(!on)for(const [a,b] of kerb){
      const count=Math.ceil((b-a)/2.81)
      const n=(b-a)/count
      for(let j=0;j<count;j++){
        const x=a+(j+.5)*n
        const col=tint(C.smoke,.88+.09*((j*7+l.id)%3))
        f.box(x,-.046,v,n-.021,.153,.264,col,3)
        // The scupper lies in the 35 cm gutter between the kerb and paint.
        // Recessed grates stop at driveways and cannot cross a cut kerb.
        if(n>=1.33 && (j+l.id)%7===1)
          install(ctx,f.local(x,v-side*.301),'gully',{depth:.587,value:.79})
      }
    }
    if(l.w>6)for(const [a,b] of edge)
      paint(f,a,b,y,v-side*.53,.092,C.chalk)
  }
}
// Build the underside, both vertical edges and the walking surface
// from a single mitred section. All coordinates are snapped to 1/64 m
// with the same endpoints in the two batches either side of a bend.
function strip(f,a,b,r,base,height,pigment,m=3,shift=0,endA=false,endB=false){
  const p=(end,y,v)=>[end.x+end.s*(v+shift),y,v+shift]
  const top=base+height
  const A=p(a,top,-r),B=p(a,top,r),D=p(b,top,r),E=p(b,top,-r)
  f.rect(A,B,D,E,pigment,m,[0,1,0])
  f.rect(p(a,base,-r),A,E,p(b,base,-r),tint(pigment,.64),m,[0,0,-1])
  f.rect(B,p(a,base,r),p(b,base,r),D,tint(pigment,.72),m,[0,0,1])
  if(endA)f.rect(A,p(a,base,-r),p(a,base,r),B,pigment,m,[-1,0,0])
  if(endB)f.rect(p(b,base,-r),E,D,p(b,base,r),pigment,m,[1,0,0])
}
function pavement(ctx,l){
  const {a,theta,w,id,length}=l
  const f=ctx.mesh.frame(a.x,a.y,theta)
  const start={x:0,s:l.head},end={x:length,s:-l.tail}
  const board=l.type==='board',rail=l.type==='rail'
  if(l.deck&&!board)strip(f,start,end,w*.5+.196,-.331,.381,l.paved?[.136,.149,.193]:C.iron,72,0,l.first,l.last)
  if(l.paved)motorway(ctx,f,l)
  if(board){
    for(const [lo,hi] of l.planks){
      const left=lo===0?l.head:0,right=hi===length?-l.tail:0
      const edge=x=>({x,s:left+(right-left)*(x-lo)/(hi-lo)})
      const r=w/2+.032
      strip(f,edge(lo),edge(hi),r+.031,-.21,.242,C.tar,3,0,true,true)
      const m=hi-lo,count=Math.ceil(m/.549)
      for(let j=0;j<count;j++){
        const x=lo+j*m/count,y=lo+(j+1)*m/count
        const col=j%13===0?C.iron:tint(C.wood,.675+.042*((id+j*5)%7))
        const A=edge(x),B=edge(y)
        f.rect([x-A.s*r,.063,-r],[x+A.s*r,.063,r],[y+B.s*r,.063,r],[y-B.s*r,.063,-r],col,71,[0,1,0],
          [[0,0,0],[0,255,0],[255,255,0],[255,0,0]])
      }
      for(const dir of [-1,1])strip(f,edge(lo),edge(hi),.056,-.19,.28,C.iron,13,dir*(r-.007),true,true)
      for(const x of [lo,hi]){
        if(x===0&&(!l.first||l.head)||x===length&&(!l.last||l.tail))continue
        const dir=x===lo?1:-1
        f.box(x+dir*.127,.026,0,.25,.071,r*2+.084,C.iron,13)
        for(const s of [-1,1])paint(f,x+dir*.128-.062,x+dir*.128+.062,.11,s*(r-.158),.18,C.gold)
      }
    }
    if(l.hub){
      const x=l.hub==='a'?0:length
      f.pipe([x,-.14,0],[x,.121,0],1.83,C.iron,13,12,1.81,true)
      f.pipe([x,.121,0],[x,.14,0],1.551,C.wood,3,12,1.48,true)
    }
  }
  if(rail){
    const y=l.deck?.05:0
    for(const [a,b] of l.sleepers)for(let x=a+.128;x<b-.12;x+=.864)
      f.box(x,y,0,.215,.045,2.73,C.wood,3)
    for(const s of [-1,1]){
      strip(f,start,end,.115,y,.056,C.tar,13,s*.81,true,true)
      strip(f,start,end,.058,y+.056,.042,C.smoke,13,s*.81,true,true)
    }
    if(!l.deck){
      // At a level crossing the rail remains visible but the sleepers
      // disappear into a pair of short steel flangeways.
      const {runs}=require('./junctions.cjs')
      const free=runs(l,0,.51,t=>t.paved,0,.012)
      let x=0
      for(const [a,b] of [...free,[length,length]]){
        if(a-x>.7)for(const s of [-1,1])
          paint(f,x,a,.016,s*.81,.51,C.tar)
        x=b
      }
    }
  }
}
module.exports={pavement,paint,strip}

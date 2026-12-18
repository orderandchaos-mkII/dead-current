// Greenery rooted in the wet seams of the high street. Preserve the
// mechanical clearances at the hinge posts, on the paving and under wires.
// No alpha cards. Folded leaves share wind with the existing canopy mesh.
'use strict'
const {C,tint,convert}=require('./mesh.cjs')
const {shops}=require('./shop-signs.cjs')
const half=Math.PI/2
// Green runs along two unmaintained arcades, the ward, the lodging
// courts and the back edge of the parish. Keep lorry aprons and machine
// doors clear. A number of working tenancies have only a pot or two.
const courts=new Set([
 'K-021','K-025','K-027','K-029','K-031','K-032','K-033','K-035',
 'K-040','K-044','K-046','K-067','K-070','K-095','K-099','K-101',
 'K-107','K-109','K-111','K-115','K-120','K-121','K-122','K-123',
 'K-E01','K-E04','K-E07','K-E12','K-E33','K-E41','K-E48',
 'S-034','S-035','S-036','S-039','S-041','S-043','S-044','S-047','S-048',
 'S-054','S-056','S-058','S-087','S-089','S-090','S-092','S-093','S-094',
 'S-096','S-098','S-099','S-101','S-E04','S-E11','S-E20','S-E39'
])
const leaf=[[.052,.197,.171],[.114,.332,.214],[.273,.483,.127],[.378,.561,.19],[.185,.408,.349]]
const stem=[.109,.194,.102]
const add=(p,v,t=1)=>p.map((n,i)=>n+v[i]*t)
function blade(ctx,f,base,tip,width,col,wind=42){
  const a=f.point(base),b=f.point(tip)
  const u=add(base,tip.map((n,i)=>n-base[i]),.403)
  const c=f.point(add(u,width)),d=f.point(add(u,width,-1))
  const top=f.normal([0,.932,.361])
  const side=f.normal([.34,.646,.678])
  // The tips move furthest, reducing the shearing at the stems.
  ctx.mesh.tri(a,c,b,col,top,4,[[0],[wind*.51],[wind]])
  ctx.mesh.tri(a,b,d,tint(col,.652),side,4,[[0],[wind],[wind*.51]])
}
function garden(ctx,f,seed){
  function roll(){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296}
  function crown(x,y,z,s,fan=false){
    const root=[x,y,z]
    const n=fan?9:16
    for(let j=0;j<n;j++){
      const a=j*2.39+roll()*.43,r=s*(.71+roll()*.37),sx=Math.cos(a),sz=Math.sin(a)
      const k=roll(),l=(.43+.47*k)*r
      const h=r*(1.46-.77*k)
      const colour=tint(leaf[(Math.floor(roll()*5)+j)%5],.76+roll()*.49)
      const point=t=>[x+sx*l*t,y+h*t*(1.86-t*(.771+k*.613)),z+sz*l*t]
      if(!fan){
        blade(ctx,f,root,point(1),[sz*r*.121,.04,-sx*r*.121],colour,91)
        continue
      }
      // Serrated fern frond. Share each base with the centre line.
      let from=root
      for(let t=1;t<=6;t++){
        const p=point(t/6),w=r*(.051+.113*Math.sin(t*.49))
        f.pipe(from,p,r*.012,stem,4,3)
        for(const v of [-1,1]){
          const tip=add(p,[-v*sz*w,-.04*r,v*sx*w])
          blade(ctx,f,from,tip,[sz*r*.051,.023*r,-sx*r*.051],colour,t*12)
        }
        from=p
      }
    }
  }
  function ivy(x,y,z,length,width,dense){
    const n=dense?8:4
    const bend=.164*(roll()-.5)
    for(let j=0;j<n;j++){
      const u=x+width*((j+.19+.57*roll())/n-.5)
      const v=z+.09*roll(),scale=.71+.38*roll()
      const steps=Math.min(16,Math.ceil(length*(.34+.66*roll())/.181))
      let from=[u,y,v]
      // Cap the hanging garden at the true edge of the bracket or parapet.
      f.pipe([u,y-.059,v-.32],from,.031,stem,4,4)
      for(let k=0;k<steps;k++){
        const tip=[u+.093*Math.sin(.791*k+j)+bend*k/7,
             Math.max(.086,y-.185*(k+1)),v+.05*Math.sin(.43*k)]
        const r=scale*(1-.48*k/steps)
        const dx=(k%2?1:-1)*r*(.18+.16*roll())
        f.pipe(from,tip,.022*r,stem,4,3)
        const col=leaf[Math.floor(roll()*leaf.length)]
        blade(ctx,f,from,add(tip,[dx,.016,r*.139]),[.046*r,.103*r,.012],col)
        blade(ctx,f,from,add(tip,[-dx*.51,-.144*r,r*.19]),[.124*r,.013,.025],tint(col,.83))
        if(k%3===0)blade(ctx,f,from,add(tip,[.17*r,.146,r*.286]),[.068,.097,.027],leaf[2])
        if(tip[1]<.09)break
        from=tip
      }
    }
  }
  function tub(x,y,z,r){
    const k=roll(),pot=k<.4?C.clay:k<.72?C.moss:C.plum
    const ring=(a,b,r0,r1,c)=>f.pipe([x,y+a,z],[x,y+b,z],r*r0,c,13,9,r*r1,true)
    ring(-.068,1.66*r,.677,.947,pot)
    ring(1.41*r,1.63*r,.994,1,tint(pot,1.42))
    ring(1.63*r,1.695*r,.842,.85,C.tar)
    crown(x,y+1.65*r,z,r*2.245,true)
    ctx.courtLeaves.push(f.pt(x,y+2.28*r,z))
  }
  function wetSeam(x,n,sign){
    for(let j=0;j<n;j++){
      const u=x+sign*(.528*j+.187*roll()),v=.27+.206*roll()
      const [a,,b]=f.pt(u,0,v),y=ctx.height(a,b)-.036
      if(ctx.tarmac(a,b)||ctx.water(a,b))continue
      crown(u,y,v,(j===0?.665:.228)+.21*roll(),j===0)
      for(let k=0;k<6;k++){
        const angle=roll()*Math.PI*2
        const c=roll()<.51?C.moss:leaf[0]
        const x=u+.39*Math.cos(angle),z=v+.27*Math.sin(angle)
        // Fallen leaves on the paving. Sample each separately on a slope.
        const [l,,h]=f.pt(x,0,z)
        const p=ctx.height(l,h)+.034
        blade(ctx,f,[x,p,z],[x+Math.sin(k)*.144,p+.01,z+.097],[.046,.012,-.012],c,0)
      }
    }
  }
  return {ivy,crown,tub,wetSeam}
}
function urban(ctx){
  const report=ctx.gardens=[]
  ctx.courtLeaves=[]
  for(const [id,r] of ctx.roofs){
    const {f,w,d,H,form,i,doors}=r
    const keep=courts.has(id),shop=shops[id]
    const inhabited=['terrace','shop','clinic','hotel','flats','lodge','arcade','chapel'].includes(form)
    if(!keep&&!shop&&!(inhabited&&i%3!==0))continue
    const seed=(ctx.key==='S'?13377:7311)+i*9769
    const tv=id==='K-031'
    const start=ctx.mesh.offset()
    ctx.mesh.begin(0,'court gardens')
    // The wall shared with the service entrance receives the heaviest
    // growth. Avoid growing across the threshold or the projected sign.
    for(const [j,door] of doors.entries()){
      if(j>1||(!keep&&j))continue
      const W=door.face%2?d:w
      const g=f.local(0,0,door.face*half).local(0,(door.face%2?w:d)*.5)
      const {ivy,tub,wetSeam,crown}=garden(ctx,g,seed+1061*j)
      const sign=door.pos>0?-1:1
      const clear=W*.5+Math.abs(door.pos)-door.width/2
      if(clear<1.32)continue
      const edge=sign*(W*.5-.57),step=door.pos+sign*(door.width*.5+.826)
      const x=clear>=2.47?step:edge
      if(keep){
        if(!shop||j||tv){
          const v=tv&&!j?-.381:0
          ivy(edge-sign*.519+v,H+.334,.36,Math.min(H+.11,j?4.82:3.18),1.71,!!j)
        }
        // Rainwater chains and thick trailing vines over the service awning.
        if(j){
          const u=door.pos+sign*1.17
          ivy(u,3.104,.795,2.243,.656,false)
          ivy(door.pos-sign*.756,3.091,.796,.628,.821,false)
          crown(u,3.012,.42,.52)
        }
        wetSeam(edge,Math.min(6,Math.floor((clear-.54)/.59)),-sign)
      }
      const [u,,v]=g.pt(x,0,.406)
      if(clear>2.06 && !ctx.tarmac(u,v) && !ctx.water(u,v) && ctx.clear(u,v,.252)){
        // Soft pots stay against the wall. No collision or blocking foliage
        // across the navigation corridor. The dense lower leaves are brush.
        const y=ctx.height(u,v)
        tub(x,y,.406,.246+.032*(i%3))
        ctx.rows.bushes.push([...convert(u,v),.626,.568,.863])
      }
      if(!j&&keep&&clear>3.7){
        const s=door.pos+sign*1.41
        ivy(s,3.186,1.352,.882,.376,false)
      }
    }
    if(tv){
      // The lane side is intentionally grown over. Fill the corner beside
      // the boarded shop window, leaving the sign and awning legible.
      const wall=f.local(0,0,-half).local(0,w*.5)
      const bed=garden(ctx,wall,689)
      for(const side of [-1,1]){
        bed.ivy(side*1.514,H+.341,.372,3.82,2.68,true)
        bed.wetSeam(side*.297,5,side)
      }
      bed.crown(1.76,0,.68,1.19,true)
    }
    if(ctx.mesh.offset()>start)report.push([id,(ctx.mesh.offset()-start)/3])
  }
}
module.exports={urban}

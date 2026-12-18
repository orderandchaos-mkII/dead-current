// Developer contact sheet. The photographs are taken by the desktop
// renderer. The top-down visibility pass is only a camera planner.
'use strict'
const {convert}=require('./mesh.cjs')
const {inside}=require('./rim.cjs')
const PI=Math.PI,half=.5,units=2000
const serial=(n,d=2)=>String(n+1).padStart(d,'0')
const az=(a,b)=>Math.atan2(b[1]-a[1],b[0]-a[0])
const dist=(a,b)=>Math.hypot(a[0]-b[0],a[1]-b[1])
const from=([a,b])=>[500-b,275+a]
const toward=(a,b,t)=>[a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t]
const ray=(p,yaw,r)=>[p[0]+Math.cos(yaw)*r,p[1]+Math.sin(yaw)*r]
const pos=({x,y})=>[x,y]
const cell=(x,z)=>Math.floor(x/half)+units*Math.floor(z/half)
const tidy=n=>Math.round(n*10000)/10000
function grid(ctx){
  const {rows,height}=ctx
  const occupied=new Uint8Array(1100*units),top=new Float32Array(1100*units)
  // At eye height, ignore the lintels above entrances. Sample against
  // the actual two-metre triangles. Brush is treated conservatively.
  for(let y=120;y<983;++y)for(let x=224;x<1780;++x)
    top[y*units+x]=height((x+.5)*half,(y+.5)*half)
  function box([a,b,w,d,h,floor=0,sheet=0]){
    if(a>300||floor>1.77)return
    const [x,z]=from([a,b])
    const lo=Math.max(0,Math.floor(2*(x-d/2-.34))),hi=Math.min(units,Math.ceil(2*(x+d/2+.34)))
    const y0=Math.max(0,Math.floor(2*(z-w/2-.34))),y1=Math.min(1100,Math.ceil(2*(z+w/2+.34)))
    const roof=height(x,z)+h+floor
    for(let i=y0;i<y1;i++)for(let j=lo;j<hi;j++){
      const k=i*units+j
      if(!floor)occupied[k]=1
      if(sheet!==-1&&Math.abs((j+.5)*half-x)<d/2+.21&&Math.abs((i+.5)*half-z)<w/2+.21)
        top[k]=Math.max(top[k],roof)
    }
  }
  rows.blocks.forEach(b=>box(b))
  rows.trunks.forEach(b=>box(b))
  rows.bushes.forEach(b=>box(b))
  const free=([x,z])=>x>121&&x<879&&z>67&&z<483&&!occupied[cell(x,z)]&&inside(ctx.boundary,x,z)
  function visible(a,b,lift=1.23){
    const dx=b[0]-a[0],dz=b[1]-a[1],d=Math.hypot(dx,dz)
    const n=Math.ceil(d/.35),h=height(...a)+1.62,dh=height(...b)+lift-h
    const x=a[0]*2,y=a[1]*2,u=dx*2/n,v=dz*2/n
    for(let i=1;i<n-1;i++){
      const block=top[Math.floor(x+i*u)+units*Math.floor(y+i*v)]
      if(block>h+dh*(i/n))return false
    }
    return true
  }
  return {free,visible}
}
function points(ctx,free){
  const {g,b}=ctx
  const samples=[]
  for(const {a,b:p,id} of ctx.lanes){
    const type=b.fabric.kind[id],len=dist(pos(a),pos(p)),n=Math.ceil(len/6)
    const row=b.fabric.routes.find(r=>r.sections.includes(id))
    for(let j=0;j<n;j++){
      const pt=toward(pos(a),pos(p),(j+.5)/n)
      if(!inside(ctx.boundary,...pt))continue
      const lane=type==='road'||type==='service'||type==='rail'
      samples.push({pt,id,type,lane,name:row?.name,theta:az(pos(a),pos(p)),w:len/n,free:free(pt),index:samples.length})
    }
  }
  return samples
}
function survey(ctx){
  const {g,b,pins,d,rows,key,quote}=ctx
  const {free,visible}=grid(ctx)
  const samples=points(ctx,free)
  const tags=ctx.views=[],raw=rows.views=[]
  const cos=Math.cos(28*PI/180)
  // Ignore the two outer degrees, the nearest three metres and the far
  // bank of fog. One diagonal frame may see several short side streets.
  function views(a,angle){
    const u=Math.cos(angle),v=Math.sin(angle),seen=[]
    for(const p of samples){
      const x=p.pt[0]-a[0],z=p.pt[1]-a[1],len=x*x+z*z
      if(len>59*59||len<3*3)continue
      const dot=u*x+v*z
      if(dot<0||dot*dot<cos*cos*len||!visible(a,p.pt))continue
      seen.push(p.index)
    }
    return seen
  }
  const witnesses=samples.map(()=>[])
  // Independent views of a sample must be at least eight metres apart
  // with 40 degrees of parallax around that sample.
  function diverge(p,a,b){
    const ax=a[0]-p[0],ay=a[1]-p[1],bx=b[0]-p[0],by=b[1]-p[1]
    const dot=ax*bx+ay*by
    return (ax-bx)**2+(ay-by)**2>=64&&(dot<=0||dot*dot<.586824*(ax*ax+ay*ay)*(bx*bx+by*by))
  }
  const counts=new Uint8Array(samples.length)
  function record(pt,seen,tag){
    for(const i of seen){
      const list=witnesses[i]
      if(!counts[i])counts[i]=1
      else if(counts[i]===1&&list.some(q=>diverge(samples[i].pt,q.pt,pt)))counts[i]=2
      list.push({pt,tag})
    }
  }
  function add(tag,name,pt,angle,kind,group,pitch=.026,seen,anchor){
    raw.push([convert(...pt),angle,pitch,quote(tag),quote(name)])
    const outdoor=!['hall','floor'].includes(kind)
    const hits=outdoor?(seen||views(pt,angle)):[]
    record(pt,hits,tag)
    const [x,z]=anchor||pt
    tags.push({tag,name,x:tidy(x),z:tidy(z),yaw:tidy(angle),pitch:tidy(pitch),group,kind,n:hits.length})
  }
  function pair(tag,name,a,b,kind,viewA,viewB){
    add(tag+'A',name,a,az(a,b),kind,tag,.018,viewA)
    add(tag+'B',name,b,az(b,a),kind,tag,.018,viewB)
  }
  function landing(p){
    if(free(p))return p
    for(const r of [.65,1.25,1.8,2.5,3.4,4.5,6])for(let k=0;k<16;k++){
      const u=ray(p,k*PI/8,r)
      if(free(u))return u
    }
    throw Error('No clearance at '+p)
  }
  // Compose a view at eye height without moving the original reference
  // pin. Test the roof as well as the two edges of the near elevation.
  // A window across a street is more useful than a view inside a hedge.
  function portrait(tag,name,group,kind,centre,heading,radius,height,width,standOff){
    const other=tags.find(t=>t.group===group && t.kind===kind)
    let best=-Infinity,camera
    for(const factor of [1,1.12,.91,1.28,.79,.68,1.46]){
      for(let j=0;j<=40;j++){
        const delta=(j%2?-1:1)*Math.ceil(j/2)*.15
        const angle=heading+delta
        const length=standOff*factor
        if(length<=radius+.98)continue
        const eye=ray(centre,angle,length)
        if(!free(eye))continue
        if(other && Math.cos(az(eye,centre)-other.yaw)>.422)continue
        const yaw=az(eye,centre),back=ctx.height(...eye)+1.62
        const pitch=Math.atan2(ctx.height(...centre)+height*.449-back,length-.48*radius)
        // Ignore the target's own collision in the deciding three metres.
        const face=ray(centre,angle,radius+.73)
        let s=visible(eye,centre,height+.7)?3.9:0
        for(const offset of [-.4,0,.4]){
          const edge=ray(face,angle+PI*.5,offset*width)
          if(visible(eye,edge,Math.max(.71,height*.16)))s+=1.4
          if(visible(eye,edge,height*.55))s+=1
        }
        if(visible(eye,ray(eye,yaw,Math.min(6,(length-radius)*.57)),1.51))s+=2.5
        // Give foreground branches, poles and pillars a little space.
        for(const turn of [-.36,-.18,.18,.36])
          if(!visible(eye,ray(eye,yaw+turn,Math.min(7,length-radius)),1.93))s-=2.35
        s+=ctx.tarmac(...eye)?.37:0
        s-=Math.abs(delta)*1.13+Math.abs(1-factor)*5.41
        if(s>best){best=s;camera=[eye,yaw,pitch]}
      }
    }
    if(!camera)throw Error('No clear survey view of '+name)
    const [eye,yaw,pitch]=camera
    add(tag,name,eye,yaw,kind,group,pitch)
  }
  for(const [i,cam] of rows.cameras.entries()){
    const p=pins[i],towards=from(cam[1]),id=p.id
    const a=from(cam[0]),centre=pos(p.building),entry=cam[3]
    const bearing=az(a,centre)
    // Keep the concept pin intact. A second camera walks up to the
    // frontage. A third faces back down the arrival from the threshold.
    add(id+'-street',p.name,a,cam[2],'site',id,.049)
    const porch=ray(towards,entry+PI,3.3)
    let choice=null,score=-Infinity
    for(const away of [18,22,13,10,28,8])for(const side of [-.47,.51,-.24,.21,0,.81,-.86]){
      const mid=ray(porch,entry+PI+side,away)
      if(!free(mid))continue
      const s=Number(visible(mid,porch,1.6))*100+Number(visible(mid,toward(mid,centre,.62),4))*8+
          Math.abs(Math.sin(az(mid,centre)-bearing))*3-Math.abs(away-17)*.21
      if(s>score){score=s;choice=mid}
    }
    const near=choice||landing(ray(porch,entry+PI,6))
    add(id+'-front',p.name,near,az(near,toward(porch,centre,.27)),'front',id,.104)
    const heights={K01:13,K02:11,K03:12,K04:21,K05:13,K06:19,K07:8,K08:12,K09:11,K10:15,K11:8,K12:13,
                   S01:11,S02:13,S03:25,S04:17,S05:14,S06:8,S07:19,S08:14,S09:11,S10:12,S11:10,S12:13}
    const h=heights[id],width=Math.min(32,Math.max(p.building.w,p.building.h))
    const angle=az(centre,towards)
    portrait(id+'-skyline',p.name+' / Roofline',id,'skyline',centre,angle+(id==='K04'?-.55:id==='S07'?.12:.421),
             Math.min(p.building.w,p.building.h)*.5,h,width,Math.max(22,h*1.44,width*1.17))
    const out=landing(porch)
    add(id+'-back',p.name,out,az(out,near),'return',id,.017)
    add(id+'-inside',p.room,towards,entry,'hall',id,-.061)
    const {walk,floor}=ctx.roomsForView[i]
    function local(n,pt){const [x,,z]=floor[n].pt(pt[0],0,pt[1]);return [x,z]}
    const paths=walk.ways.filter(v=>!v.floor&&v.path[0].length>=2).map(v=>v.path[0])
    const far=paths.sort((a,b)=>dist(b[0],b.at(-1))-dist(a[0],a.at(-1)))[0]
    // A walk sketch can terminate at a closed upper window. Move in
    // until the native square footprint clears the sill and any counter.
    function stand(path,level){
      const plan=walk.plans[level]
      for(const distToDoor of [1.45,1.94,1.22,2.47,3.1,4.56,6.3,7.8,9.7]){
        const p=inset(path,distToDoor)
        for(const r of [0,.23,.5,.95,1.23,1.65])for(let j=0;j<(r?12:1);j++){
          const v=ray(p,j*PI/6,r)
          if(v[0]<1 || v[0]>plan.w-1 || v[1]<1 || v[1]>plan.h-1)continue
          const [a,b]=convert(...local(level,v))
          if(!rows.blocks.some(([x,z,w,h,,y])=>!y&&Math.abs(a-x)<w/2+.44&&Math.abs(b-z)<h/2+.44))return v
        }
      }
      throw Error('No return view '+id)
    }
    function inset(path,r){
      for(let k=path.length-1;k>0;--k){
        const a=path[k],b=path[k-1],len=dist(a,b)
        if(r<len)return toward(a,b,r/len)
        r-=len
      }
      return path[0]
    }
    const reverse=stand(far,0),look=far.slice(0,-1).find(v=>dist(v,reverse)>3)||walk.start
    add(id+'-reverse',p.room,local(0,reverse),az(local(0,reverse),local(0,look)),'hall',id,-.051)
    if(floor[1]){
      const high=walk.plans[1],start=walk.links[0].pt
      const path=walk.ways.find(v=>v.floor===1)?.path[1],end=path&&stand(path,1)
      const aim=[high.w/2,high.h/2]
      add(id+'-upper',high.name,local(1,start),az(local(1,start),local(1,aim)),'floor',id,-.069,[],local(0,start))
      if(end&&dist(start,end)>4)add(id+'-upperback',high.name,local(1,end),az(local(1,end),local(1,aim)),'floor',id,-.069,[],local(0,end))
    }
  }
  for(const [i,a] of rows.spawns.entries()){
    const tag=key+'P'+serial(i),name='Arrival '+serial(i)
    const start=from(a),heading=az(start,from(rows.approaches[i]))
    const mid=[21,17,11,8].map(r=>ray(start,heading,r)).find(p=>free(p)&&visible(p,start))||landing(from(rows.approaches[i]))
    pair(tag,name,start,mid,'start')
  }
  for(const [i,e] of d.exits.entries())pair(key+'X'+serial(i),e.name,landing(e.apron),pos(e),'exit')
  for(const [i,e] of g.edges.filter(p=>p.deck).entries()){
    const name=d.rows[e.gate][0]
    pair(key+'B'+serial(i),name,landing(e.path[0]),landing(e.path.at(-1)),'span')
  }
  for(const e of g.edges.filter(e=>e.gate!=null&&!e.deck)){
    const name=d.rows[e.gate][0]+' / Lower walk'
    pair(key+'W'+serial(e.gate),name,landing(e.path[0]),landing(e.path.at(-1)),'span')
  }
  for(const [i,p] of ctx.program.entries()){
    const [x,z,w,h,deg]=p.open,angle=deg*PI/180
    const near=ray([x,z],angle+.22,w*.51)
    const far=ray([x,z],angle+PI-.22,w*.51)
    pair(key+'Y'+serial(i),p.name+' / '+p.use,landing(near),landing(far),'yard')
  }
  if(ctx.fuel){
    const {x,z,corner}=ctx.fuel
    const road=landing([x+12,z+10.1]),shop=[corner.x+2.91,corner.y]
    add('KF01A','Filling station',road,az(road,[x-2,z]),'petrol','KF01',.082)
    add('KF01B','Cashier window',shop,az(shop,[x,z]),'petrol','KF01',-.049)
  }
  // Look across the water from the bank, then back along the pier.
  for(const [i,{f,name,length,theta}] of ctx.piers.entries()){
    const group=key+'H'+serial(i)
    const [x,,z]=f.pt(length-.12,0,0)
    const far=landing([x,z]),[u,,v]=f.pt(-9,0,0),near=landing([u,v])
    add(group+'A',name,near,az(near,far),'quay',group,.045)
    add(group+'B',name,far,az(far,near),'quay',group,.076)
  }
  const places={
    K:[
      ['Milk platform',174,84,77,2,5,12,16],
      ['Bonded wagon',762,299,-107,2,5,11,14],
      ['Gear house',370,116,74,3,6,11,13],
      ['Farm pump',323,409,81,1,9.3,7,13],
      ['Slip 3 trawler',834,394,7,3,10,14,15],
      ['Slip 2 trawler',804,406,-174,3,10,14,16],
      ['Intake grating',483.05,166.22,-98,2.36,2.8,6,9]
    ],
    S:[
      ['Charcoal kilns',205,168,-89,3.5,4.5,15,14],
      ['Threshing pump',297,276,91,1,9,7,14],
      ['Family plots',161,371,78,3,2.8,8,8],
      ['Parish shrine',342,347,24,1,3.1,2,6],
      ['Marsh water pump',660,396,73,1,9.3,7,14],
      ['Sawmill trawler',603,127,81,3,10,14,16],
      ['Salt berth trawler',753,446,5,3,10,14,15],
      ['Old channel trawler',727,343,79,3,10,14,17],
      ['Timber cart',292,296,-168,1.6,3,5,8]
    ]
  }
  for(const [i,[name,x,z,angle,r,h,w,d]] of places[key].entries()){
    const tag=key+'D'+serial(i)
    for(const [side,turn] of [['A',0],['B',1.99]])
      portrait(tag+side,name,tag,'detail',[x,z],angle*PI/180+turn,r,h,w,d)
  }
  // World interactions use the same wall normals as the receiver, switch
  // and lift prompts. Look over each shoulder, keeping both feet on land.
  let station=0
  function sets(fixtures,names,range,h,inside=false){
    for(const [i,[p,[u,v],y]] of fixtures.entries()){
      const group=key+'C'+serial(station++),focus=from(p),normal=Math.atan2(u,-v)
      const target=h??y
      for(const [side,turn] of [['A',.24],['B',-.71]]){
        let eye
        select: for(const r of [1,.82,.65,1.2,.54])for(const offset of [0,-.2,.2]){
          const at=ray(focus,normal+turn+offset,range*r)
          if(free(at)&&visible(at,toward(focus,at,.23),target)){eye=at;break select}
        }
        if(!eye)eye=landing(ray(focus,normal+turn,range))
        const pitch=Math.atan2(ctx.height(...focus)+target-ctx.height(...eye)-1.6,dist(eye,focus))
        add(group+side,names[i],eye,az(eye,focus),'contact',group,pitch,inside?[]:undefined)
      }
    }
  }
  sets(rows.phones,key==='K'?['Line post','Scale Row telephone','Dispatch desk']:['Line post','Dispatch desk'],3.24,1.29)
  sets(rows.breakers,['Line breaker I','Line breaker II'],3.48,1.24)
  sets(rows.lifts,['Service lift'],7.14,1.9)
  if(key==='S'){
    // The capstan leaves a narrow passage behind it. Both shoulders
    // stay in that passage, away from the capstan's tall cheek plates.
    const rack=from(rows.drips[1][0]),group=key+'C'+serial(station++)
    const f=ctx.roomsForView[pins.findIndex(p=>p.id==='S11')].floor[0]
    for(const [side,x,z] of [['A',5.76,11.84],['B',.683,11.58]]){
      const [u,,v]=f.pt(x,0,z)
      add(group+side,'Ferry Shed / Oilskins',[u,v],az([u,v],rack),'contact',group,-.09,[])
    }
    sets(rows.screens,['Pine Lodge / Television'],3.25,undefined,true)
  }
  const stop=ctx.stops[0],B=stop.seg
  const t=toward(pos(B.a),pos(B.p),stop.at/B.length)
  pair(key+'T01',stop.name+' / Bus stop',landing(ray(t,B.theta+PI,10)),landing(ray(t,B.theta,13)),'transit')
  // Candidate views share a focus, not a camera position. Build pairs
  // between actual walking points. Reward coverage on both flanks of a
  // junction. A close view and its reverse can see different side alleys.
  const candidates=[]
  for(const a of samples)if(a.free){
    const ax=a.pt[0],az0=a.pt[1]
    const best=Array(14)
    for(const b of samples)if(b.free && a.index<b.index){
      const dx=b.pt[0]-ax,dz=b.pt[1]-az0,L=dx*dx+dz*dz
      if(L<16*16||L>73*73)continue
      const yaw=Math.atan2(dz,dx),idx=Math.round(yaw*3/PI)+3+(L>38*38?7:0)
      // One shorter and one longer candidate in each 60° sector.
      const score=Math.abs(Math.sqrt(L)-(L>38*38?54:30))+
        16*(2-Math.abs(Math.cos(yaw-a.theta))-Math.abs(Math.cos(yaw-b.theta)))
      if(best[idx]&&score>best[idx].score)continue
      if(!visible(a.pt,b.pt,1.61))continue
      best[idx]={score,b,yaw}
    }
    for(const item of best){
      if(!item)continue
      const {b,yaw}=item,first=views(a.pt,yaw),second=views(b.pt,yaw+PI)
      const common=first.filter(i=>second.includes(i)&&diverge(samples[i].pt,a.pt,b.pt))
      if(!common.length)continue
      candidates.push({a,b,first,second,common,others:[...first,...second].filter(i=>!common.includes(i))})
    }
  }
  const nearest=p=>pins.reduce((prev,pin)=>dist(p,pos(pin))<dist(p,pos(prev))?pin:prev).name
  const weight=samples.map(q=>q.w*(q.type==='road'?2:q.lane||q.type==='board'?1.34:1))
  // Resolve pairs in decreasing order of new route length. Counting
  // distinct azimuths prevents a reverse frame being a near-duplicate.
  let lines=0
  for(;lines<219;lines++){
    let best=-1,max=0
    for(let j=0;j<candidates.length;j++){
      const c=candidates[j]
      if(!c)continue
      let gain=0
      for(const i of c.common)gain+=weight[i]*(counts[i]===0?1.88:counts[i]===1?1.23:0)
      for(const i of c.others){
        if(!counts[i])gain+=weight[i]*.67
        else if(counts[i]===1){
          const pt=c.first.includes(i)?c.a.pt:c.b.pt
          if(diverge(samples[i].pt,pt,witnesses[i][0].pt))gain+=weight[i]*.89
        }
      }
      if(gain<.01)candidates[j]=null
      if(gain>max){best=j;max=gain}
    }
    if(best<0||max<17)break
    const {a,b,first,second}=candidates[best]
    candidates[best]=null
    const track=a.name||b.name||nearest(toward(a.pt,b.pt,.5))+' / '+(a.type==='path'?'Footpath':'Approach')
    pair(key+'R'+serial(lines,3),track,a.pt,b.pt,'line',first,second)
  }
  require('./streetview.cjs').captures(ctx,{add,free,visible,portrait})
  const summary=o=>{
    const sum=o.reduce((n,q)=>n+q.w,0)
    const share=n=>tidy(o.reduce((s,q)=>s+(counts[q.index]>=n?q.w:0),0)/sum)
    return {metres:Math.round(sum),single:share(1),double:share(2)}
  }
  ctx.sight={all:summary(samples),main:summary(samples.filter(q=>q.lane)),lines,
    sections:samples.map((p,i)=>[...p.pt.map(tidy),counts[i],p.id,tidy(p.w)])}
  if(new Set(tags.map(t=>t.tag)).size!==tags.length)throw Error('Duplicate station')
}
module.exports={survey,grid,points}

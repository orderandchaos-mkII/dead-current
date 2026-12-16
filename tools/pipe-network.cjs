// Eight-vertex open sockets. Tile origins below are pipe centrelines until
// prop-kit raises each mesh to its floor pivot. All distances are metres.
'use strict'
const X=[1,0,0],Y=[0,1,0],Z=[0,0,1],O=[0,0,0]
const mul=(a,k)=>a.map(v=>v*k),neg=a=>mul(a,-1)
const add=(a,b)=>a.map((v,i)=>v+b[i]),sub=(a,b)=>a.map((v,i)=>v-b[i])
const cross=([x,y,z],[a,b,c])=>[y*c-z*b,z*a-x*c,x*b-y*a]
const dot=(a,b)=>a.reduce((s,v,i)=>s+v*b[i],0)
const unit=a=>mul(a,1/Math.hypot(...a))
const R=10/64,F=13/64, hose=7/64, {cos,sin,PI}=Math
const limits={},spec=Object.create(null)
function tile(name,limit,sockets,lift=F){
  limits[name]=limit
  spec[name]={sockets,lift}
}
const line=(name,budget,length,lift)=>tile(name,budget,
  [[[-length/2,0,0],neg(X)],[[length/2,0,0],X]],lift)
const branch=axes=>axes.map(a=>[mul(a,.5),a])
line('pipe-half',180,.5)
line('pipe-straight',200,1)
line('pipe-double',260,2)
line('pipe-long',300,4)
tile('pipe-bend',320,branch([neg(X),Z]))
tile('pipe-offset',380,[[[-1,0,-.5],neg(X)],[[1,0,.5],X]])
tile('pipe-return',380,[[[-.5,0,-.5],neg(X)],[[-.5,0,.5],neg(X)]])
tile('pipe-tee',430,branch([neg(X),X,Z]))
tile('pipe-cross',520,branch([neg(X),X,Z,neg(Z)]))
tile('pipe-riser',320,[[neg(Y),neg(Y)],[Y,Y]],1)
tile('pipe-drop',320,branch([neg(X),neg(Y)]),.5)
tile('pipe-cap',200,[[O,neg(X)]])
line('pipe-valve',580,1)
line('pipe-gauge',480,1)
line('tube-flex',480,2,.375)
line('tube-loop',620,2,1.125)

function ports(name){
  const part=spec[name]
  if(!part)return []
  return part.sockets.map(([p,d],i)=>({
    name:'ABCD'[i],position:add(p,mul(Y,part.lift)),direction:add(d,O),radius:R
  }))
}

function build(name,kit){
  const {bridge,fill,tri,pad,disc,cylinder,up,right,stroke,tube}=kit
  const part=spec[name]
  if(!part)throw Error('No pipe tile named '+name)
  // tangent and side form a common radial frame. Cardinal samples coincide
  // exactly even when the neighbouring module uses a quarter-turn of roll.
  function ring(p,tangent,side,r){
    const v=cross(tangent,side)
    return Array.from({length:8},(_,i)=>{
      const q=Math.SQRT1_2
      const u=[1,q,0,-q,-1,-q,0,q][i],w=[0,q,1,q,0,-q,-1,-q][i]
      return add(p,add(mul(side,u*r),mul(v,w*r)))
    })
  }
  function sweep(samples,side=Y) {
    let last
    for(const [p,t,r=R,c='tide'] of samples){
      const next=ring(p,t,side,r)
      if(last)bridge(last,next,c)
      last=next
    }
    return last
  }
  // Each half-collar is built as part of the hull, without hidden cylinders
  // or a closing face. Two neighbours meet at the small dark neck.
  function socket(i,start){
    const [p,out]=part.sockets[i],t=start?neg(out):out
    const profile=start?[[0,R],[2,R,'rubber'],[3,F,'slate'],[6,F,'brass'],[8,R,'slate']]
                       :[[8,R,'tide'],[6,F,'slate'],[3,F,'brass'],[2,R,'slate'],[0,R,'rubber']]
    return profile.map(([k,r,col])=>[sub(p,mul(out,k/64)),t,r,col])
  }
  function run(extra=[],side=Y){
    sweep([...socket(0,true),...extra,...socket(1,false)],side)
  }
  function stripe(axis,p,s=.075){
    return [[-s,R,'tide'],[-s+.016,R+.013,'ink'],[s-.016,R+.013,'wine'],[s,R,'brass']]
      .map(([d,r,c])=>[mul(axis,p+d),axis,r,c])
  }
  switch(name){
    case 'pipe-half':
    case 'pipe-straight': run();return
    case 'pipe-double': run(stripe(X,-.4));return
    case 'pipe-long': run([...stripe(X,-1.25),...stripe(X,1.25)]);return
    case 'pipe-riser': run([...stripe(Y,-.61),...stripe(Y,.61)],Z);return
    case 'pipe-bend':
    case 'pipe-drop':
    case 'pipe-return': {
      const turn=name==='pipe-return',drop=name==='pipe-drop'
      const out=drop?neg(Y):Z,r=turn?.5:.3125,n=turn?10:5
      const centre=turn?O:add(mul(X,-r),mul(out,r))
      const curve=[]
      for(let j=0;j<=n;j++){
        const a=PI*j/(turn?n:2*n)
        const p=add(centre,sub(mul(X,r*sin(a)),mul(out,r*cos(a))))
        const t=add(mul(X,cos(a)),mul(out,sin(a)))
        curve.push([p,t,R,j===Math.ceil(n/2)?'wine':'tide'])
      }
      run(curve,drop?Z:Y)
      return
    }
    case 'pipe-offset': {
      const curve=[]
      for(let i=0;i<=8;i++){
        const t=i/8
        curve.push([[1.5*t-.75,0,t*t*(3-2*t)-.5],unit([1.5,0,6*t*(1-t)]),R,i===5?'wine':'tide'])
      }
      run(curve)
      return
    }
    case 'pipe-tee':
    case 'pipe-cross': {
      // One welded hollow casting. Each square face is either capped or
      // joined by an annulus to a real opening for the corresponding arm.
      for(const d of [neg(X),X,Z,neg(Z),Y,neg(Y)]){
        const side=d[1]?Z:Y,v=cross(d,side),p=mul(d,F)
        const square=[[1,0],[1,1],[0,1],[-1,1],[-1,0],[-1,-1],[0,-1],[1,-1]]
          .map(([a,b])=>add(p,add(mul(side,a*F),mul(v,b*F))))
        const j=part.sockets.findIndex(([,out])=>dot(d,out)===1)
        if(j===-1){
          for(let k=0;k<8;k++)tri(p,square[k],square[(k+1)%8],'slate')
        }else{
          bridge(square,ring(p,d,side,R),'blue')
          sweep([[p,d],...socket(j,false)],side)
        }
      }
      pad(0,F+.012,0,.203,.194,'ink',.03,up)
      pad(0,F+.023,0,.136,.042,'berry',0,up)
      if(name==='pipe-cross')pad(0,F+.034,0,.042,.126,'berry',0,up)
      return
    }
    case 'pipe-cap': {
      const end=sweep([...socket(0,true),[[.178,0,0],X,R,'blue'],[[.203125,0,0],X,.125,'slate']])
      fill(end,'ink')
      disc(.21875,0,0,.079,'brass',6,right)
      return
    }
    case 'pipe-valve':
    case 'pipe-gauge': {
      run([[-.166,R,'tide'],[-.121,F,'rubber'],[.121,F,'blue'],[.166,R,'rubber']]
        .map(([x,r,c])=>[[x,0,0],X,r,c]))
      cylinder(0,.235,0,.103,.151,'rubber',8,up,'brass')
      cylinder(0,.323,0,.053,.125,'brass',8,up)
      if(name==='pipe-gauge'){
        cylinder(0,.414,0,.135,.113,'slate',12)
        cylinder(0,.414,.071,.13,.043,'ink',12)
        disc(0,.414,.102,.107,'mint')
        stroke([0,.393,.113],[.055,.476,.113],.018,'ink')
        // Centre triangles retain area when small gauges land between
        // packed district grid points.
        const pin=j=>[.032*cos(j*PI/3),.381+.032*sin(j*PI/3),.124]
        for(let j=0;j<6;j++)tri([0,.381,.124],pin(j),pin(j+1),'rubber')
        pad(0,.237,.111,.112,.041,'berry')
      }else{
        const circle=(r,y)=>ring([0,y,0],Y,Z,r)
        const a=circle(.188,.376),b=circle(.188,.428),c=circle(.139,.428),d=circle(.139,.376)
        bridge(a,b,'wine');bridge(b,c,'berry');bridge(c,d,'rubber');bridge(d,a,'wine')
        for(let i=0;i<3;i++){
          const t=i*PI*2/3
          tube([[0,.404,0],[.161*cos(t),.404,.161*sin(t)]],Y,.023,5,'wine',false)
        }
        cylinder(0,.403,0,.057,.082,'slate',6,up,'brass')
      }
      return
    }
    case 'tube-flex':
    case 'tube-loop': {
      const curve=[]
      function rib(x,y,dx,dy){
        const j=curve.length
        curve.push([[x,y,0],unit([dx,dy,0]),j%2?hose:.125,
          j===0?'brass':j===3?'wine':j%2?'slate':'rubber'])
      }
      if(name==='tube-loop'){
        // Broad shoulders prevent the inside of the hose folding over.
        for(let j=0;j<=5;j++){
          const a=j*PI/10
          rib(-.75+.25*sin(a),-.25+.25*cos(a),cos(a),-sin(a))
        }
        for(let j=0;j<=12;j++){
          const a=j*PI/12
          rib(-.5*cos(a),-.5-.5*sin(a),sin(a),-cos(a))
        }
        for(let j=0;j<=5;j++){
          const a=j*PI/10
          rib(.75-.25*cos(a),-.25+.25*sin(a),sin(a),cos(a))
        }
      }else for(let j=0;j<=16;j++){
        const a=j*PI/16
        rib(1.52*j/16-.76,.125*(cos(2*a)-1),1.52/PI,-.25*sin(2*a))
      }
      run(curve,Z)
      return
    }
    default: throw Error('Unimplemented pipe part '+name)
  }
}


// Plan before touching the baker's stream. Turns and branches own the first
// half-tile on adjacent legs. A straight-through point simply joins two runs.
const clean=p=>p.map(c=>Math.round(c*1e8)/1e8)
const linear=d=>[d,d[1]?Z:Y]
function graph(paths,caps){
  if(!Array.isArray(paths)||!paths.length)throw Error('Expected one or more pipe paths')
  if(typeof caps!=='boolean'&&!(Array.isArray(caps)&&caps.length===2&&caps.every(v=>typeof v==='boolean')))
    throw Error('Use a boolean or an endpoint pair for caps')
  const nodes=new Map(),legs=[],edges=[]
  const node=p=>{
    const key=p.join()
    if(!nodes.has(key))nodes.set(key,{p,dirs:[],trim:0,cap:false})
    return nodes.get(key)
  }
  for(const path of paths){
    if(!Array.isArray(path)||path.length<2)throw Error('Expected at least two pipe points')
    const points=path.map(p=>{
      if(!Array.isArray(p)||p.length!==3||!p.every(Number.isFinite))throw Error('Expected finite pipe coordinates [x,y,z]')
      return clean(p)
    })
    node(points[0]).cap ||= Array.isArray(caps)?caps[0]:caps
    node(points.at(-1)).cap ||= Array.isArray(caps)?caps[1]:caps
    for(let i=1;i<points.length;i++){
      const a=points[i-1],b=points[i],d=sub(b,a)
      if(d.filter(Boolean).length!==1)throw Error('Each pipe leg must be nonzero and axis-aligned')
      const k=d.findIndex(Boolean)
      legs.push({a,b,k,lo:Math.min(a[k],b[k]),hi:Math.max(a[k],b[k]),cuts:new Set([a[k],b[k]]),edges:[]})
    }
  }
  // A branch may end on a long unbroken main. Intersect in three axes so
  // two lines crossing on different storeys remain separate.
  for(let i=0;i<legs.length;i++)for(let j=0;j<i;j++){
    const l=legs[i],m=legs[j]
    if(l.k===m.k){
      if(l.a.every((x,k)=>k===l.k||x===m.a[k])&&Math.max(l.lo,m.lo)<Math.min(l.hi,m.hi))
        throw Error('Overlapping collinear pipe runs')
      continue
    }
    const k=3-l.k-m.k,u=m.a[l.k],v=l.a[m.k]
    if(l.a[k]!==m.a[k]||u<l.lo||u>l.hi||v<m.lo||v>m.hi)continue
    l.cuts.add(u);m.cuts.add(v)
  }
  for(const leg of legs){
    const {a,b,k,cuts}=leg,sign=Math.sign(b[k]-a[k])
    const d=O.map((_,i)=>i===k?sign:0)
    let prev=node(a)
    for(const t of [...cuts].sort((a,b)=>sign*(a-b)).slice(1)){
      const p=[...a];p[k]=t
      const next=node(p),edge={start:prev,end:next,d,length:Math.abs(t-prev.p[k])}
      prev.dirs.push(d);next.dirs.push(neg(d))
      edges.push(edge);leg.edges.push(edge)
      prev=next
    }
  }
  return {nodes,legs,edges}
}

function placePart(name,anchor,x,y,scale,span=0){
  const z=cross(x,y),s=spec[name],sleeve=span>0&&span<.375
  const shift=span?(span-s.sockets[1][0][0]*2)/2:0
  const rotate=v=>add(add(mul(x,v[0]),mul(y,v[1])),mul(z,v[2]))
  const world=v=>clean(add(anchor,mul(rotate(v),scale)))
  const point=([u,h,w])=>world([
    sleeve?Math.sign(u)*span/2:u+Math.sign(u)*shift,h-s.lift,w])
  const ends=ports(name).map(p=>({...p,position:point(p.position),direction:rotate(p.direction),radius:R*scale}))
  return {name,ports:ends,point,rotate,sleeve}
}
function emit(kit,pieces,open){
  if(typeof kit?.tri!=='function')throw Error('Pipe routes need the district triangle callback')
  const props=require('./prop-kit.cjs')
  let triangles=0
  for(const {name,point,rotate,sleeve} of pieces)for(const f of props.mesh(name)){
    if(sleeve&&!f.points.every(v=>Math.abs(v[0])===.125))continue
    kit.tri(...f.points.map(point),props.palette[f.key],rotate(f.n),props.emit(f.key)?1:13)
    ++triangles
  }
  return {pieces:pieces.map(({name,ports})=>({name,ports})),open,triangles}
}

// Attach one exact library mesh to an open end. The port picks the matching
// scale and a right-handed frame. Roll is measured in quarter-turns.
function snap(kit,name,target,{socket='A',roll=0}={}){
  const entry=ports(name).find(p=>p.name===socket)
  if(!entry)throw Error('Unknown pipe socket '+name+' '+socket)
  const {position,direction,radius}=target
  if(!Number.isInteger(roll))throw Error('Pipe roll uses integer quarter-turns')
  if(!Array.isArray(position)||position.length!==3||!position.every(Number.isFinite)||
     !Array.isArray(direction)||direction.length!==3||!direction.every(Number.isInteger)||
     dot(direction,direction)!==1||!Number.isFinite(radius)||radius<=0)
    throw Error('Expected an axis-aligned pipe socket')
  const a=entry.direction,b=linear(a)[1],c=cross(a,b)
  const u=neg(direction),v=linear(u)[1],w=cross(u,v)
  const y=[v,w,neg(v),neg(w)][(roll%4+4)%4],z=cross(u,y)
  const turn=t=>add(add(mul(u,dot(t,a)),mul(y,dot(t,b))),mul(z,dot(t,c)))
  const scale=radius/R
  const local=sub(entry.position,mul(Y,spec[name].lift))
  const piece=placePart(name,sub(position,mul(turn(local),scale)),turn(X),turn(Y),scale)
  return emit(kit,[piece],piece.ports.filter(p=>p.name!==socket))
}

function network(kit,paths,options={}){
  const {scale=1,caps=false}=options
  if(!Number.isFinite(scale)||scale<=0)throw Error('Pipe scale must be positive')
  const {nodes,legs,edges}=graph(paths,caps)
  const pieces=[],open=[]
  const part=(name,anchor,x,y,span)=>pieces.push(placePart(name,anchor,x,y,scale,span))
  for(const n of nodes.values()){
    const {p,dirs:d}=n
    if(d.length===1){
      const out=neg(d[0])
      if(n.cap)part('pipe-cap',p,...linear(out))
      else open.push({position:p,direction:add(out,O),radius:R*scale})
    }else if(d.length===2){
      if(dot(...d)===-1)continue
      const vertical=d.find(v=>v[1])
      if(vertical)part('pipe-drop',p,neg(d.find(v=>!v[1])),neg(vertical))
      else part('pipe-bend',p,neg(d[0]),cross(d[1],neg(d[0])))
      n.trim=.5
    }else{
      const x=d.find(a=>d.some(b=>dot(a,b)===-1))
      const side=x&&d.filter(v=>!dot(v,x))
      if(!x||side.length>2||(side.length===2&&dot(...side)!==-1))
        throw Error('Pipe junction must be a planar tee or cross')
      const y=cross(side[0],x)
      part(d.length===3?'pipe-tee':'pipe-cross',p,x,y)
      n.trim=.5
    }
  }
  for(const e of edges){
    e.space=e.length/scale-e.start.trim-e.end.trim
    if(e.space< -1e-7)throw Error('Pipe leg too short for neighbouring fittings')
  }
  for(const [key,name,len] of [['valve','pipe-valve',1],['gauge','pipe-gauge',1],
                                ['flex','tube-flex',2],['loop','tube-loop',2]]){
    if(options[key]===undefined)continue
    for(const index of [options[key]].flat()){
      if(!Number.isInteger(index)||!legs[index])throw Error('Invalid '+key+' pipe leg')
      const edge=legs[index].edges.reduce((a,b)=>b.space>a.space?b:a)
      if(edge.feature)throw Error('One inline fitting per pipe leg')
      if(edge.space<len-1e-7)throw Error('Insufficient length for '+key)
      edge.feature={name,len}
    }
  }
  for(const {start,d,space,feature} of edges){
    let at=start.trim
    function section(name,len,fit){
      const centre=add(start.p,mul(d,(at+len*.5)*scale))
      if(name==='pipe-double'&&d[1]&&Math.abs(len-2)<1e-7)part('pipe-riser',centre,X,d)
      else part(name,centre,...linear(d),fit?len:0)
      at+=len
    }
    function straight(length){
      while(length>1e-7){
        // Keep the collars rigid on cut-to-fit spools. For a tiny remainder
        // only the central tube survives, with both open rings intact.
        const len=length>4?Math.min(4,length-.5):length
        const name=len>=3.5?'pipe-long':len>=2?'pipe-double':len>=1?'pipe-straight':'pipe-half'
        section(name,len,true)
        length-=len
      }
    }
    if(feature){
      const gap=(space-feature.len)*.5
      straight(gap);section(feature.name,feature.len,false);straight(gap)
    }else straight(space)
  }
  return emit(kit,pieces,open)
}
function route(kit,points,options){return network(kit,[points],options)}
module.exports={limits,build,ports,route,network,snap}

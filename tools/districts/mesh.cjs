// Bake the same interleaved 16-byte stream the native renderer uses.
// The plan is east/south. Rotate once on export so the long play axis
// runs along native Z. Distances are in metres throughout the authoring kit.
'use strict'
const zlib=require('node:zlib'),fs=require('node:fs')
const assert=require('node:assert/strict')
const props=require('../prop-kit.cjs')
const C={ink:[.053,.058,.102],tar:[.077,.077,.139],iron:[.23,.244,.332],
  smoke:[.352,.357,.423],chalk:[.645,.635,.574],mint:[.19,1,.594],lime:[.65,1,.23],
  glass:[.084,.162,.213],rose:[1,.129,.432],gold:[1,.515,.123],blue:[.18,.716,1],
  moss:[.133,.224,.179],leaf:[.24,.408,.277],clay:[.475,.272,.249],wood:[.377,.242,.19],
  rust:[.371,.147,.11],cream:[.88,.8,.587],plum:[.243,.187,.263],water:[.064,.108,.144]}
const tint=(c,m)=>c.map(v=>v*m)
const mix=(a,b,t)=>a.map((x,i)=>x+t*(b[i]-x))
const len=v=>Math.hypot(...v)
const sub=(p,q)=>p.map((v,i)=>v-q[i])
const cross=([a,b,c],[u,v,w])=>[b*w-c*v,c*u-a*w,a*v-b*u]
const unit=v=>{const n=len(v);return n?v.map(x=>x/n):[0,1,0]}
const rot=(a,x,z)=>[Math.cos(a)*x-Math.sin(a)*z,Math.sin(a)*x+Math.cos(a)*z]
const convert=(x,z)=>[z-275,500-x]
const toVertex=([x,h,z])=>[z-275,h,500-x]
const space=64
const q=v=>Math.round(v*space)
const byte=v=>Math.max(0,Math.min(255,Math.round(v)))
const fs32=n=>Buffer.from(Float32Array.from(n).buffer)
function mesh(){
  let cursor=0,span,store=Buffer.alloc(1024*1024)
  const ranges=[],counts={},groups=[]
  const fixtures={fans:[],beacons:[]}
  function vertex(p,c,n,m,meta){
    const a=cursor*16
    cursor++
    if(a+16>store.length){const next=Buffer.alloc(store.length*2);store.copy(next);store=next}
    for(let i=0;i<3;i++){
      store.writeInt16LE(p[i],a+i*2)
      store[a+6+i]=byte(c[i]*255)
      store.writeInt8(Math.round(n[i]*127),a+9+i)
      store[a+13+i]=byte(meta?.[i]||0)
    }
    store[a+12]=m
  }
  // The first triangle is always the sky. Its vertices are in clip space.
  for(const [x,y] of [[-1,-1],[3,-1],[-1,3]])vertex([q(x),q(y),0],C.ink,[0,1,0],0)
  function begin(level=0,kind='footprints',margin=0){
    finish()
    span={first:cursor,level,kind,margin,x0:Infinity,z0:Infinity,x1:-Infinity,z1:-Infinity}
  }
  function finish(){
    if(!span||span.first===cursor)return
    const {first,level,x0,z0,x1,z1,kind}=span
    const [x,z]=convert(.5*(x0+x1),.5*(z0+z1))
    const count=cursor-first
    ranges.push([first,count,x,z,Math.hypot(x1-x0,z1-z0)*.5+.25+span.margin,level])
    groups.push(kind)
    counts[kind]=(counts[kind]||0)+count/3
    span=null
  }
  function tri(a,b,c,colour,normal,m=0,uv){
    const v=[a,b,c],p=v.map(pt=>toVertex(pt).map(q))
    const n=normal||unit(cross(sub(b,a),sub(c,a)))
    const f=[n[2],n[1],-n[0]]
    if(!cross(sub(p[1],p[0]),sub(p[2],p[0])).some(Boolean))return
    if(!span)throw Error('Start a batch first')
    if((m===12||m>=54&&m<=59)&&Math.abs(n[1])<.2){
      // Project onto the wall tangent, also for shops set at an angle.
      const edge=v.map(t=>t[0]*n[2]-t[2]*n[0]),h=Math.max(a[1],b[1],c[1])
      uv=v.map((t,i)=>[(edge[i]-Math.min(...edge))*8,(h-t[1])*8,(Math.max(...edge)-edge[i])*8])
    }
    for(let i=0;i<3;i++){
      const [x,,z]=v[i]
      span.x0=Math.min(span.x0,x);span.z0=Math.min(span.z0,z)
      span.x1=Math.max(span.x1,x);span.z1=Math.max(span.z1,z)
      vertex(p[i],colour,f,m,uv?.[i])
    }
  }
  function quad(a,b,c,d,hue,m=0,n,uv){
    tri(a,b,c,hue,n,m,uv&&[uv[0],uv[1],uv[2]])
    tri(c,d,a,hue,n,m,uv&&[uv[2],uv[3],uv[0]])
  }
  // A local frame accepts east, up, south. The optional final angle rotates
  // around the vertical. Ground contact pieces have no invisible underside.
  function frame(x,z,theta=0,base=0){
    const cs=Math.cos(theta),sn=Math.sin(theta)
    const pt=(u,y,v)=>[x+u*cs-v*sn,base+y,z+u*sn+v*cs]
    const point=p=>pt(...p)
    const normal=([u,y,v])=>[u*cs-v*sn,y,u*sn+v*cs]
    const rect=(a,b,c,d,hue,m,n,uv)=>quad(point(a),point(b),point(c),point(d),hue,m,n&&normal(n),uv)
    function box(u,y,v,w,h,d,hue,m=0,closed=y>.048,seed){
      const a=u-w*.5,b=u+w*.5,c=v-d*.5,e=v+d*.5,t=y+h
      const A=pt(a,y,c),B=pt(b,y,c),D=pt(a,y,e),E=pt(b,y,e)
      const F=pt(a,t,c),G=pt(b,t,c),H=pt(a,t,e),I=pt(b,t,e)
      // Keep every face of a failing light on the same ballast phase.
      const uv=seed&&Array(4).fill([seed])
      quad(A,B,G,F,tint(hue,.82),m,normal([0,0,-1]),uv)
      quad(D,E,I,H,tint(hue,.96),m,normal([0,0,1]),uv)
      quad(A,D,H,F,tint(hue,.68),m,normal([-1,0,0]),uv)
      quad(B,E,I,G,tint(hue,.88),m,normal([1,0,0]),uv)
      quad(F,G,I,H,tint(hue,1.09),m,[0,1,0],uv)
      if(closed)quad(A,B,E,D,tint(hue,.59),m,[0,-1,0],uv)
      // Red obstruction beacons on masts, rooftops and pylons. Wide
      // rose fascia strips and the shop signs stay on their own circuit.
      if((m===1||m===74)&&A[1]>11&&w<=.36&&d<=.36&&h>=.18&&hue[0]>.93&&hue[1]<.2)
        fixtures.beacons.push(pt(u,y+h*.5,v))
    }
    // Round pipe or cable with faceted normals.
    function pipe(a,b,r,hue,m=0,sides=5,r2=r,seal=false){
      const axis=unit(sub(b,a)),l=unit(cross(axis,Math.abs(axis[1])>.97?[1,0,0]:[0,1,0])),k=cross(axis,l)
      const edge=(p,i,r)=>p.map((v,j)=>v+r*(l[j]*Math.cos(i*2*Math.PI/sides)+k[j]*Math.sin(i*2*Math.PI/sides)))
      let pa=edge(a,0,r),pb=edge(b,0,r2)
      for(let i=1;i<=sides;i++){
        const qa=edge(a,i,r),qb=edge(b,i,r2)
        const n=unit(sub(edge(a,i-.5,r),a))
        rect(pa,pb,qb,qa,hue,m,n)
        if(seal){
          tri(point(pa),point(a),point(qa),hue,normal(axis.map(v=>-v)),m)
          tri(point(pb),point(b),point(qb),hue,normal(axis),m)
        }
        pa=qa;pb=qb
      }
    }
    function prop(name,u,y,v,size=1,turn=0){
      if(name==='desk-fan')fixtures.fans.push(pt(u,y+.283*size,v))
      props.place(tri,name,...pt(u,y,v),size,turn-theta)
    }
    function poster(u,y,v,w,h,index){
      const f=w/2
      rect([u-f,y+h,v],[u+f,y+h,v],[u+f,y,v],[u-f,y,v],C.chalk,20+index%24,[0,0,1],
           [[0,0],[255,0],[255,255],[0,255]])
    }
    const local=(u,v,turn=0,y=0)=>{
      const [a,h,b]=pt(u,y,v)
      return frame(a,b,theta+turn,h)
    }
    return {pt,point,normal,rect,box,prop,pipe,poster,local,theta}
  }
  function write(file,surface){
    finish()
    assert.ok(cursor<16777215&&ranges.length<=4096)
    assert.equal(surface.length,2048*2048*4)
    const header=fs32([ranges.length,cursor,...ranges.flat()])
    fs.writeFileSync(file,zlib.gzipSync(Buffer.concat([header,store.subarray(0,cursor*16),surface]),{level:3}))
    console.log(file,Math.round(cursor/3)+' triangles',ranges.length+' batches',counts)
  }
  // A small offline height field from the upward faces catches an
  // overhanging roof which the walkability grid correctly ignores.
  function overhead(){
    const cells=new Uint16Array(2048*1200)
    const index=(x,z)=>Math.floor(z*2)*2048+Math.floor(x*2)
    for(let i=48;i<cursor*16;i+=48){
      if(store.readInt8(i+10)<8)continue
      const h=Math.max(store.readInt16LE(i+2),store.readInt16LE(i+18),store.readInt16LE(i+34))
      if(h<145)continue
      const x=500-store.readInt16LE(i+4)/64,y=275+store.readInt16LE(i)/64
      if(x<110||x>890||y<64||y>490)continue
      const u=500-store.readInt16LE(i+20)/64,v=275+store.readInt16LE(i+16)/64
      const a=500-store.readInt16LE(i+36)/64,b=275+store.readInt16LE(i+32)/64
      for(let r=Math.floor(2*Math.min(y,v,b));r<=2*Math.max(y,v,b);r++)
        for(let k=Math.floor(2*Math.min(x,u,a));k<=2*Math.max(x,u,a);k++){
          const z=r*2048+k
          cells[z]=Math.max(cells[z],h)
        }
    }
    return (x,z)=>cells[index(x,z)]/64
  }
  // Sample packed triangles before emitting another batch.
  const packed=(first,end)=>store.subarray(first*16,end*16)
  return {begin,finish,tri,quad,frame,write,groups,fixtures,overhead,packed,offset:()=>cursor}
}
module.exports={C,mesh,rot,convert,sub,tint,unit,cross,mix,q}

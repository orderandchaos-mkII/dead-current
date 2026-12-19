// Shared prop meshes for the world baker and the portable Blender library.
// Dimensions in metres. +Y up, +Z forward. A pigment ID survives export so
// the ink treatment and the portable material names stay independent.
'use strict'
const palette={
  amber:[.965,.631,.169],ink:[.045,.049,.091],rubber:[.09,.117,.176],slate:[.177,.259,.353],
  blue:[.257,.381,.473],tide:[.192,.375,.397],bone:[.908,.773,.616],
  brass:[.668,.505,.392],berry:[.914,.183,.383],wine:[.554,.089,.244],
  glass:[.062,.184,.197],mint:[.47,.953,.706],phosphor:[.449,.961,.543]
}
const tau=2*Math.PI, {sin,cos}=Math
const sub=(a,b)=>a.map((v,i)=>v-b[i]), plus=(a,b)=>a.map((v,i)=>v+b[i])
const cross=([x,y,z],[a,b,c])=>[y*c-z*b,z*a-x*c,x*b-y*a]
const unit=a=>{let d=Math.hypot(...a);if(!(d>1e-9))throw Error('Degenerate face');return a.map(v=>v/d)}
const emit=c=>c==='mint'||c==='phosphor'
const orient=(u,v,d)=>[u,v,d],up=(u,v,d)=>[u,d,-v]
const right=(u,v,d)=>[d,v,-u]
const offset=(x,y,z,f=orient)=>(u,v,d)=>plus([x,y,z],f(u,v,d))
function polygon(w,h,k){
  const a=w/2,b=h/2
  k=Math.min(k,.93*a,.93*b)
  return k?[[-a+k,-b],[a-k,-b],[a,-b+k],[a,b-k],[a-k,b],[-a+k,b],[-a,b-k],[-a,-b+k]]:
      [[-a,-b],[a,-b],[a,b],[-a,b]]
}
const ellipse=(w,h,n)=>Array.from({length:n},(_,i)=>[w*.5*cos(tau*i/n),h*.5*sin(tau*i/n)])
function build(name) {
  const faces=[],solids=[]
  let part=0,inPrim=0
  const nextPart=()=>{if(!inPrim)part++}
  // Only closed, convex stock made here is allowed to hide a triangle.
  // A clearance wider than a district quantisation step keeps the test
  // conservative after rotation. Never close the gap behind a moving phone.
  function solid(start) {
    const shell=faces.slice(start)
    const planes=shell.map(({n,points:[p]})=>[n,dot(n,p)])
    if(shell.some(f=>f.points.some(p=>planes.some(([n,k])=>dot(n,p)>k+1e-8))))return
    const margin=.006
    const inside=p=>planes.every(([n,k])=>dot(n,p)<k-margin)
    solids.push({start,inside})
  }
  const dot=(n,p)=>n[0]*p[0]+n[1]*p[1]+n[2]*p[2]
  function visible(face){
    return !solids.some(({start,inside})=>faces[start].receiver===face.receiver && face.points.every(inside))
  }
  function radial(r,n) {
    // Wheels and feet must have the same contact height and centre.
    // Keep all four cardinal samples when the source ring had them.
    if(n%4)return n
    return Math.min(n,r<.14?8:r<.30?12:16)
  }
  function tri(a,b,c,key){
    nextPart();inPrim++
    if(!palette[key])throw Error('No colour '+key)
    const n=unit(cross(sub(b,a),sub(c,a)))
    faces.push({points:[a,b,c],key,n,part})
    inPrim--
  }
  const quad=(a,b,c,d,k)=>{nextPart();inPrim++;tri(a,b,c,k);tri(c,d,a,k);inPrim--}
  function fill(section,c,reverse=false){
    nextPart();inPrim++
    const p=reverse?[...section].reverse():section
    for(let i=2;i<p.length;i++)tri(p[0],p[i-1],p[i],c)
    inPrim--
  }
  function bridge(a,b,c) {
    nextPart();inPrim++
    for(let i=0;i<a.length;i++){
      const j=(i+1)%a.length
      quad(a[i],a[j],b[j],b[i],typeof c==='function'?c(i):c)
    }
    inPrim--
  }
  function extrude(a,b,c,front=c,back=c) {
    nextPart();inPrim++
    if(back)fill(a,back,true)
    bridge(a,b,c)
    if(front)fill(b,front)
    inPrim--
  }
  function block(x,y,z,w,h,d,c,k=0,f=orient,face=c) {
    nextPart();inPrim++
    const start=faces.length
    // Keep the broad chamfers that define the profile. Sub-centimetre
    // cuts on narrow strips often collapse in the district vertex format.
    const corner=k<=.009 || (k<=.016 && Math.min(w,h)<.084) ? 0 : k
    const at=offset(x,y,z,f),shape=polygon(w,h,corner)
    const loop=a=>shape.map(([u,v])=>at(u,v,a*d/2))
    extrude(loop(-1),loop(1),c,face)
    if(face && Math.min(w,h,d)>.022)solid(start)
    inPrim--
  }
  function cylinder(x,y,z,r,depth,c,n=10,f=orient,face=c,R=r){
    nextPart();inPrim++
    const start=faces.length
    n=radial(Math.max(r,R),n)
    const at=offset(x,y,z,f)
    const loop=(a,t)=>ellipse(t*2,t*2,n).map(([u,v])=>at(u,v,a*depth/2))
    extrude(loop(-1,r),loop(1,R),c,face)
    if(face && Math.min(r,R,depth)>.022)solid(start)
    inPrim--
  }
  function pad(x,y,z,w,h,c,k=0,f=orient){
    nextPart();inPrim++
    const at=offset(x,y,z,f)
    fill(polygon(w,h,k).map(([u,v])=>at(u,v,0)),c)
    inPrim--
  }
  function disc(x,y,z,r,c,n=12,f=orient){
    nextPart();inPrim++
    const at=offset(x,y,z,f)
    fill(ellipse(2*r,2*r,radial(r,n)).map(([u,v])=>at(u,v,0)),c)
    inPrim--
  }
  function stroke(a,b,w,c,f=orient){
    nextPart();inPrim++
    const [x,y,z]=a,[u,v,t]=b
    const s=w*.5/Math.hypot(u-x,v-y),dx=(v-y)*s,dy=(x-u)*s
    quad(f(x+dx,y+dy,z),f(u+dx,v+dy,t),f(u-dx,v-dy,t),f(x-dx,y-dy,z),c)
    inPrim--
  }
  // A tube following a planar path, with each section perpendicular to its
  // tangent. Coordinate bases are right handed for both bends.
  function tube(path,side,r,n,c,caps=true){
    nextPart();inPrim++
    if(n>8)n=radial(r,n)
    let prev
    for(let j=0;j<path.length;j++){
      const a=path[j],dir=unit(sub(path[Math.min(path.length-1,j+1)],path[Math.max(0,j-1)]))
      const v=unit(cross(dir,side)),u=cross(v,dir)
      const loop=ellipse(r*2,r*2,n).map(([x,y])=>a.map((p,i)=>p+x*u[i]+y*v[i]))
      if(prev)bridge(prev,loop,typeof c==='function'?c(j):c)
      if(caps&&j===0)fill(loop,'rubber',true)
      if(caps&&j===path.length-1)fill(loop,'rubber')
      prev=loop
    }
    inPrim--
  }
  function feet(w,d,h=.072) {
    for(let s of [-1,1])block(s*w*.37,h*.5,0,w*.217,h,d*.93,'rubber',.017)
  }
  function meter(x,y,z,r){
    cylinder(x,y,z,r,.043,'ink',12)
    disc(x,y,z+.031,r*.822,'mint')
    stroke([x,y-.021,z+.042],[x+.42*r,y+.473*r,z+.042],r*.116,'ink')
    disc(x,y-.033,z+.05,r*.19,'rubber',8)
  }
  function badge(x,y,z,w,h) {
    pad(x,y,z,w,h,'ink',Math.min(.04,h*.2))
    pad(x,y,z+.006,w*.83,h*.54,'mint',Math.min(.025,h*.16))
  }
  if (collection.has(name)) {
    const recipe=collection.get(name)
    // The prop library keeps the whole model. A deployed handset moves
    // between cradle and ear, so the district only bakes the fixed housing.
    function receiver(draw){
      const start=faces.length
      draw()
      for(let i=start;i<faces.length;i++)faces[i].receiver=true
    }
    recipe.build(name,{receiver,tri,quad,fill,bridge,extrude,block,cylinder,pad,disc,stroke,tube,meter,badge,feet,
      orient,right,up,offset,ellipse,polygon,sub,plus,cross,unit,tau,palette})
  } else switch(name){
    case 'terminal': {
      // Sloping keyboard shelf, wedge below the tube and a pink carry stripe.
      const shell=[[-.308,.037],[.392,.037],[.462,.148],[.378,.281],[.146,.361],
        [.068,.676],[-.037,.748],[-.342,.748],[-.428,.653],[-.428,.235]]
      const side=s=>shell.map(([z,y])=>[s*.345,y,z])
      // This outline runs clockwise in the local right-hand frame.
      const L=side(-1).reverse(),R=side(1).reverse()
      // Split the concave side into a base and a raised enclosure.
      for(const s of [-1,1]){
        const outline=side(s),face=points=>fill(points.map(i=>outline[i]),'bone',s===1)
        face([0,1,2,3,4,9]);face([4,5,6,7,8,9])
      }
      bridge(L,R,i=>i===8?'rubber':'bone')
      block(0,.523,.136,.665,.439,.085,'ink',.064)
      block(0,.523,.184,.589,.369,.041,'rubber',.073)
      pad(0,.523,.209,.534,.305,'glass',.053)
      const wave=[[-.204,0],[-.139,0],[-.106,.059],[-.044,.059],[-.012,-.026],[.06,-.026],[.096,.056],[.153,.056],[.178,-.006],[.208,-.006]]
      for(let i=1;i<wave.length;i++){
        const p=([x,y])=>[x,.532+y,.215]
        stroke(p(wave[i-1]),p(wave[i]),.019,'phosphor')
      }
      stroke([-.229,.592,.214],[-.194,.634,.214],.022,'mint')
      const key=(u,v,d)=>[u,.245+v*.334+d,.457-v]
      pad(0,0,0,.592,.272,'ink',.022,(u,v,d)=>key(u,v+.145,d+.011))
      for(let j=0;j<3;j++){
        const n=j===0?1:4
        for(let i=0;i<n;i++){
          const x=(i-(n-1)*.5)*.137
          pad(0,0,0,n===1?.518:.116,.06,j===0?'berry':j===1?'slate':'blue',.008,
              (u,v,d)=>key(x+u,.063+.081*j+v,d+.018))
        }
      }
      pad(.116,.754,-.19,.136,.303,'berry',0,up)
      for(const s of [-1,1]){
        const f=(u,v,d)=>[s*(.349+d),v,-s*u]
        for(let j=0;j<2;j++)pad(0,.351+.085*j,0,.363,.051,'rubber',.018,(u,v,d)=>f(u+.177*s,v,d))
        pad(0,0,0,.084,.229,'berry',0,(u,v,d)=>f(u-.042*s,v+.413,d))
      }
      break
    }
    case 'television':{
      feet(.715,.434)
      block(0,.338,0,.76,.585,.525,'slate',.064)
      block(-.067,.34,.273,.568,.518,.064,'bone',.065)
      block(-.067,.34,.311,.503,.449,.033,'ink',.067)
      pad(-.067,.34,.333,.459,.398,'rubber',.068)
      pad(-.067,.341,.34,.385,.012,'mint')
      stroke([-.25,.446,.337],[-.211,.502,.337],.022,'blue')
      cylinder(.298,.449,.297,.087,.079,'ink',12)
      cylinder(.298,.449,.352,.071,.042,'wine',12,orient,'berry')
      stroke([.282,.391,.377],[.314,.505,.377],.022,'ink')
      for(let i=0;i<3;i++)pad(.294,.144+i*.053,.269,.131,.026,'ink',.007)
      pad(.265,.639,.084,.138,.349,'berry',0,up)
      pad(.384,.554,.088,.337,.092,'berry',0,right)
      tube([[-.214,.623,.007],[-.214,.692,.007],[-.182,.724,.007],[.182,.724,.007],[.214,.692,.007],[.214,.623,.007]],[0,0,1],.033,6,'bone')
      break
    }
    case 'fuel-pump':{
      block(0,.093,0,.921,.186,.708,'rubber',.073)
      block(0,.661,0,.741,1.047,.516,'slate',.06)
      block(0,1.193,0,.844,.211,.617,'rubber',.057)
      block(0,1.471,0,.946,.485,.687,'bone',.135)
      block(0,1.666,0,.696,.191,.673,'bone',.052)
      for(const s of [-1,1]){
        const face=(u,v,d)=>[u*s,v,s*d]
        const label=(x,y,z,w,h,c,k=0)=>pad(0,0,0,w,h,c,k,(u,v,d)=>face(u+x,v+y,d+z))
        label(0,.638,.264,.162,1.029,'berry')
        label(0,.088,.36,.162,.157,'berry')
        label(0,1.176,.318,.556,.146,'ink',.039)
        label(0,1.176,.327,.476,.096,'mint',.026)
        label(0,1.518,.349,.564,.241,'rubber',.054)
        for(let j=-1;j<=1;j++){
          label(j*.133,1.518,.355,.084,.138,'brass',.018)
          label(j*.133,1.518,.361,.035,.092,'ink',.009)
        }
      }
      pad(0,1.767,0,.164,.672,'berry',0,up)
      block(.393,.746,0,.242,.543,.089,'bone',.061,right)
      pad(.447,.745,0,.147,.431,'ink',.042,right)
      break
    }
    case 'generator':{
      feet(1.053,.656,.123)
      block(0,.15,0,1.113,.093,.703,'bone',.03)
      block(0,.405,0,1.049,.483,.63,'slate',.071)
      block(0,.689,0,1.08,.309,.656,'bone',.109)
      pad(.193,.848,0,.116,.66,'berry',0,up)
      pad(.193,.738,.334,.116,.201,'berry')
      block(-.201,.401,.349,.63,.461,.098,'rubber',.073)
      for(let i=0;i<3;i++)block(-.201,.279+.111*i,.421,.51,.062,.041,'blue',.022)
      block(.307,.402,.338,.375,.432,.104,'rubber',.067)
      meter(.307,.412,.411,.155)
      cylinder(.352,.876,-.106,.116,.069,'ink',10,up,'brass')
      for(const s of [-1,1])block(-.144+s*.191,.894,.004,.058,.124,.089,'ink',.012)
      block(-.144,.946,.004,.463,.064,.097,'rubber',.023)
      break
    }
    case 'vent-box':{
      block(0,.46,0,.92,.92,.452,'slate',.106)
      block(0,.46,.213,.929,.913,.15,'bone',.142)
      cylinder(0,.46,.297,.405,.06,'rubber',16,orient,'ink')
      for(let i=0;i<5;i++){
        const p=(r,t,z)=>[r*cos(i*tau/5+t),.46+r*sin(i*tau/5+t),z]
        quad(p(.108,-.267,.362),p(.343,-.42,.335),p(.357,.423,.351),p(.102,.225,.379),'slate')
      }
      cylinder(0,.46,.372,.131,.092,'rubber',10,orient,'berry')
      for(let j=0;j<2;j++){
        pad(.464,.34+j*.24,-.02,.252,.142,'ink',.03,right)
        pad(.469,.34+j*.24,-.02,.199,.083,'mint',.015,right)
      }
      pad(.191,.925,.014,.143,.446,'berry',0,up)
      pad(.191,.868,.294,.143,.085,'berry')
      break
    }
    case 'mains':{
      block(0,.619,0,.625,1.212,.422,'rubber',.053)
      block(0,.628,.213,.552,.927,.051,'slate',.039)
      for(const y of [.316,.928])block(-.279,y,.244,.083,.159,.094,'brass',.013)
      block(0,1.179,0,.692,.16,.458,'bone',.051)
      block(0,.084,0,.687,.168,.47,'bone',.03)
      pad(.088,1.265,0,.129,.455,'berry',0,up)
      pad(.088,1.183,.236,.129,.145,'berry')
      pad(.316,.718,0,.403,.114,'berry',0,right)
      for(let i=-1;i<=1;i++)pad(i*.171,.085,.239,.127,.056,'ink',.01)
      cylinder(.016,.932,.258,.111,.042,'ink',12,orient,'brass')
      disc(.016,.932,.283,.079,'mint')
      block(.023,.575,.295,.421,.179,.128,'bone',.046)
      pad(.023,.575,.364,.123,.135,'ink',.018)
      block(.023,.676,.391,.069,.206,.081,'berry',.019)
      break
    }
    case 'drum':{
      cylinder(0,.493,0,.34,.938,'tide',14,up,'bone')
      for(const y of [.033,.327,.666,.958])cylinder(0,y,0,.362,.045,'rubber',14,up,y>.9?'bone':'rubber')
      cylinder(.143,1.01,-.113,.071,.069,'ink',7,up,'mint')
      const path=(y,s)=>{const a=1.972*(y-.54)+s;return [.346*sin(a),y,.346*cos(a)]}
      for(let j=0;j<14;j++){
        const y=.05+j*.063
        quad(path(y,-.167),path(y,.167),path(y+.063,.167),path(y+.063,-.167),'berry')
      }
      const corners=[[0,.613,.363],[-.136,.397,.363],[.136,.397,.363]]
      for(let i=0;i<3;i++)stroke(corners[i],corners[(i+1)%3],.029,'mint')
      break
    }
    case 'pipe-elbow':{
      const r=.351,R=.636
      const path=Array.from({length:10},(_,i)=>{
        const a=Math.PI*.5*i/9
        return [0,.116+R*sin(a),.251-R*cos(a)]
      })
      tube(path,[1,0,0],r,10,i=>i===5?'berry':'tide',false)
      for(let j=0;j<2;++j){
        const [x,y,z]=j?path[9]:path[0]
        const f=j?orient:(u,v,d)=>[u,-d,v]
        cylinder(...offset(x,y,z,f)(0,0,.032),.437,.111,'slate',12,f,'bone')
        disc(...offset(x,y,z,f)(0,0,.094),.293,'ink',12,f)
        for(let i=0;i<6;i++){
          const a=tau*i/6
          cylinder(...offset(x,y,z,f)(.364*cos(a),.364*sin(a),.111),.035,.042,'rubber',5,f,'brass')
        }
      }
      break
    }
    case 'service-lamp':{
      const body=(z,w,h)=>ellipse(w,h,14).map(([x,y])=>[x,.525+y,z])
      const A=body(-.115,.523,1.05),B=body(.078,.523,1.05),C=body(.143,.467,.994),D=body(.171,.398,.88)
      fill(A,'ink',true);bridge(A,B,'slate');bridge(B,C,'rubber')
      bridge(C,D,'berry')
      const E=body(.241,.314,.791)
      bridge(D,E,'mint');fill(E,'mint')
      for(const y of [.325,.726])
        tube([[-.228,y,.087],[-.221,y,.208],[-.153,y,.274],[.153,y,.274],[.221,y,.208],[.228,y,.087]],
          [0,1,0],.03,6,'bone')
      break
    }
    case 'parts-rack':{
      feet(1.251,.642,.113)
      block(0,.818,-.303,1.183,1.452,.092,'rubber',.034)
      for(const s of [-1,1]){
        block(s*.555,.818,.009,.096,1.464,.656,'slate',.023)
        pad(s*.555,.804,.341,.055,1.39,'bone')
      }
      for(const h of [.143,.656,1.115,1.501]){
        block(0,h,0,1.261,.082,.716,'slate',.032)
        pad(0,h,.364,1.157,.041,h>1.4?'berry':'bone')
      }
      block(0,1.303,.052,1.018,.298,.613,'blue',.054)
      block(0,1.302,.385,.384,.066,.081,'bone',.023)
      for(let s of [-1,1]){
        const x=.252*s,y=.397
        cylinder(x,y,.047,.208,.469,'blue',10,orient,'brass')
        cylinder(x,y,.299,.137,.062,'rubber',10,orient,'bone')
        cylinder(x,y,.354,.077,.074,'brass',10)
      }
      for(let i=0;i<3;i++){
        const path=[]
        for(let j=0;j<=9;j++){
          const a=j*tau/9
          path.push([.324*sin(a),.764+.103*i,.035+.213*cos(a)])
        }
        tube(path,[0,1,0],.052,5,'brass')
      }
      cylinder(.246,.943,.3,.071,.176,'slate',8,orient,'mint')
      break
    }
    case 'relay-shell':{
      const section=(w,d,h)=>polygon(w,d,.32).map(([x,z])=>[x,h,-z])
      const A=section(7.92,5.236,0),B=section(7.82,5.156,.35),C=section(7.4,4.75,1.021)
      const D=section(6.781,4.166,2.901),E=section(7.149,4.645,3.063),F=section(6.936,4.412,3.578)
      fill(A,'rubber',true);bridge(A,B,'rubber');bridge(B,C,'bone')
      const stripe=t=>C.map((p,i)=>p.map((v,j)=>v+(D[i][j]-v)*t))
      bridge(C,stripe(.22),'berry');bridge(stripe(.22),D,'bone')
      bridge(D,E,'ink');bridge(E,F,'slate');fill(F,'rubber')
      block(-.979,1.41,2.482,3.31,2.82,.838,'ink',.296)
      block(-.979,1.393,2.941,3.116,2.791,.184,'bone',.247)
      pad(-.979,1.249,3.041,2.686,2.498,'ink',.228)
      for(let s of [-1,1])pad(-.979+s*.65,1.213,3.059,1.24,2.29,'berry',.159)
      block(-.979,2.891,2.78,3.122,.617,.842,'rubber',.179)
      badge(-.979,2.896,3.21,2.83,.491)
      block(2,1.948,2.326,1.708,1.697,.344,'bone',.184)
      pad(2,1.948,2.509,1.455,1.435,'ink',.126)
      pad(2,1.948,2.519,1.187,1.212,'slate',.103)
      block(1.51,3.84,-.66,1.066,.71,.937,'brass',.053)
      block(1.51,4.186,-.66,1.407,.196,1.215,'bone',.069)
      break
    }
    default:throw Error('Unknown prop '+name)
  }
  const bottom=Math.min(...faces.flatMap(face=>face.points.map(p=>p[1])))
  const exposed=faces.filter(visible)
  for(const face of exposed)face.points=face.points.map(([x,y,z])=>[x,y-bottom,z])
  separateCoplanar(exposed)
  return exposed
}
// Keep coplanar and sub-grid overlapping surface layers cleanly separated
// (>= 3.6 mm, safely above 1/512 m * sqrt(2) = 2.76 mm even when rotated).
// Moving all vertices of an upper primitive lying on the colliding plane
// keeps extruded blocks and cylinders watertight with zero side cracks.
function separateCoplanar(exposed){
  const dot=(a,b)=>a[0]*b[0]+a[1]*b[1]+a[2]*b[2]
  const overlap2=(t1,t2)=>{
    for(const t of [t1,t2]){
      for(let i=0;i<3;i++){
        const a=t[i],b=t[(i+1)%3],ex=b[0]-a[0],ey=b[1]-a[1],l=Math.hypot(ex,ey)
        if(l<1e-9)continue
        const ax=-ey/l,ay=ex/l
        let m1=Infinity,M1=-Infinity,m2=Infinity,M2=-Infinity
        for(const [x,y] of t1){const p=x*ax+y*ay;if(p<m1)m1=p;if(p>M1)M1=p}
        for(const [x,y] of t2){const p=x*ax+y*ay;if(p<m2)m2=p;if(p>M2)M2=p}
        if(M1<=m2+1e-4||M2<=m1+1e-4)return false
      }
    }
    return true
  }
  const minGap=.0036
  const origLo=[Infinity,Infinity,Infinity],origHi=[-Infinity,-Infinity,-Infinity]
  for(const f of exposed)if(!f.receiver)for(const p of f.points)for(let k=0;k<3;k++){
    if(p[k]<origLo[k])origLo[k]=p[k];if(p[k]>origHi[k])origHi[k]=p[k]
  }
  const byPart=new Map()
  for(const f of exposed){
    if(f.receiver)continue
    let list=byPart.get(f.part)
    if(!list){list=[];byPart.set(f.part,list)}
    list.push(f)
  }
  const exceeds=(f,n,delta)=>f.points.some(p=>{
    for(let k=0;k<3;k++){
      const v=p[k]+n[k]*delta
      if(v<origLo[k]-1e-5||v>origHi[k]+1e-5)return true
    }
    return false
  })
  for(let pass=0;pass<6;pass++){
    const pre=[]
    for(let idx=0;idx<exposed.length;idx++){
      const f=exposed[idx]
      if(f.receiver)continue
      const n=f.n,d=dot(n,f.points[0])
      const up=Math.abs(n[1])<.9?[0,1,0]:[1,0,0]
      const u=unit(cross(n,up)),v=cross(n,u)
      const pts2=f.points.map(p=>[dot(p,u),dot(p,v)])
      let x0=Infinity,x1=-Infinity,y0=Infinity,y1=-Infinity
      for(const [x,y] of pts2){if(x<x0)x0=x;if(x>x1)x1=x;if(y<y0)y0=y;if(y>y1)y1=y}
      pre.push({idx,f,n,d,u,v,pts2,bb:[x0,y0,x1,y1]})
    }
    const shifts=new Map()
    for(let i=0;i<pre.length;i++){
      const a=pre[i]
      for(let j=i+1;j<pre.length;j++){
        const b=pre[j]
        if(a.f.key===b.f.key||a.f.part===b.f.part)continue
        if(dot(a.n,b.n)<.995)continue
        const gap=Math.abs(b.d-a.d)
        if(gap>=minGap-1e-5)continue
        const bpts=b.f.points.map(p=>[dot(p,a.u),dot(p,a.v)])
        let bx0=Infinity,bx1=-Infinity,by0=Infinity,by1=-Infinity
        for(const [x,y] of bpts){if(x<bx0)bx0=x;if(x>bx1)bx1=x;if(y<by0)by0=y;if(y>by1)by1=y}
        if(a.bb[2]<=bx0+1e-4||bx1<=a.bb[0]+1e-4||a.bb[3]<=by0+1e-4||by1<=a.bb[1]+1e-4)continue
        if(!overlap2(a.pts2,bpts))continue
        const upper=(Math.abs(b.d-a.d)>2e-4)?(b.d>a.d?b:a):b
        const lower=(upper===b)?a:b
        // Never push a floor-contact bottom plane below y=0.
        if(upper.n[1]<-.99&&upper.f.points.every(p=>p[1]<1e-4))continue
        const need=minGap-(dot(upper.n,upper.f.points[0])-dot(upper.n,lower.f.points[0]))
        if(need<=1e-5)continue
        // Keep the prop's outer bounding box unchanged so room furniture layout
        // and collision hulls never shift: recess lower inward if moving upper expands the box.
        let target=upper,dir=1
        if(exceeds(upper.f,upper.n,need)&&!exceeds(lower.f,lower.n,-need)){
          target=lower;dir=-1
        }
        const pkey=`${target.f.part}:${dir}:${Math.round(target.n[0]*20)},${Math.round(target.n[1]*20)},${Math.round(target.n[2]*20)},${Math.round(target.d*2000)}`
        const cur=shifts.get(pkey)
        if(!cur||need>cur.need)shifts.set(pkey,{part:target.f.part,n:target.n,d:target.d,need,dir})
      }
    }
    if(!shifts.size)break
    for(const {part:pid,n,d,need,dir} of shifts.values()){
      const list=byPart.get(pid)
      if(!list)continue
      const delta=need*dir
      for(const f of list){
        let moved=false
        for(let k=0;k<3;k++){
          const p=f.points[k]
          if(Math.abs(dot(p,n)-d)<5e-4){
            f.points[k]=[
              Math.max(origLo[0],Math.min(origHi[0],p[0]+n[0]*delta)),
              Math.max(origLo[1],Math.min(origHi[1],p[1]+n[1]*delta)),
              Math.max(origLo[2],Math.min(origHi[2],p[2]+n[2]*delta)),
            ]
            moved=true
          }
        }
        if(moved){
          const cr=cross(sub(f.points[1],f.points[0]),sub(f.points[2],f.points[0]))
          if(Math.hypot(...cr)>1e-9)f.n=unit(cr)
        }
      }
    }
  }
}
const limits={terminal:900,television:700,'fuel-pump':900,generator:1100,'vent-box':600,mains:450,
              drum:320,'pipe-elbow':500,'service-lamp':560,'parts-rack':1500,'relay-shell':1200}
const collection=new Map()
function register(recipes) {
  for(const [key,limit] of Object.entries(recipes.limits)){
    if(Object.hasOwn(limits,key))throw Error('Duplicate prop '+key)
    collection.set(key,recipes)
    limits[key]=limit
  }
}
for(const file of ['vehicles','salvage','lived-in','roadside','home','plant','shop','chapel','machinery','boiler','barriers','furnishings','pipe-network','life','hides','circuit','watch'])
  register(require('./'+file+'.cjs'))
const cache=new Map()
function mesh(name){
  if(!cache.has(name))cache.set(name,require('./blender-props.cjs').load(name,palette)||build(name))
  return cache.get(name)
}
// Rotation around +Y is enough for floor and wall placements. Bake triangles
// directly into the existing streams, with no per-object runtime draw call.
function place(tri,name,x,y,z,scale=1,yaw=0){
  const a=cos(yaw),b=sin(yaw)
  const rotate=([u,v,d])=>[u*a+d*b,v,d*a-u*b]
  const point=p=>rotate(p).map((f,i)=>f*scale+[x,y,z][i])
  for(const face of mesh(name)){
    if(face.receiver)continue
    const n=rotate(face.n)
    tri(...face.points.map(point),palette[face.key],n,emit(face.key)?1:13)
  }
}
module.exports={mesh,place,limits,palette,emit,register}

// Surface graph shared by the district baker and the simulation. Coordinates
// are metres in X,Z. All room connections stop at the outside threshold.
'use strict'
const ASPHALT=1, TRAIL=2, DECK=3, PAVEMENT=4

function kestrel(road,trail,deck,walk){
  // South bus loop. The lay-by and pavement run along the shelter and phone.
  road(2.55,[0,76],[0,61.5],[9.8,61.5],[12.3,58.8],[12.3,54.5],[13.7,51],[13.7,46],[13.7,33],[13.7,22],[14.9,17.3])
  road(2.06,[0,61.5],[-9.3,61.5],[-11.84,58.1],[-11.84,42],[-8.4,39.8],[-1.8,39.8],[-1.8,17.3])
  road(2.02,[-1.8,39.8],[6.7,39.8],[9.4,36.6],[13.7,36.6])
  walk(1.24,[-4,57],[-4,61.5])
  walk(1.27,[4,43],[4,39.8])
  walk(.81,[-5.15,39.8],[-5.15,35],[-5.15,30],[-5.15,28],[-1.8,28])
  walk(.81,[-5.15,35],[-1.8,35])
  walk(.92,[-11.84,55.35],[-18.98,55.35])

  // Freight ring threads the clearance between the mill, tanks and high rises.
  road(2.07,[-22.51,17.3],[-1.8,17.3],[14.9,17.3],[15.8,14],[15.8,5.6],[21.51,.4])
  road(1.91,[21.51,.4],[21.51,-5],[21.51,-11.8],
       [18.4,-15.6],[15.8,-17.6],[-15.9,-17.6],[-16,-10.5],[-17.3,-7.22],[-21.8,-7.1],[-22.51,-5.15],[-22.51,17.3])
  walk(1.28,[-6,13],[-6,17.3])
  walk(1.28,[6,-13],[6,-17.6])
  road(2.48,[-22.51,-5.15],[-46,-5.15],[-55.1,-5.15],[-55.1,30.3])
  walk(1.29,[-46,0],[-46,-5.15])
  walk(1.24,[-38,24],[-38,27.27],[-35.7,29.67])
  trail(1.15,[-55.1,30.3],[-52.9,35.5],[-43.3,36.8],[-36.3,32.9],[-35.7,29.67],[-28.5,29.67],
        [-22.51,28.45],[-22.51,17.3])
  // Farm road and a climbing track to the hollow west of the relay.
  road(1.98,[-9.3,61.5],[-18,58.9],[-33,57],[-45,57],[-52,58],[-56,63],[-56,69])
  trail(1.04,[-70,55],[-66.84,50.06],[-64.4,49.44],[-63,53],[-57,55.6],[-52,58])
  trail(.98,[-52,58],[-55.7,47.7],[-53.6,40.1],[-52.9,35.5])
  trail(.95,[-70,55],[-74.78,53.18],[-76.5,43],[-71,31],[-70,18],[-59,12],[-55.1,12])

  // The cold store spur skirts the rear of the Exchange and the old kiosk.
  road(2.41,[0,-17.6],[0,-26],[-3.45,-32.7],[-3.45,-44.64],[-8,-44.64])
  walk(1.25,[-8,-50],[-8,-44.64])
  road(2.09,[0,-26],[-18,-26],[-22,-26.63],[-31,-28.05],[-44,-28.05],[-59.7,-28.05],[-64,-26.8],[-66.7,-31.3],[-71.73,-31.3],[-74,-25])
  walk(1.16,[-44,-36],[-44,-28.05])
  trail(1.04,[-46,-5.15],[-46.5,-10],[-47,-15.3],[-42.4,-23],[-44,-28.05])
  trail(.91,[-74,-25],[-73.2,-12.4],[-72.7,-10],[-71.4,-3],[-55.1,-5.15])
  road(1.96,[-22,-26.63],[-22,-47],[-22,-58.2],[-22,-68.3],[-2,-68.3])
  walk(1.25,[-2,-64],[-2,-68.3])
  trail(1.08,[-2,-68.3],[4.7,-68.6],[7.04,-62.4],[7.04,-52.4],[6.07,-45.2],[-3.45,-44.64])
  road(1.96,[-22,-58.2],[-41,-58.2],[-52,-58.2],[-60.4,-62.8],[-61.7,-67.4],[-63,-72])
  walk(1.12,[-52,-52],[-52,-58.2])
  trail(1.05,[-26,-75],[-22,-68.3])
  trail(.95,[-26,-75],[-34.6,-70.7],[-50,-70.1],[-61.7,-67.4])
  trail(1.06,[-74,-25],[-72.6,-31.8],[-68.5,-35],[-69.4,-47],[-65,-54],[-60.4,-62.8])

  // Forecourt, bypass and the lane leading to both bunker entrances.
  road(1.68,[15.8,-17.6],[15.8,-24.1],[15.8,-29.8])
  walk(.96,[15.8,-29.8],[16.05,-32.25])
  walk(1.04,[15.8,-24.1],[10,-23.55],[6.1,-20.8],[6,-17.6])
  walk(.87,[21.9,-37.25],[21.9,-39.4],[24.9,-39.4],[24.9,-32.5],[24.9,-20.2],[21.51,-11.8])
  road(2.21,[21.51,-11.8],[42,-11.8],[51,-11.8],[60,-10.4],[65.66,-10.4],[68,-9.2],[68,-7])
  walk(1.16,[33,-18],[33,-11.8])
  road(1.96,[24.9,-39.4],[41,-39.4],[50.9,-39.4],[55,-33],[55,-22],[60,-10.4])
  walk(1.17,[41,-34],[41,-39.4])
  trail(1.06,[71,-60],[60,-59],[47,-61.2],[37,-57],[34,-50.2],[34,-39.4])
  trail(.94,[71,-60],[75.83,-57.7],[75.54,-53],[72.3,-47],[66,-33],[68,-22],[68,-9.2])
  trail(.91,[37,-57],[33,-65.3],[26,-68],[16,-74],[6,-73],[4.7,-68.6])

  // Pump island has separate access from the flood gate and the north bank.
  road(2.12,[42,-11.8],[42,-6],[42,.15])
  trail(1.15,[68,-7],[67.4,-3],[67,.15])
  trail(1.19,[68,-7],[70.22,-7])
  deck(1.29,[42,.15],[42,11.4],[52,15.8],[52,21.5])
  deck(1.17,[67,.15],[67,9],[58.6,14.3],[52,15.8])
  deck(1.13,[76,9],[67,9],[66,24],[66,36],[56,40.5],[56,34.5])
  deck(1.27,[66,36],[66,55],[62,67])
  deck(1.06,[76,76],[76.34,71],[75,69],[72,60.5],[66,55])
  trail(1.08,[13.7,46],[20,48.5],[26,52],[30.05,52])
  deck(1.07,[30.05,52],[44.2,52],[50,46.4],[56,40.5])
}

function marsh(road,trail,deck,walk){
  // The chapel lane bends east, leaving the long nave walkable at both ends.
  road(2.13,[0,76],[0,67],[0,60],[4.1,58.45],[6.56,58.45],[6.54,53],[6.54,40.5])
  road(1.66,[6.54,40.5],[5.3,38.51],[4.65,34])
  road(2.13,[4.65,34],[0,24],[0,12],[0,5.25],
       [0,-25.02],[0,-39.4],[.2,-55.4],[4.3,-68])
  walk(1.22,[0,56],[0,60])
  trail(1.07,[-8,40],[-8,34],[4.65,34])
  // Drain works service circuit, low road to the sluice and the lumber mill.
  road(1.98,[0,5.25],[10,5.25],[22.5,5.25],[26,3.9],[30.1,1.4])
  walk(1.27,[10,-2],[10,5.25])
  road(1.88,[0,-25.02],[20,-25.02],[35.9,-25.02],[39,-19.3],[39,-6],[36.9,1.35])
  walk(1.22,[20,-22],[20,-25.02])
  road(1.87,[0,-39.4],[13.7,-39.4],[24,-41])
  walk(1.22,[24,-41],[24,-48])
  road(1.81,[4.3,-68],[18,-68],[35.8,-68],[54,-62],[65,-65],[74,-63])
  walk(1.22,[18,-64],[18,-68])
  trail(.97,[74,-63],[69.4,-49],[59.2,-38],[62,-23],[70,-12])
  trail(1.09,[54,-62],[49.1,-52.1],[51.5,-40],[43.6,-33.6],[35.9,-25.02])
  trail(.87,[43.6,-33.6],[36.8,-39.2],[24,-41])
  trail(1.1,[4.3,-68],[-11.7,-73],[-15.9,-77.2],[-21.7,-77.5],[-24,-76],[-35.7,-70.3],[-49.8,-67],[-58.2,-63.2],[-62,-63.2],[-62,-67])
  // An unsealed westward approach follows the lodge clearings.
  road(1.93,[0,5.25],[-21.6,5.25],[-39,1.4],[-54,1.4],[-54,-15.4],[-54,-24.3])
  walk(1.11,[-54,-29],[-54,-24.3])
  trail(1.07,[-48,-43],[-48,-50.7],[-44.4,-57.2],[-49.8,-67])
  trail(.97,[-62,-67],[-65.8,-55],[-68.6,-46],[-64,-31.4],[-69,-24],[-73.2,-24.3],[-76,-18])
  trail(1.13,[-76,-18],[-74.26,-22.08],[-71.56,-22.99],[-70.25,-20.44],[-67,-16.5],[-54,-15.4])
  trail(.99,[-54,-24.3],[-44,-23.7],[-30,-25.5],[-17,-20],[-12,-23.1],[0,-25.02])
  trail(.96,[-48,-50.7],[-37,-54],[-23,-47],[-19.5,-39.2],[-13.75,-39.2],[0,-39.4])

  // Farm ring connects both faces of the barn, the chapel and pyre exit.
  // North and south forks on the same ridge cut. A path along the foot
  // of the embankment lets a scavenger change approaches before the barn.
  trail(1.24,[-39,1.4],[-39,7.2],[-34,10.2],[-34,13],[-34,15.9],[-36,19])
  trail(1.12,[-54,1.4],[-53.5,12],[-53.3,16.7],[-54,35],[-50,42],[-42,42],[-42,37])
  trail(1.18,[-21.6,5.25],[-27.6,8.25],[-34,10.2])
  trail(1.14,[-34,15.9],[-27.6,16],[-27,24],[-22,34],[-8,34])
  trail(.85,[-53.3,16.7],[-45,16.1],[-34,15.9])
  trail(1,[-22,34],[-25.5,44.5],[-42,42],[-39,54.4],[-39,69])
  trail(.96,[-25.5,44.5],[-19.5,52.4],[-13,57.5],[-11.6,64.5],[0,67])
  trail(.96,[-73,56],[-70.57,59.54],[-66.44,59.7],[-64,52.7],[-55.2,55.4],[-47,53.1],[-39,54.4])
  trail(.88,[-73,56],[-74.85,50.35],[-67,41.5],[-63.1,32.4],[-67.2,20],[-68,14],[-67,8],[-62,4],[-54,1.4])

  // Timber walks keep to gaps in the broken surge barrier. Short spurs
  // leave the long crossings clear of the two pump houses.
  deck(1.05,[30.1,1.4],[32.7,1.4],[36.9,1.35],[37,6.45],[37,9])
  deck(1.04,[37,6.45],[45,3.8],[55,1.55],[67,1.55])
  trail(1.12,[70,-12],[67,1.55])
  deck(1.07,[67,1.55],[71,13.6],[76,25],[73.8,28],[71.5,31],[67,38.9],[55,38.9],[44,38.9],[44,44])
  deck(1.15,[43,23],[43,28],[43,34.5],[44,38.9])
  trail(1.1,[6.54,40.5],[13.9,46.8],[24.9,46.8],[30.1,41])
  deck(1.12,[30.1,41],[37.5,36.4],[43,34.5])
  deck(1.21,[40,58],[40,63.5],[52.4,65],[59,71])
  deck(.96,[67,38.9],[67,54.4],[62.6,62.9],[52.4,65])
  deck(1.06,[76,76],[74,67],[69.5,61.8],[62.6,62.9])
  deck(.92,[52.4,65],[57,54.2],[55,38.9])
}

// Split at real junctions. The resulting edges share exact endpoints even
// for a pavement landing at the midpoint of a long road.
function split(lines){
  const cuts=lines.map(()=>[0,1]),result=[]
  const add=(i,t)=>{if(t>1e-6&&t<1-1e-6)cuts[i].push(t)}
  const round=x=>Math.round(x*1e4)/1e4
  for(let i=0;i<lines.length;i++){
    const a=lines[i],dx=a.X-a.x,dz=a.Z-a.z
    for(let j=i+1;j<lines.length;j++){
      const b=lines[j],ux=b.X-b.x,uz=b.Z-b.z,k=dx*uz-dz*ux
      if(Math.abs(k)<1e-8)continue
      const mx=b.x-a.x,mz=b.z-a.z,p=(mx*uz-mz*ux)/k,q=(mx*dz-mz*dx)/k
      if(p< -1e-6||p>1+1e-6||q< -1e-6||q>1+1e-6)continue
      add(i,p);add(j,q)
    }
    const along=t=>[round(a.x+dx*t),round(a.z+dz*t)]
    cuts[i].sort((a,b)=>a-b)
    for(let j=1;j<cuts[i].length;j++){
      const [x,z]=along(cuts[i][j-1]),[X,Z]=along(cuts[i][j])
      if(x!==X||z!==Z)result.push({x,z,X,Z,r:a.r,kind:a.kind})
    }
  }
  return result
}

module.exports=function roads(W,silt=false){
  const lines=[]
  const add=kind=>(r,...path)=>{
    for(let i=1;i<path.length;i++){
      const [x,z]=path[i-1],[X,Z]=path[i]
      lines.push({x,z,X,Z,r,kind})
    }
  }
  const route=silt?marsh:kestrel
  route(add(ASPHALT),add(TRAIL),add(DECK),add(PAVEMENT))
  const segments=split(lines)
  const rooms=silt?W.rooms:[...W.rooms,W.kioskArea]
  // Spatial bins keep the offline road mask independent of graph size.
  const buckets=new Map(),cell=x=>Math.floor(x/8),index=(i,j)=>j*64+i
  for(const s of lines){
    const {x,z,X,Z,r}=s
    for(let i=cell(Math.min(x,X)-r-2);i<=cell(Math.max(x,X)+r+2);i++)
      for(let j=cell(Math.min(z,Z)-r-2);j<=cell(Math.max(z,Z)+r+2);j++){
        const key=index(i,j)
        if(!buckets.has(key))buckets.set(key,[])
        buckets.get(key).push(s)
      }
  }
  function near(x,z,s,pad){
    const r=s.r+pad
    if(r<=0)return false
    const dx=s.X-s.x,dz=s.Z-s.z,px=x-s.x,pz=z-s.z
    const k=Math.max(0,Math.min(1,(px*dx+pz*dz)/(dx*dx+dz*dz)))
    const a=px-dx*k,b=pz-dz*k
    return a*a+b*b<=r*r
  }
  const priority=[0,3,1,4,2]
  function at(x,z,pad=0){
    const group=pad>2?lines:buckets.get(index(cell(x),cell(z)))
    if(!group)return 0
    for(const room of rooms)if(Math.abs(room.x-x)<room.w/2&&Math.abs(room.z-z)<room.d/2)return 0
    let best=0
    for(const s of group)
      if(priority[s.kind]>priority[best]&&near(x,z,s,pad))best=s.kind
    return best
  }
  for(const set of [W.bushes,W.trees])for(let i=set.length-1;i>=0;i--){
    const p=set[i]
    if(at(p.x,p.z,p.w/2))set.splice(i,1)
  }
  function draw(kit,terrain){surface(lines,kit,terrain,near,silt)}
  return {segments,at,draw}
}

// The road mask provides the broad material. Keep geometry for silhouettes,
// broken paint, crossing boards and raised edges only. No additional batches.
function surface(lines,kit,terrain,near,silt){
  const {quad,tri}=kit,{height,normal}=terrain
  const chalk=[.60,.54,.43],gold=[.68,.374,.154],stone=[.271,.296,.342]
  const shadow=[.104,.12,.161],gravel=[.287,.207,.15],cedar=[.31,.217,.185]
  // Faded pedestrian stripes belong at the bus stop, warehouse and service
  // entrances. Leave the farm lanes and western tracks unpainted.
  const crossings=silt?[[10,5.25],[20,-25.02]]:[[0,67],[-1.8,28],[-46,-5.15],[15.8,-21.5],[6,-17.6]]
  const tone=(c,k)=>c.map(v=>v*k)
  let seed=1986
  const rand=()=>((seed=(Math.imul(seed,1664525)+1013904223)>>>0)/4294967296)
  for(const s of lines){
    const {x,z,X,Z,r,kind}=s
    const len=Math.hypot(X-x,Z-z),u=(X-x)/len,v=(Z-z)/len
    const xy=(t,w)=>[x+u*t-v*w,z+v*t+u*w]
    const pt=(t,w,bias)=>{
      const [a,b]=xy(t,w)
      return [a,height(a,b)+bias,b]
    }
    const n=(t,w)=>normal(...xy(t,w))
    const crosses=(t,w,pad)=>{
      const [a,b]=xy(t,w)
      return lines.some(o=>o!==s&&near(a,b,o,pad))
    }
    function flat(a,b,l,h,dy,c){
      if(h<l)[l,h]=[h,l]
      const t=(a+b)*.5,w=(l+h)*.5
      if(h-l>.87||(h-l>.22&&Math.abs(height(...xy(t,l))+height(...xy(t,h))-2*height(...xy(t,w)))>.012)){
        flat(a,b,l,w,dy,c)
        flat(a,b,w,h,dy,c)
      }else quad(pt(a,l,dy),pt(a,h,dy),pt(b,h,dy),pt(b,l,dy),c,n(t,w))
    }
    // Subdivide long courses only where a change in grade would swallow a
    // low kerb or raise a stripe into the air.
    function course(a,b,w,draw){
      const m=(a+b)*.5,ya=height(...xy(a,w)),yb=height(...xy(b,w)),ym=height(...xy(m,w))
      if(b-a>.32&&Math.abs(ya+yb-2*ym)>.017){
        course(a,m,w,draw)
        course(m,b,w,draw)
      }else draw(a,b,(yb-ya)/(b-a))
    }
    if(kind===ASPHALT){
      const marks=[]
      for(const [a,b] of crossings){
        const t=(a-x)*u+(b-z)*v,offset=(b-z)*u-(a-x)*v
        if(Math.abs(offset)>.02||t<1.2||t>len-1.2)continue
        marks.push(t)
        const pitch=(2*r-.74)/7
        for(let j=-3;j<=3;j++){
          const w=j*pitch,lo=w-pitch*.29,hi=w+pitch*.29
          const stripe=(a,b)=>course(a,b,w,(p,q)=>flat(p,q,lo,hi,.018,tone(chalk,j%2?.77:.93)))
          if(j===2){stripe(t-.83,t-.43);stripe(t+.19,t+.89)}
          else stripe(t-(j===-1?.6:.88),t+.89)
        }
      }
      for(const side of [-1,1]){
        const offset=side*r,pieces=Math.ceil(len/2.32)
        for(let j=0;j<pieces;j++){
          const a=j*len/pieces+.021,b=(j+1)*len/pieces-.021
          if(crosses(a,offset,.14)||crosses(b,offset,.14)||crosses((a+b)/2,offset,.14))continue
          const k=.81+.22*rand(),w=r-.113
          course(a,b,offset,(from,to,grade)=>{
            const outside=side*(r+.083),inside=side*w
            const steep=Math.abs(grade)>.23,dy=steep?.054:.112
            const cap=steep?gravel:stone
            flat(from,to,inside,outside,dy,tone(cap,k))
            for(const [d,f] of [[inside,-side],[outside,side]]){
              const [l,h]=f>0?[from,to]:[to,from]
              quad(pt(l,d,-.028),pt(h,d,-.028),pt(h,d,dy),pt(l,d,dy),
                   tone(cap,k*(f===side?.54:.69)),[-v*f,0,u*f])
            }
            if(!steep&&j%5===0&&to-from>.64)
              flat(from+.05,from+.44,inside,outside,dy+.013,rand()>.25?gold:chalk)
          })
          // Narrow drain grates set against level stretches of the kerb.
          const middle=(a+b)*.5,across=side*(r-.342)
          if(j===2&&side===1&&len>12&&!marks.some(t=>Math.abs(t-middle)<1.6)&&
             Math.abs(height(...xy(a,across))-height(...xy(b,across)))<.022){
            flat(middle-.4,middle+.4,across-.17,across+.17,.012,shadow)
            for(let q=-2;q<=2;q++){
              const t=middle+.137*q
              flat(t-.023,t+.023,across-.139,across+.139,.024,stone)
            }
          }
        }
      }
      if(len<5||r<1.8)continue
      const count=Math.floor(len/4.8)
      for(let k=0;k<count;k++){
        const mid=(k+.5)*len/count
        if(marks.some(t=>Math.abs(t-mid)<2)||crosses(mid,0,.57)||rand()<.11)continue
        const a=mid-.88,b=mid+.43+.55*rand()
        const dye=rand()>.2?chalk:gold
        course(a,b,0,(l,h)=>flat(l,h,-.061,.061,.019,dye))
        if(rand()>.5)flat(b+.079,b+.29,-.055,.026,.015,dye)
      }
    }else if(kind===DECK){
      // Miter a boardwalk into its neighbour. The outside edge lengthens
      // on bends while the inside edge shortens. Forks share a centre seam.
      function edge(a,b,forward){
        let high=-Infinity,low=Infinity
        for(const o of lines){
          if(o.kind!==DECK||o===s)continue
          let dx,dz
          if(o.x===a&&o.z===b){dx=o.X-a;dz=o.Z-b}
          else if(o.X===a&&o.Z===b){dx=o.x-a;dz=o.z-b}
          else continue
          const k=(u*dz-v*dx)/(Math.hypot(dx,dz)-forward*(u*dx+v*dz))
          high=Math.max(high,k);low=Math.min(low,k)
        }
        if(high===-Infinity)return ()=>0
        return w=>Math.max(-len*.28,Math.min(len*.28,w*(w<0?low:high)))
      }
      const start=edge(x,z,1),finish=edge(X,Z,-1)
      const count=Math.ceil(len/.332)
      for(let j=0;j<count;j++){
        const wood=tone(cedar,.73+.52*rand()),width=r*(.968+.03*rand())
        const at=(i,w,bias=.005)=>{
          const a=start(w),b=len-finish(w)
          return pt(a+(b-a)*i/count,w,bias)
        }
        // The shallow deck is below projected ground ink, so it does not
        // conceal a footprint or change the playable height of the crossing.
        for(const [l,h] of [[-width,0],[0,width]])
          quad(at(j+.041,l),at(j+.041,h),at(j+.959,h),at(j+.959,l),wood,[0,1,0])
        if(j%7===3){
          for(const side of [-1,1]){
            const a=(side*.795-.075)*r,b=(side*.795+.075)*r
            quad(at(j+.22,a,.018),at(j+.22,b,.018),at(j+.78,b,.018),at(j+.78,a,.018),
                 j%3?shadow:gold,[0,1,0])
          }
        }
      }
    }else if(kind===TRAIL){
      // Small patches of exposed stone on the outer shoulder suggest
      // erosion without adding another continuous mesh under the path.
      for(let m=1.22;m<len-.3;m+=2.3+rand()*2.1){
        const w=(rand()<.5?-1:1)*(r+.04)
        if(crosses(m,w,.12))continue
        const t=.12+rand()*.26
        tri(pt(m-t,w,.019),pt(m,w+.119,.031),pt(m+t,w-.038,.014),tone(gravel,.74+.35*rand()),n(m,w))
      }
    }else{
      const count=Math.floor(len/1.38)
      for(let j=1;j<=count;j++){
        const t=j*len/(count+1)
        if(crosses(t,0,.03))continue
        flat(t-.019,t+.019,-r*.93,r*.93,.015,shadow)
      }
    }
  }
}

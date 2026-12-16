// Hand-fitted barriers. Each entry is a north/south opening in metres,
// ordered west to east. Width is the span between the two marker posts.
'use strict'
const freight=[
  [-72.7,-10,3.1],[-46.5,-10,2.83],[-16,-10.5,4.5],
  [21.51,-5,3.34],[42,-6,4.94],[67.4,-3,3.1]
]
const flood=[
  [-68,14,3.16],[-53.5,12,2.98],[-34,13,3.35],
  [0,12,4.84],[43,28,3.98],[73.8,28,3.5]
]
module.exports=function crossings(world,silt,kit){
  const {fence,solid,art,S,W}=kit
  const first=world.walls.length
  const cuts=(silt?flood:freight).map(([x,z,w])=>({x,z,w,left:x-w/2,right:x+w/2}))
  const [a,b,c,d,e,f]=cuts
  const pitch=[.036,.039,.061],iron=[.112,.15,.17],cement=[.224,.254,.267],
        shale=[.132,.179,.223],siltLine=[.645,.483,.267],amber=[1,.461,.109],
        red=[.97,.071,.24],ice=[.154,.822,.931]
  world.banks=[]
  // A battered retaining slab, sloped out to a wide, dark waterline.
  // End faces follow the actual terrain, including the low farm hollow.
  function slab(x,z,X,Z,low,phase){
    const across=z===Z,depth=silt?.64:.44,H=low?1.04:silt?2.14:2.4
    const w=across?X-x:depth,d=across?depth:Z-z
    solid((x+X)/2,(z+Z)/2,w,d,H,'retaining-wall')
    art((x+X)/2,(z+Z)/2,Math.max(w,d)*.5+.58,({quad,terrain,tint})=>{
      const {height}=terrain
      const at=(u,h,v)=>{
        const a=x+u*(X-x)+(across?0:-v),b=z+u*(Z-z)+(across?v:0)
        return [a,height(a,b)+h,b]
      }
      const colour=phase%3===1?cement:shale
      const t=depth*.5
      for(const side of [-1,1]){
        const n=across?[0,0,side]:[-side,0,0]
        const course=(base,top,v,V,col,start=0,end=1)=>
          quad(at(start,base,side*v),at(end,base,side*v),at(end,top,side*V),at(start,top,side*V),col,n,13)
        course(-.38,.33,t,t,iron)
        course(.33,H-.14,t,.162,colour)
        course(H-.14,H,.194,.194,pitch)
        course(.33,.372,t+.005,t+.005,silt?siltLine:iron)
        course(H-.238,H-.192,.203,.196,silt?siltLine:pitch,.04,.96)
        const u=side<0?0:1
        quad(at(u,-.38,-t),at(u,-.38,t),at(u,H,.182),at(u,H,-.182),
             pitch,across?[side,0,0]:[0,0,side],13)
      }
      quad(at(0,H,-.194),at(1,H,-.194),at(1,H,.194),at(0,H,.194),tint(colour,1.3),[0,1,0],13)
    })
  }
  // The same fence mesh, supports and solid span fit between two authored
  // corners. Dense concrete and eroded sections use cheaper slab geometry.
  function run(x,z,X,Z,pattern){
    const across=z===Z,n=pattern.length
    const dx=(X-x)/n,dz=(Z-z)/n,length=dx+dz
    if((!across&&x!==X)||length<=0||length>=3)throw Error('Invalid district wall span '+[x,z,X,Z,pattern])
    for(let i=0;i<n;i++){
      const u=x+i*dx,v=z+i*dz,ch=pattern[i]
      if(ch==='#'||ch==='-')slab(u,v,u+dx,v+dz,ch==='-',i)
      else fence(u+dx*.5,v+dz*.5,across?S:W,ch,length)
    }
  }
  const row=(z,x,X,pattern)=>run(x,z,X,z,pattern)
  const wing=(x,z,Z,pattern)=>run(x,z,x,Z,pattern)
  if(!silt){
    // Customs fence climbs over the western hill. The two apartment
    // blocks and the Spindle itself are parts of the boundary.
    row(a.z,-86.9,a.left,'sstmr')
    row(a.z,a.right,-68.5,'s')
    row(b.z,-57.5,b.left,'b#sm')
    row(b.z,b.right,-27,'mss#c##')
    wing(-50.4,-10,-7.68,'l')
    wing(-33.7,-14.95,-10,'sr')
    // Freight lanes between the original tank farm and the truck yard.
    row(c.z,-19,c.left,'#')
    row(c.z,c.right,-13.2,'#')
    row(d.z,13.2,14.29,'#')
    row(d.z,17.71,d.left,'c')
    row(d.z,d.right,23.5,'#')
    row(e.z,30.5,e.left,'ss#m')
    row(e.z,e.right,59.5,'mcc#sr')
    wing(35.6,-6,-1.56,'rl')
    wing(47,-8.47,-6,'l')
    // The breach at East Ferry is offset from the line of the causeway.
    wing(59.5,-6,-3,'##')
    row(f.z,59.5,f.left,'##s')
    row(f.z,f.right,86.9,'rrt#sst')
    wing(74.07,-3,1.85,'sl')
  }else{
    // West bank: the wooded ridge falls into the ditch below the lodge.
    // Short side walls protect the lower path without blocking its fork.
    row(a.z,-86.9,a.left,'##tt#r#')
    row(a.z,a.right,-58.5,'t##')
    wing(-58.5,12,14,'#')
    row(b.z,-58.5,b.left,'#t')
    row(b.z,b.right,-43,'t##r')
    wing(-43,12,13,'#')
    row(c.z,-43,c.left,'#bt')
    row(c.z,c.right,-19,'t#-##')
    wing(-19,12,13,'#')
    row(d.z,-19,d.left,'#r##c##')
    wing(-50,12,14.72,'r')
    wing(-29,10.77,13,'l')
    // Dogleg behind the pump station to the old aqueduct. Its surviving
    // piers and ruin spans already have meshes and collision.
    row(d.z,d.right,8,'c#')
    wing(8,12,17,'##')
    row(17,8,11,'-r')
    wing(11,17,22,'##')
    row(22,11,19,'#r#')
    wing(19,22,27.5,'c#')
    row(e.z,27.5,32.5,'#r')
    row(e.z,39.5,e.left,'#')
    row(e.z,e.right,46,'#')
    row(e.z,52,55.5,'##')
    row(e.z,56.5,61.5,'-#')
    row(e.z,62.5,66.5,'#r')
    row(f.z,69.5,f.left,'t')
    row(f.z,f.right,86.9,'#rt##')
    wing(78.5,28,33.5,'tl')
    for(const [x,X,z] of [[-86,a.left,14],[a.right,b.left,13],[b.right,c.left,12.5],[c.right,d.left,12.5]])
      world.banks.push({x,X,z})
  }
  // Every opening reads from either bank. Markers are keyed to the passage
  // order, with tall inspection beams only over the old paved lanes.
  function marker({x,z,w,left,right},index){
    const vehicle=silt?index===3:index===2||index===3||index===4
    const high=vehicle?3.83:2.66,paint=silt?siltLine:shale
    const lampColour=silt?amber:index===2||index===3?red:ice
    for(const u of [left,right])solid(u,z,.436,.682,high,'channel-post')
    if(vehicle)solid(x,z,w,.46,.42,'inspection-beam',3.36)
    art(x,z,w*.5+1.45,({terrain,box,quad})=>{
      const {height}=terrain,base=height(x,z)
      // A numbered, two-sided enamel plate identifies the same gap in
      // rain, low light and from the far side of an extraction route.
      function plate(cx,y,depth){
        box(cx,y,z,.94,.69,depth,pitch)
        box(cx,y+.66,z,1.02,.072,depth+.075,iron)
        for(const sign of [-1,1]){
          const at=z+sign*(depth*.5+.013)
          box(cx,y+.052,at,.877,.558,.032,paint)
          box(cx,y+.084,at+.022*sign,.811,.498,.02,pitch)
          const segment=[[0,2,.18,.038],[.09,1.5,.036,.169],[.09,.5,.036,.169],
            [0,0,.18,.038],[-.09,.5,.036,.169],[-.09,1.5,.036,.169],[0,1,.18,.038]]
          for(const [digit,offset] of [[0,-.151],[index+1,.151]]){
            for(const j of ['012345','12','01643','01236','5612','05623','056234'][digit]){
              const [dx,dy,a,b]=segment[j]
              const u=cx+sign*(offset+dx),v=y+.163+dy*.169,h=at+sign*.047
              quad([u-a/2,v-b/2,h],[u+a/2,v-b/2,h],[u+a/2,v+b/2,h],[u-a/2,v+b/2,h],
                   lampColour,[0,0,sign],1)
            }
          }
        }
      }
      for(const [i,u] of [left,right].entries()){
        const land=height(u,z),top=vehicle?base+high:land+high
        box(u,land-.21,z,.436,.704,.682,iron)
        box(u,land+.47,z,.343,top-land-.47,.495,paint)
        box(u,top-.107,z,.418,.156,.625,pitch)
        box(u,top-.332,z,.377,.122,.561,lampColour,1)
        for(let j=0;j<3;j++)
          box(u,land+.67+.246*j,z,.359,.119,.519,j===1?pitch:siltLine)
        if(!vehicle&&i===index%2)plate(u,top-1.168,.586)
      }
      if(vehicle){
        box(x,base+3.36,z,w+.36,.42,.46,iron)
        box(x,base+3.362,z,w-.3,.104,.489,pitch)
        box(x,base+3.328,z,w*.62,.044,.152,lampColour,1)
        plate(x,base+3.287,.58)
        // Worn stop bars and porcelain studs on both sides of the sill.
        for(let normal of [-1,1])for(let j=-3;j<=3;j++){
          const a=x+.474*j, b=z+normal*1.213
          const p=(dx,dz)=>[a+dx,height(a+dx,b+dz)+.026,b+dz]
          quad(p(-.119,-.149),p(-.202,.149),p(.099,.149),p(.182,-.149),siltLine,[0,1,0])
        }
      }
    })
  }
  cuts.forEach(marker)
  for(let i=first;i<world.walls.length;i++)world.walls[i].boundary=true
  return cuts
}

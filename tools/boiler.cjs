// Boiler hall salvage. Floor pivots in metres, with the service face at +Z.
'use strict'
const limits={boiler:1800,'steam-pipes':1400,manifold:1400,reservoir:1300,'cellar-doors':1000,hatch:700}
function build(name,kit){
  const {tri,quad,bridge,extrude,block,cylinder,pad,disc,stroke,tube,meter,
    right,orient,offset,up,tau}=kit
  const sides=[-1,1],{sin,cos}=Math
  const deck=(x,y,z,w,d,h,c,k=.04)=>block(x,y,z,w,d,h,c,k,up)
  function wheel(x,y,z,r,paint){
    const ring=(a,d)=>Array.from({length:10},(_,i)=>[x+a*r*cos(i*tau/10),y+a*r*sin(i*tau/10),z+d])
    const a=ring(1,0),b=ring(1,.045),c=ring(.746,.045),d=ring(.746,0)
    bridge(a,b,'wine');bridge(b,c,paint);bridge(c,d,'ink');bridge(d,a,'wine')
    for(let j=0;j<3;j++){
      const t=j*tau/3
      stroke([x,y,z+.024],[x+.82*r*cos(t),y+.82*r*sin(t),z+.024],.19*r,paint)
    }
    cylinder(x,y,z-.011,.269*r,.145,'rubber',6,orient,'brass')
  }
  function hazard(x,y,z,w,h,f=orient){
    pad(x,y,z,w,h,'ink',.016,f)
    const p=offset(x,y,z,f)
    for(let i=-2;i<=2;i++){
      const u=w*(i*.177-.059)
      quad(p(u,-h*.363,.011),p(u+w*.094,-h*.363,.011),
           p(u+w*.163,h*.363,.011),p(u+w*.069,h*.363,.011),i===-1?'berry':'bone')
    }
  }
  if(name==='boiler'){
    // Heavy cast drum, offset smoke stack, soot-darkened inspection port.
    deck(0,.088,0,2.28,1.71,.176,'rubber',.093)
    block(-.16,.433,-.074,1.598,.621,1.341,'slate',.132)
    cylinder(-.16,1.264,-.098,.927,1.335,'tide',18,orient,'slate')
    for(const z of [-.682,.48]){
      cylinder(-.16,1.264,z,.956,.123,'ink',18)
      cylinder(-.16,1.264,z,.971,.061,'brass',18)
    }
    cylinder(-.16,1.264,.561,.855,.113,'rubber',18,orient,'blue',.797)
    for(let j=0;j<14;j++){
      const a=tau*j/14,x=-.16+.729*cos(a),y=1.264+.729*sin(a)
      disc(x,y,.635,.042,'ink',6)
      if(j%4!==0)disc(x,y,.647,.026,'brass',6)
      if(j===5||j===8||j===12)tri([x-.036,y,.63],[x+.013,y-.225,.63],[x+.025,y,.63],'brass')
    }
    cylinder(-.16,1.212,.652,.523,.109,'rubber',16,orient,'brass')
    cylinder(-.16,1.212,.712,.443,.058,'slate',16,orient,'ink')
    disc(-.16,1.212,.752,.291,'wine',14)
    for(let j=-2;j<=2;j++)pad(-.16,1.212+j*.101,.765,.715,.061,'rubber')
    for(const s of sides)block(-.16+s*.523,1.218,.662,.157,.302,.154,'ink',.029)
    cylinder(-.16,1.849,.651,.128,.082,'rubber',12)
    meter(-.16,1.849,.691,.144)
    block(-.16,.426,.599,1.173,.174,.076,'slate',.023)
    hazard(-.16,.425,.649,.696,.136)
    for(const s of sides)pad(-.16+s*.472,.427,.649,.172,.051,'berry')
    cylinder(-.473,2.473,-.17,.292,.899,'rubber',12,up)
    for(const y of [2.208,2.81])cylinder(-.473,y,-.17,.335,.097,'brass',12,up)
    cylinder(-.473,2.916,-.17,.342,.108,'slate',12,up,'ink')
    tube([[.212,2.014,-.203],[.212,2.298,-.203],[.313,2.414,-.203],
          [.813,2.414,-.203],[.953,2.271,-.203],[.953,.202,-.203]],[0,0,1],.128,9,'brass')
    for(const y of [.322,1.916,2.139])cylinder(.953,y,-.203,.164,.069,'rubber',10,up)
    block(.889,1.419,.131,.433,.923,.679,'tide',.071)
    pad(.889,1.428,.484,.369,.784,'ink',.046)
    meter(.889,1.644,.51,.137)
    for(let j=0;j<3;j++)pad(.889,1.162+j*.085,.509,.264,.038,j===2?'berry':'blue')
    tube([[.942,.68,-.203],[.942,.68,.278],[.845,.68,.407],[.429,.68,.407]],[0,1,0],.079,8,'slate')
    cylinder(.922,.68,.452,.093,.254,'brass',8)
    wheel(.922,.68,.608,.179,'berry')
    return
  }
  if(name==='steam-pipes'){
    // Pipes and collars run between two wall saddles.
    for(const y of [.502,2.224]){
      block(0,y,-.196,2.3,.143,.098,'rubber',.039)
      for(const s of sides)disc(s*1.07,y,-.134,.038,'brass',6)
    }
    const runs=[[-.838,.17,'blue'],[-.426,.099,'brass'],[.023,.177,'tide'],[.451,.106,'brass'],[.791,.139,'slate']]
    for(let i=0;i<runs.length;i++){
      const [x,r,c]=runs[i],z=-.154+r*.719
      const bend=i===2?-.106:i===4?.105:0
      if(bend)tube([[x,0,z],[x,.826,z],[x+bend,1.154,z],[x+bend,2.91,z]],
                   [0,0,1],r,10,c)
      else cylinder(x,1.455,z,r,2.91,c,10,up,'ink')
      for(const y of [.502,1.621+i*.067,2.224]){
        const u=y>1?x+bend:x
        cylinder(u,y,z,r+.029,.11,y===2.224||y===.502?'rubber':'wine',10,up)
      }
    }
    block(-.511,1.267,.093,.548,.294,.08,'rubber',.041)
    meter(-.651,1.267,.149,.115)
    hazard(-.394,1.267,.146,.218,.117)
    cylinder(.834,1.318,.108,.079,.151,'brass',9)
    wheel(.834,1.318,.184,.169,'berry')
    return
  }
  if(name==='manifold'){
    for(const s of sides){
      deck(.596*s,.046,0,.337,.65,.092,'rubber',.044)
      block(.596*s,.23,-.071,.178,.338,.288,'blue',.036)
    }
    cylinder(0,.428,-.057,.157,1.581,'tide',12,right)
    for(const s of sides)cylinder(s*.786,.428,-.057,.201,.108,'slate',12,right,'brass')
    for(let j=-1;j<=1;j++){
      const x=j*.474
      cylinder(x,.751,-.057,.093,.664,'brass',9,up)
      for(const y of [.606,.978])cylinder(x,y,-.057,.135,.081,'rubber',10,up)
      block(x,.807,.046,.254,.261,.291,'tide',.04)
      wheel(x,.802,.234,.164,j===0?'bone':'berry')
      if(j!==1){
        cylinder(x,1.094,-.035,.052,.156,'slate',8,up)
        meter(x,1.198,.003,.132)
      }
      else cylinder(x,1.107,-.057,.129,.136,'slate',10,up,'ink')
    }
    hazard(0,.427,.118,.621,.125)
    return
  }
  if(name==='reservoir'){
    // Faceted enamel capsule, corroded bands and long rust streaks.
    const profile=[[.161,.31],[.221,.531],[.384,.716],[.543,.783],
                   [1.694,.783],[1.899,.717],[2.038,.515],[2.133,.239]]
    const hoop=(h,r)=>Array.from({length:16},(_,i)=>[r*cos(tau*i/16),h,-r*sin(tau*i/16)])
    for(let j=1;j<profile.length;j++)
      bridge(hoop(...profile[j-1]),hoop(...profile[j]),j===1?'rubber':j===5?'blue':'tide')
    cylinder(0,.132,0,.532,.264,'rubber',16,up)
    cylinder(0,2.139,0,.281,.222,'slate',12,up,'brass')
    for(const y of [.557,1.649]){
      cylinder(0,y,0,.825,.106,'rubber',16,up)
      cylinder(0,y,0,.842,.056,'brass',16,up)
    }
    cylinder(0,1.359,0,.799,.148,'wine',16,up)
    for(let j=0;j<16;j++){
      if(j%4===3)continue
      const a=tau*(j+.5)/16,p=offset(.777*cos(a),1.605,-.777*sin(a),(u,v,d)=>[u*-sin(a)+d*cos(a),v,-u*cos(a)-d*sin(a)])
      tri(p(-.085,0,.011),p(.024,-.179-.158*(j%3),.011),p(.046,0,.011),'brass')
    }
    block(0,1.041,.734,.559,.347,.141,'slate',.046)
    pad(0,1.041,.818,.487,.28,'ink',.042)
    meter(-.092,1.042,.826,.115)
    for(let j=-1;j<=1;j++)pad(.135,1.041+.067*j,.83,.128,.035,j>0?'berry':'blue')
    return
  }
  if(name==='cellar-doors'||name==='hatch'){
    const twin=name==='cellar-doors'
    const ratio=twin?.71:0,c=1/Math.hypot(1,ratio),s=ratio*c
    // Local +v points up the slope toward -Z. All fittings and paint
    // share the same surface basis so the thin markings follow the door.
    const f=(u,v,d)=>[u,v*s+d*c,-v*c+d*s]
    const surface=offset(0,twin?.769:.024,0,f)
    const plate=(x,v,d,w,h,t,k,r=.019)=>block(...surface(x,v,d),w,h,t,k,r,f)
    const mark=(x,v,d,w,h,k)=>pad(...surface(x,v,d),w,h,k,0,f)
    if(twin){
      const side=x=>[[x,0,.9],[x,0,-.9],[x,1.408,-.9],[x,.13,.9]]
      extrude(side(-1.228),side(1.228),'slate','blue','blue')
      for(const t of sides){
        const out=(u,v,d)=>[d*t,v,-u*t]
        for(let j=0;j<3;j++)pad(t*1.24,.211+j*.279,-.617,.316,.059,'rubber',0,out)
      }
      plate(0,0,.019,2.363,2.056,.058,'ink',.037)
    }else deck(0,.012,0,1.47,1.8,.024,'rubber',.097)
    const w=twin?1.123:1.328,h=twin?1.947:1.645
    for(const t of twin?sides:[1]){
      const x=twin?.581*t:0,outer=x+t*(w/2-.058),inner=x-t*(w/2-.117)
      plate(x,0,twin?.062:.012,w,h,twin?.049:.039,t===1?'tide':'blue',.045)
      const d=twin?.087:.032
      mark(x,0,d+.011,w-.128,h-.196,'slate')
      for(let j=-1;j<=1;j++)plate(x+j*w*.216,0,d+.036,.093,h-.314,.059,'blue')
      for(const b of sides){
        plate(x,b*(h*.5-.148),d+.033,w-.074,.112,.071,'rubber')
        plate(outer,b*.542,d+.052,.141,.257,.067,'brass')
        for(const k of sides)disc(...surface(x+k*w*.362,b*(h*.5-.148),d+.082),.031,'brass',6,f)
      }
      hazard(...surface(x,.378,d+.082),w*.68,.116,f)
      plate(inner,-.124,d+.043,.133,.387,.063,'ink')
      const handle=twin?.116:.086
      tube([surface(inner,-.249,d+.053),surface(inner,-.224,d+handle),
            surface(inner,-.031,d+handle),surface(inner,.002,d+.053)],[1,0,0],.021,6,'brass')
      for(let i=0;i<3;i++){
        const a=x+t*(.057+.179*i),v=-.446+.109*i
        tri(surface(a-.094,v-.065,d+.072),surface(a+.102,v+.022,d+.072),
            surface(a+.01,v+.014,d+.072),'brass')
      }
    }
    return
  }
  throw Error('Unknown boiler room object '+name)
}
module.exports={limits,build}

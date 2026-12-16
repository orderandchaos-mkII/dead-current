// Abandoned district traffic. Metres, +Y up, road contact at Y=0, +Z nose.
// Keep rust and broken glass in a few large shapes that survive the fog.
'use strict'
const limits={saloon:1500,motorbike:1500,tractor:1900,truck:2200,van:1800,'garbage-truck':2700}

function build(name,kit) {
  const {tri,quad,bridge,fill,block,cylinder,disc,pad,stroke,tube,up,right,orient,polygon,offset,tau}=kit
  const {cos,sin}=Math
  const sides=[-1,1]
  const end=s=>(u,v,d)=>[s*u,v,s*d]
  const side=s=>(u,v,d)=>[s*d,v,-s*u]
  const flat=(x,y,z,w,l,h,c,k=.085)=>block(x,y,z,w,l,h,c,k,up)
  function line(a,b,r,c,n=5) {
    const dy=Math.abs(b[1]-a[1]),dx=Math.abs(b[0]-a[0])
    tube([a,b],dy>dx?[1,0,0]:[0,1,0],r,n,c)
  }
  // Rounded section bodywork with one local colour per sloping panel.
  function loft(levels,colours,cap,sole='ink',x=0) {
    let prev
    levels.forEach(([y,z,w,d,k],i)=>{
      const ring=polygon(w,d,k).map(([u,v])=>[x+u,y,z-v])
      if(!prev)fill(ring,sole,true)
      else bridge(prev,ring,colours[i-1])
      prev=ring
    })
    fill(prev,cap)
  }
  function wheel(x,z,r,w,s,hub='brass',n=12,lugs=false) {
    const f=side(s)
    const loop=(d,rad)=>Array.from({length:n},(_,i)=>{
      const a=i*tau/n
      return [s*(x+d*w),r+sin(a)*r*rad,z-s*cos(a)*r*rad]
    })
    const inner=loop(-.5,.875),a=loop(-.35,1),b=loop(.344,1),outer=loop(.5,.875),rim=loop(.51,.59)
    fill(inner,'ink',true)
    bridge(inner,a,'rubber')
    bridge(a,b,i=>i%3===0?'rubber':'ink')
    bridge(b,outer,'rubber')
    bridge(outer,rim,'ink')
    fill(rim,hub)
    const dx=x+.51*w
    disc(s*(dx+.012),r,z,.409*r,'rubber',8,f)
    disc(s*(dx+.026),r,z,.208*r,hub,8,f)
    if(lugs)for(let i=0;i<n;i++){
      const a=i*tau/n
      const p=(v,d)=>[s*(x+w*d),r+r*.948*sin(a+v),z-s*r*.948*cos(a+v)]
      quad(p(-.038,-.36),p(.08,-.36),p(.24,.355),p(.122,.355),'slate')
    }
  }
  // Angular window corners and ragged splits in the glass stay readable
  // without translucent passes. Rear windows are darker than the windscreen.
  function cabin(w,z0,z1,y,h,rear,front,paint,split=false) {
    const a=w*.5,b=a-.105,R=z0+rear,F=z1-front,Y=y+h
    const loop=(r,f,t,u)=>[[-u,t,f],[u,t,f],[u,t,r],[-u,t,r]]
    const base=loop(z0,z1,y,a),top=loop(R,F,Y,b)
    bridge(base,top,paint)
    const at=(u,v)=>[u*(a-v*.105),y+v*h,z1-front*v+.014]
    quad(at(-.925,.064),at(.925,.064),at(.925,.932),at(-.925,.932),'rubber')
    function crack(points,width,c){
      const p=([u,v])=>{let [x,t,z]=at(u,v);return [x,t,z+.018]}
      for(let i=1;i<points.length;i++){
        const prev=points[i-1],next=points[i]
        quad(p([prev[0]-width,prev[1]]),p([prev[0]+width,prev[1]]),
          p([next[0]+width,next[1]]),p([next[0]-width,next[1]]),c)
      }
    }
    crack([[-.83,.074],[-.544,.229],[-.603,.37],[-.29,.694]],.015,'blue')
    crack([[-.544,.23],[-.263,.354]],.017,'blue')
    if(split)crack([[0,.068],[0,.931]],.023,'ink')
    for(const s of sides){
      // Local window coordinates follow the taper on all four pillars.
      const at=(u,v)=>[s*(a-.105*v+.014),y+v*h,z0+rear*v+u*(z1-z0-(rear+front)*v)]
      const pane=(l,r,c)=>{
        let corners=[at(l,.073),at(r,.073),at(r,.906),at(l,.906)]
        fill(corners,c,s>0)
      }
      pane(.044,.468,'ink');pane(.512,.949,'glass')
      // Glancing colour on one corner of each window.
      const chip=(u,v)=>{const p=at(u,v);p[0]+=.015*s;return p}
      fill([chip(.585,.855),chip(.743,.855),chip(.919,.557),chip(.919,.39)],'slate',s<0)
    }
    flat(0,Y+.022,(F+R)*.5,b*2+.125,F-R+.165,.104,paint,.064)
  }
  function sideMark(s,x,z,y,w,h,c,k=0){pad(x*s,y,z,w,h,c,k,side(s))}
  function scars(s,x,z,y,scale=1){
    const p=(u,v)=>[s*x,y+scale*v,z-scale*s*u]
    fill([p(-.04,.044),p(-.257,.087),p(-.178,-.058),p(.097,-.132),p(.32,-.025),p(.03,.115)],'brass')
    tri(p(.178,.12),p(.307,.091),p(.38,.141),'brass')
    stroke([-.195,-.021,.012],[.071,.019,.012],.04,'wine',offset(x*s,y,z,side(s)))
  }
  function slashes(z,y,w,quantity,s) {
    const f=offset(0,y,z,end(s)),cell=w/quantity
    for(let i=0;i<quantity;i++){
      const u=(i+.5)*cell-w/2
      quad(f(u-.425*cell,-.071,0),f(u+.1*cell,-.071,0),f(u+.425*cell,.071,0),f(u-.1*cell,.071,0),
           i%3?'bone':'berry')
    }
  }
  function nose(z,y,w,heavy=false){
    const a=w*.5
    block(0,y,z,w,.303,.096,'ink',.052)
    for(let i=-1;i<=1;i++)pad(0,y+i*.071,z+.061,w*.416,.032,'slate')
    for(const s of sides){
      const x=s*a*.702
      pad(x,y,z+.067,a*.486,.177,s>0?'bone':'slate',.027)
      if(s<0){
        stroke([x-.073,y+.074,z+.081],[x+.104,y-.078,z+.081],.04,'ink')
        stroke([x+.092,y+.08,z+.084],[x-.088,y-.083,z+.084],.031,'ink')
      }
      pad(s*a*.928,y-.013,z+.081,.064,.149,s>0?'berry':'brass')
    }
    block(0,y-.272,z+.019,w+.071,.18,.174,'rubber',.041)
    if(heavy)slashes(z+.12,y-.275,w-.241,9,1)
    else pad(0,y-.276,z+.117,.426,.106,'brass')
  }
  function tail(z,y,w) {
    block(0,y,z,w,.244,.129,'ink',.039)
    for(const s of sides){
      pad(s*w*.361,y,z-.078,.327,.141,'wine',.031,end(-1))
      pad(s*w*.39,y,z-.089,.158,.079,s===1?'berry':'brass',0,end(-1))
    }
    pad(0,y,z-.087,.398,.142,'brass',.018,end(-1))
  }

  if(name==='saloon'){
    loft([[.31,-.023,1.668,4.395,.13],[.518,-.047,1.796,4.546,.157],
          [.794,-.05,1.789,4.491,.148],[.907,-.15,1.663,4.13,.129]],
      ['slate','bone','bone'],'bone')
    cabin(1.651,-1.553,1.143,.875,.501,.613,.572,'bone')
    // A dark framed rear window and broken, tilted mirror.
    const rear=(x,t)=>[x,.875+.501*t,-1.57+.613*t]
    quad(rear(.735,.103),rear(-.735,.103),rear(-.663,.935),rear(.663,.935),'rubber')
    nose(2.18,.645,1.66);tail(-2.248,.666,1.696)
    for(const s of sides){
      for(const z of [-1.403,1.396])wheel(.819,z,.337,.237,s,'brass')
      sideMark(s,.909,-.025,.662,4.11,.075,'rubber')
      sideMark(s,.923,-.294,.673,1.64,.045,'wine')
      sideMark(s,.925,-.176,.657,.026,.384,'slate')
      for(const z of [-.823,.022])sideMark(s,.926,z,.758,.193,.04,'ink')
      block(s*.905,.944,.856,.183,.107,.096,s===1?'bone':'rubber',.027)
      scars(s,.929,-1.793,.661,.517)
    }
    pad(-.502,.921,1.524,.135,.971,'wine',0,up)
    pad(-.507,1.464,-.16,.133,1.523,'wine',0,up)
    return
  }

  if(name==='motorbike'){
    // Open wheels, broad spokes and a stubby light over twin fork tubes.
    for(const s of sides){
      const r=.326,z=.741*s
      const hoop=(x,R)=>Array.from({length:12},(_,i)=>[x,r+R*sin(tau*i/12),z-R*cos(tau*i/12)])
      const outer1=hoop(-.061,r),outer2=hoop(.061,r)
      const inner1=hoop(-.081,r*.69),inner2=hoop(.081,r*.69)
      bridge(outer1,outer2,'rubber');bridge(outer2,inner2,'ink')
      bridge(inner2,inner1,'slate');bridge(inner1,outer1,'ink')
      for(let k=0;k<3;k++){
        const a=tau*k/6
        line([0,r+.226*cos(a),z+.226*sin(a)],[0,r-.226*cos(a),z-.226*sin(a)],.027,'blue',4)
      }
      cylinder(0,r,z,.103,.23,'slate',8,right)
      for(const j of sides)disc(.127*j,r,z,.061,'brass',7,side(j))
    }
    for(const s of sides){
      const x=.145*s
      line([x,.326,.741],[x,1.041,.454],.043,'brass',6)
      line([x,.322,-.741],[x,.316,.189],.05,'rubber')
      line([x,.33,-.746],[x,.703,-.486],.044,'blue')
      line([x,.326,.205],[x,.898,.501],.046,'slate')
      line([x,.746,-.56],[x,.41,.013],.044,'slate')
      block(s*.199,.487,-.033,.17,.291,.282,'slate',.055,side(s))
      for(let j=0;j<3;j++)sideMark(s,.355,-.031,.421+j*.06,.148,.027,'ink')
      cylinder(s*.236,.359,-.55,.091,.785,'brass',8)
      disc(s*.236,.359,-.957,.063,'ink',8,end(-1))
      line([0,1.015,.461],[s*.263,1.153,.491],.032,'blue')
      line([s*.267,1.155,.491],[s*.399,1.161,.441],.044,'ink')
    }
    block(0,.54,-.051,.412,.418,.532,'ink',.078)
    flat(0,.682,-.444,.467,.913,.181,'wine')
    flat(0,.803,-.444,.441,.906,.112,'rubber')
    loft([[.617,.183,.326,.403,.051],[.835,.208,.534,.538,.081],[.982,.173,.381,.427,.098]],
      ['wine','berry'],'wine')
    cylinder(0,.998,.208,.063,.038,'brass',7,up)
    for(const s of sides)sideMark(s,.272,.182,.835,.235,.075,'bone')
    cylinder(0,.945,.613,.159,.202,'rubber',10)
    disc(0,.945,.723,.124,'bone',10)
    pad(0,.918,.74,.237,.039,'ink')
    block(0,.721,-.928,.23,.105,.094,'berry',.026)
    line([-.134,.43,-.011],[-.365,.023,-.23],.028,'ink')
    line([.262,1.131,.49],[.33,1.255,.461],.018,'slate')
    block(.338,1.255,.465,.132,.089,.05,'rubber',.022)
    return
  }

  if(name==='tractor'){
    flat(0,.487,.032,.881,2.695,.346,'ink')
    flat(0,.764,-.713,1.332,1.652,.181,'tide')
    cylinder(0,.75,-.77,.149,1.866,'slate',8,right)
    cylinder(0,.421,1.105,.103,1.712,'slate',8,right)
    loft([[.562,.891,.913,1.464,.081],[1.252,.861,1.045,1.508,.092],
          [1.441,.826,.816,1.396,.089]],['tide','blue'],'tide')
    block(0,1.005,1.627,.893,.682,.11,'ink',.101)
    for(let i=-3;i<=3;i++)pad(i*.09,1.013,1.695,.041,.492,'blue')
    block(0,.496,1.563,1.238,.28,.32,'rubber',.039)
    slashes(1.738,.524,.985,6,1)
    for(const s of sides){
      wheel(.771,-.755,.728,.473,s,'brass',16,true)
      wheel(.733,1.105,.435,.301,s,'brass',12,true)
      flat(s*.774,1.502,-.783,.504,1.642,.06,'tide')
      sideMark(s,.538,.891,1.189,1.282,.093,'berry')
      scars(s,.548,.735,1.022,.761)
      cylinder(.503*s,1.337,1.463,.12,.186,'rubber',8,orient,s>0?'bone':'brass')
      block(.473*s,1.55,-1.178,.09,1.562,.084,'slate')
      line([.455*s,1.382,.031],[s*.469,2.357,.151],.042,'blue')
    }
    flat(0,2.399,-.547,1.426,1.981,.15,'tide')
    block(0,2.365,.44,1.273,.092,.058,'wine')
    flat(0,1.112,-.649,.76,.636,.139,'rubber')
    block(0,1.38,-.894,.75,.622,.175,'ink',.117)
    line([0,.98,-.051],[0,1.508,-.368],.04,'rubber')
    cylinder(0,1.503,-.36,.219,.069,'slate',10,up)
    cylinder(.349,1.83,.362,.082,1.124,'ink',8,up)
    cylinder(.349,2.016,.362,.103,.346,'rubber',8,up)
    cylinder(.349,2.467,.362,.148,.084,'brass',8,up)
    block(0,.578,-1.526,.408,.19,.358,'rubber',.033)
    return
  }

  const refuse=name==='garbage-truck',van=name==='van'
  if(!refuse&&!van&&name!=='truck')throw Error('Unknown vehicle '+name)
  const L=refuse?3.9:van?2.44:3,W=refuse?2.288:van?1.874:2.114
  const a=W/2, paint=refuse?'tide':van?'bone':'blue',r=van?.372:.519
  const sill=van?1.153:1.478,top=van?2.12:2.615,back=van?.271:L-2.156
  const noseZ=L-.125
  // A short motor van, a dropside lorry and a rear-loading city compactor.
  const axles=refuse?[-2.304,-1.112,2.617]:van?[-1.531,1.562]:[-1.917,1.9]
  flat(0,van?.411:.619,0,W-.246,2*L-.3,van?.222:.358,'rubber')
  for(const s of sides){
    for(let z of axles)wheel(a-.013,z,r,van?.247:.314,s,van?'brass':'blue')
    sideMark(s,a+.024,(noseZ+back)*.5,sill-.195,noseZ-back-.26,.103,'berry')
    block(s*(a-.013),sill+.202,noseZ-.447,.232,.056,.062,'slate')
    block(s*(a+(van?.052:.092)),sill+.277,noseZ-.447,van?.134:.178,.292,.135,'rubber',.042)
    sideMark(s,a+.015,back+.318,sill-.113,.224,.053,'ink')
  }
  flat(0,(sill+.47)/2,(noseZ+back)*.5,W,noseZ-back,sill-.47,paint)
  cabin(W-.053,back,noseZ-.072,sill-.036,top-sill,.043,van?.391:.211,paint,!van)
  nose(noseZ,sill-.375,W-.118,!van)
  tail(.06-L,.65,W-.051)

  if(van) {
    const z0=-2.324, depth=back-z0+.13, z=(back+z0)*.5
    loft([[.464,z,W-.076,depth,.085],[1.154,z,W+.011,depth,.095],
          [2.112,z,W-.241,depth-.085,.078],[2.36,z,W-.381,depth-.27,.111]],
         ['bone','bone','brass'],'bone')
    for(const s of sides){
      sideMark(s,a+.021,z,1.029,depth-.157,.222,'wine')
      sideMark(s,a+.032,z,1.102,depth-.157,.055,'berry')
      sideMark(s,a+.024,z+.766,.908,.023,.877,'rubber')
      const f=side(s)
      const n=offset(s*(a-.049),1.63,z,f)
      const panel=(u,v)=>n(u,v,.039-.132*v)
      quad(panel(-.797,-.26),panel(.798,-.26),panel(.798,.26),panel(-.797,.26),'slate')
      scars(s,a+.02,z-.758,.796,.68)
      block(s*.411,1.453,-2.313,.817,1.455,.103,'brass',.085)
      pad(s*.411,1.746,-2.38,.668,.577,'rubber',.06,end(-1))
    }
    return
  }

  if(!refuse){
    // Uncovered cargo, two battered tea chests and a bent canopy hoop.
    flat(0,1.079,-1.027,2.255,3.726,.175,'brass')
    for(const s of sides){
      block(s*1.067,1.437,-1.014,3.739,.643,.127,'tide',.044,side(s))
      sideMark(s,1.145,-1.044,1.48,3.529,.123,'bone')
      for(const j of [-2.757,-1.711,-.142,.691]){
        block(s*1.134,1.421,j,.089,.792,.104,'slate',0,side(s))
      }
      block(s*.672,.839,-2.77,.219,.507,.095,'ink')
    }
    block(0,1.414,-2.84,2.153,.563,.127,'blue',.046)
    block(0,1.968,.723,2.162,1.863,.113,'slate')
    for(const z of [-2.595,-1.483]) {
      const d=z< -2?.272:.003
      tube([[-.973,1.67,z],[-.973,2.547-d,z],[-.789,2.728-d,z],
          [.81,2.728-d,z],[.973,2.539-d,z],[.973,1.62,z]],[0,0,1],.047,5,'rubber')
    }
    for(const s of sides){
      const zz=s>0?-.315:-1.096,h=s>0?1.209:.87
      flat(s*.461,1.163+.5*h,zz,.864,1.264,h,'brass')
      for(const i of sides)block(s*.461+i*.234,1.163+.5*h,zz,.075,h+.026,1.285,'rubber')
    }
    return
  }

  // Large sloping refuse hopper, a dark loading mouth and two lifting rams.
  loft([[1.037,-.882,2.284,4.629,.169],[2.796,-.946,2.359,4.844,.179],
    [3.235,-.797,2.081,4.431,.189]],['tide','blue'],'slate')
  block(0,1.862,-3.373,2.183,1.732,.479,'rubber',.198)
  block(0,1.916,-3.628,1.796,1.239,.106,'ink',.138)
  flat(0,1.093,-3.515,2.281,.764,.183,'tide')
  block(0,1.385,-3.833,2.286,.485,.128,'slate',.081)
  slashes(-3.916,1.397,1.988,10,-1)
  for(const s of sides){
    const f=side(s)
    block(s*1.087,1.945,-3.385,.493,1.982,.192,'brass',.115,f)
    line([s*1.176,1.225,-2.164],[s*1.176,2.794,-3.478],.082,'rubber',7)
    line([s*1.177,1.225,-2.164],[s*1.177,2.097,-2.899],.101,'brass',7)
    sideMark(s,1.216,-.901,1.806,4.307,.344,'bone')
    sideMark(s,1.227,-.901,1.888,4.268,.096,'berry')
    for(let j=0;j<3;j++){
      const z=.838-1.384*j
      block(s*1.165,1.96,z,.132,1.942,.113,'slate',.033,f)
    }
    for(let i=0;i<3;i++){
      const y=.432+i*.354
      block(s*1.166,y,1.558,.451,.119,.176,'ink',.022,f)
      sideMark(s,1.271,1.559,y,.344,.039,'berry')
    }
    cylinder(s*.716,2.844,2.734,.129,.241,'wine',8,up,'berry')
    block(s*.716,2.712,2.734,.32,.103,.298,'rubber')
  }
}
module.exports={limits,build}

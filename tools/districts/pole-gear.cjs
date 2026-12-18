// Hardware for the three porcelain positions on the standard line pole.
// Almost everything is above the lane. Lower cabinets are strapped to
// the pole or recessed against a solid return of the building.
'use strict'
const {C,tint}=require('./mesh.cjs')
const {wire}=require('./spans.cjs')
const {zinc,brine,slate,oxide}=require('./elevations.cjs')
const ochre=[.856,.489,.137],sides=[-1,1]
function patch(f,x,y,z,w,h,c,m=13){
  const a=x-w/2,b=x+w/2
  f.rect([a,y,z],[b,y,z],[b,y+h,z],[a,y+h,z],c,m,[0,0,1])
}
function porcelain(f,x,y,z){
  f.pipe([x,y-.254,z],[x,y+.037,z],.051,C.iron,13,5)
  for(const d of [-.214,-.119])
    f.pipe([x,y+d,z],[x,y+d+.077,z],.114,C.cream,13,6,.073)
}
function danger(f,x,y,z,w){
  const a=f.local(x,z,0,y),h=.838*w
  a.rect([-w/2,0,0],[w/2,0,0],[0,h,0],[0,h,0],ochre,13,[0,0,1])
  const p=(u,v)=>[w*u,h*v,.021]
  a.rect(p(-.144,.355),p(.051,.363),p(.082,.771),p(-.024,.703),C.ink,13,[0,0,1])
  a.rect(p(.136,.49),p(-.059,.069),p(-.038,.469),p(.136,.49),C.ink,13,[0,0,1])
}
function cabinet(f,caseColour,broken=false){
  f.box(0,0,.122,.547,.883,.237,caseColour,13,true)
  f.box(0,.856,.137,.616,.068,.316,slate,13)
  patch(f,0,.057,.261,.478,.742,C.tar)
  if(broken){
    for(const s of sides){
      f.box(s*.103,.25,.278,.084,.423,.092,oxide,13)
      f.pipe([s*.103,.276,.278],[s*.129,.031,.318],.022,C.ink,13,4)
    }
    const door=f.local(-.243,.261,.817)
    door.box(.234,-.044,0,.47,.683,.061,C.rust,13,true)
    danger(door,.249,.201,.047,.29)
    return f.pt(.129,.031,.318)
  }
  f.box(0,.074,.261,.429,.698,.053,tint(caseColour,1.17),13,true)
  patch(f,0,.553,.306,.271,.113,C.ink)
  patch(f,-.032,.597,.327,.153,.053,C.mint,1)
  for(let j=0;j<2;j++)patch(f,0,.116+j*.062,.309,.289,.028,C.tar)
  danger(f,0,.255,.309,.29)
}
// The siphon loop below the hood sheds rain outside the wall conduit.
function building(f,y,overhead){
  const top=y-.391
  cabinet(f.local(0,0,0,1.123),slate)
  f.pipe([0,.089,.117],[0,overhead?top+.438:2.073,.117],.057,C.tar,13,6)
  for(const v of [.322,2.261])f.box(0,v,.093,.196,.076,.216,zinc,13)
  if(!overhead)return
  f.box(0,top,.303,.158,.111,.612,brine,13)
  f.box(0,top-.314,.119,.197,.416,.176,brine,13)
  f.pipe([0,top+.039,.516],[0,y-.118,.516],.058,zinc,13,5)
  porcelain(f,0,y,.516)
  f.pipe([0,top+.372,.113],[0,top+.372,.239],.114,C.iron,13,6,.085,true)
  wire(f,[0,y,.516],[0,top+.347,.251],.429,.037,C.ink,5)
  return f.pt(0,y,.516)
}
function feederHouse(f,port){
  const [x,y,z]=port
  f.box(x,y-.127,z,.586,.296,.537,C.iron,13)
  f.pipe([x,y+.147,z],[x,y+.841,z],.134,brine,13,8,.114,true)
  porcelain(f,x,y+1.033,z)
  return f.pt(x,y+1.033,z)
}
// The transformers in the existing fenced substations already have
// three full-height bushings. Only small end-of-line transformers go
// on a pole, on the side opposite the asset's rectangular fuse.
function transformer(f){
  const a=f.local(0,-.684)
  for(const y of [4.29,5.026]){
    a.box(0,y,.411,.187,.133,.751,C.tar,13)
    a.pipe([0,y,0],[0,y+.099,0],.488,zinc,13,10,.488,true)
  }
  a.pipe([0,4.354,0],[0,5.076,0],.436,brine,13,10)
  for(let j=0;j<4;j++)a.pipe([0,4.432+j*.149,0],[0,4.481+j*.149,0],.462,slate,13,10)
  for(const s of sides)porcelain(a,s*.251,5.347,0)
  danger(a.local(0,0,Math.PI),0,4.552,.47,.359)
  f.pipe([0,5.088,-.232],[0,5.929,-.232],.064,C.iron,13,6)
  for(const s of sides)wire(a,[s*.251,5.347,0],[0,5.914,.452],.214,.033,C.ink,4)
}
// A three-core cable takes the phases from a row of cable heads down
// the back of the post. Both ends of a buried link have this transition.
function riser(f,heads,bank){
  f.box(0,5.911,-.297,.964,.104,.296,zinc,13)
  f.box(0,5.684,-.261,.709,.249,.283,C.iron,13)
  for(const [i,[x,y,z]] of heads.entries()){
    const u=(i-1)*.361
    porcelain(f,u,6.231,-.311)
    wire(f,[x,y,z],[u,6.231,-.311],.237,.035,i===1?oxide:C.ink,5)
  }
  f.pipe([0,-.143,-.239],[0,5.719,-.239],.085,C.iron,13,6)
  for(const y of [.234,1.836,3.267,5.332])f.box(0,y,-.193,.297,.074,.318,slate,13)
  if(bank)transformer(f)
}
// Keep the returning centre phase clear of the end grain on a turn.
function crown([x,y,z]){return [x,y+.238,z]}
function raisedCup(f,head){
  f.pipe(head,crown(head),.049,C.iron,13,5)
  porcelain(f,...crown(head))
}
// Bring the middle lead clear of the pole cap before it drops steeply
// to the transformer. A short stiff jumper connects both insulators.
function bankEnd(f){return f.pt(0,7.366,.664)}
function standOff(f,head){
  f.box(0,6.911,.418,.126,.139,.661,zinc,13)
  f.pipe([0,6.577,.116],[0,6.968,.635],.047,slate,13,4)
  f.pipe([0,6.954,.664],[0,7.197,.664],.056,slate,13,6)
  porcelain(f,0,7.366,.664)
  f.pipe(head,[0,7.366,.664],.033,C.tar,13,5)
  return bankEnd(f)
}
function stationArm(p,q){
  return p.f.local(0,0,Math.atan2(p.x-q.x,q.y-p.y)-p.f.theta)
}
function stationEnd(p,q){return stationArm(p,q).pt(0,6.454,.694)}
function stationTap(p,q,heads){
  // At a tee the outgoing phases travel in a single insulated bundle.
  // The lower strain bracket points directly at the other pole so the
  // three primary wires do not cross one another at crossarm height.
  const {f}=p,a=stationArm(p,q),turn=a.theta-f.theta
  a.box(0,5.942,.377,.173,.151,.88,zinc,13)
  a.box(0,6.069,.692,.448,.149,.287,brine,13)
  porcelain(a,0,6.454,.694)
  for(const [i,h] of heads.entries()){
    const x=(i-1)*.167,z=.684
    const u=Math.cos(turn)*x-Math.sin(turn)*z,v=Math.sin(turn)*x+Math.cos(turn)*z
    wire(f,h,[u,6.211,v],.119,.041,i===1?oxide:C.tar,4)
  }
  return stationEnd(p,q)
}
// Service ties are insulated bundles attached below the primary arm.
// The short jumper ends on the pole fuse, not in mid-air on a span.
function tap(f,head,hasRiser){
  const hook=[0,5.574,.524]
  f.box(0,5.174,.287,.191,.119,.623,slate,13)
  f.pipe([0,5.228,.524],hook,.059,C.iron,13,6)
  porcelain(f,...hook)
  wire(f,hook,[0,4.508,.363],.179,.037,C.ink,4)
  if(hasRiser)f.pipe([0,5.552,.517],[0,5.774,-.328],.043,C.tar,13,5)
  else{
    const bend=[.193,6.538,.367]
    f.pipe(head,bend,.036,C.tar,13,5)
    wire(f,bend,hook,.127,.036,C.tar,4)
  }
  return f.point(hook)
}
function serviceFoot(f,broken=false){
  const contact=cabinet(f.local(0,.119,0,.667),broken?C.rust:brine,broken)
  f.pipe([0,1.527,.234],[0,3.781,.234],.067,C.tar,13,6)
  if(!broken)f.pipe([0,-.157,.231],[0,.741,.231],.074,C.iron,13,6)
  f.box(0,.416,.186,.234,.132,.311,slate,13)
  f.box(0,2.219,.172,.192,.093,.263,zinc,13)
  return contact
}
// A caged amber service lamp strapped to the foot of the riser. The
// cabinet shades it from above. Keep the glass in front of the conduit.
function workLight(f){
  f.box(0,.163,.291,.359,.317,.148,C.tar,13)
  f.box(0,.194,.383,.271,.243,.058,C.gold,1)
  for(const s of sides)f.box(.085*s,.178,.426,.023,.277,.024,slate,13)
  for(const y of [.16,.443])f.box(0,y,.345,.391,.043,.233,brine,13)
  return f.pt(0,.316,.449)
}
function severed(f,heads,side){
  // Torn tails are deliberately short of the ground. Frayed copper,
  // a dangling ceramic piece and the sprung-open fuse door mark a fault.
  const tails=[]
  for(const [i,head] of heads.entries()){
    const dir=i-1,x=dir*1.33,last=[x,3.477+.464*i,side*(.471+.17*i)]
    const a=[dir*1.219,6.487,side*1.042],b=[dir*1.117,4.668,side*1.223]
    wire(f,head,a,.117,.041,C.ink,4)
    f.pipe(a,b,.041,C.ink,13,5)
    f.pipe(b,last,.043,C.tar,13,5)
    if(!i)porcelain(f,...last)
    for(const s of sides){
      const end=[x+s*.114,last[1]-.347,last[2]-.117*s]
      f.pipe(last,end,.021,ochre,13,4)
      if(s>0)tails.push(f.point(end))
    }
  }
  f.box(.126,2.584,.194,.357,.123,.116,oxide,13)
  f.pipe([-.117,2.799,.219],[.167,2.414,.217],.036,ochre,13,5)
  // Keep local light and sound at the visible copper, even on a slope.
  return {tails,cabinet:serviceFoot(f,true)}
}
module.exports={crown,raisedCup,standOff,bankEnd,building,feederHouse,riser,stationTap,stationEnd,tap,serviceFoot,workLight,severed}

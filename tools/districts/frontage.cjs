// Fronts follow the service path to each survey lot. Keep the building
// silhouettes useful across the water, and put doors on the street side.
'use strict'
const O=require('../../design/maps/structures.cjs')
const {C,tint}=require('./mesh.cjs')
const E=require('./elevations.cjs')
const PI=Math.PI
function frontage(ctx,h,i){
  const {b,mesh,hull,world,rows}=ctx
  const [x,y]=b.access.fronts[i][0],q=O.local(h,{x,y})
  const long=Math.abs(Math.abs(q.y)-h.h/2)<.03
  const side=long?(q.y>0?0:PI):(q.x>0?-PI/2:PI/2)
  const offset=(long?q.x:q.y)*(long?Math.sign(q.y):-Math.sign(q.x))
  const w=long?h.w:h.h,d=long?h.h:h.w
  const a=Math.max(1.63-w/2,Math.min(w/2-1.63,offset))
  const f=mesh.frame(h.x,h.y,h.angle*PI/180+side)
  const palette={room:C.iron,plant:C.smoke,house:C.plum,flats:C.chalk,farm:C.wood,store:C.smoke,civic:C.chalk,shed:C.iron}
  const paint={room:55,plant:56,house:57,flats:55,farm:57,store:54,civic:58,shed:56}
  const form=E.type(h,i)
  const tintIndex=(i*7+Math.floor(h.y*3))%4
  const light=[C.blue,C.rose,C.mint,C.gold][tintIndex]
  const finish={lodge:C.wood,cottage:C.chalk,terrace:C.clay,smokehouse:C.clay,relay:E.brine,arcade:E.brine,clinic:C.cream,net:E.brine,freezer:C.smoke}
  const col=tint(finish[form]||palette[h.kind],.74+(i%5)*.062)
  const stories={flats:3+i%4,civic:2+i%2,house:1+i%2}
  const floors=({hotel:3+i%2,terrace:2,lodge:1,garage:1,net:1,shop:1,booth:1})[form]||stories[h.kind]||1
  const industrial=['plant','relay','saw','barn','shed','farm','net','garage','smokehouse','freezer'].includes(form)
  const H=industrial?(form==='net'?4.2:5.1+(i%4)*.96):3.6*floors+.54
  const petrol=h.id==='K-066'
  const open=h.counter??(petrol||i%3===0||i%13===4)
  mesh.begin(0,'street blocks')
  const front=f.local(0,d/2)
  ctx.footprint(h,open?'foyer':'sealed',0)
  if(open)ctx.threshold(front,a,2.2)
  const left=a-1.1,right=a+1.1
  const mass=(x,z,w,d,ht,base=0)=>{
    f.box(x,base,z,w,ht,d,col,paint[h.kind])
    hull(f,x,z,w,d,ht,base)
  }
  if(!open){
    mass(0,0,w,d,H)
    front.box(a,.018,.04,2.12,2.84,.14,C.ink,13)
    front.box(a,.028,.13,1.91,2.63,.1,C.iron,3)
    front.box(a,1.39,.19,1.2,.32,.055,C.glass,0)
    front.box(a+.69,.97,.25,.119,.39,.12,C.gold,13)
  }else{
    // Walk-in shops and service foyers, with a counter and a second aisle.
    const depth=Math.min(d-.29,7.8)
    mass(0,-depth/2,w,d-depth,H)
    mass(-(w-.29)/2,(d-depth)/2,.29,depth,H)
    if(petrol)require('./forecourt.cjs').cashier(ctx,f,w,d,H,mass)
    else mass((w-.29)/2,(d-depth)/2,.29,depth,H)
    mass((left-w*.5)/2,d/2-.14,w*.5+left,.28,H)
    mass((right+w*.5)/2,d/2-.14,w*.5-right,.28,H)
    mass(a,d/2-.14,2.2,.28,H-2.88,2.88)
    f.box(0,-.07,(d-depth)/2,w,.10125,depth,C.iron,11)
    f.box(0,3.35,(d-depth)/2,w,.17,depth,C.tar,0)
    rows.cover.push([...world(f,0,0),w,d,Math.sin(f.theta),Math.cos(f.theta)])
    front.box(a,3.26,-depth*.5,1.94,.11,.17,light,1)
    ctx.lamp(front,a,-depth*.5,2.8,tintIndex)
    const u=(a>0?-1:1)*Math.min(w*.18,w*.5-2.02)
    const counter=front.local(u,-depth+.98)
    counter.box(0,.03,0,2.96,.766,.98,C.iron,3)
    counter.box(0,.797,0,3,.093625,1,C.wood,13)
    hull(counter,0,0,3,1,.890625)
    counter.prop(industrial?'toolbox':i%4===1?'television':'till',-.96,.890625,0)
    front.poster(u,1.35,-depth+.038,1.26,1.72,i%24)
    const selection=industrial?['Service','WeaponCase','Works','Tackle','Freight','Works','Utility']:
      ['Effects','Suitcase','Rations','Signal','Duffel','Cash','Medic']
    ctx.site(counter,[.74,1.09],[.74,.06,.890625],selection[i%selection.length],
      industrial?'Tool counter':'Front counter')
    if(w>=11){
      const u2=u<0?w/2-1.05:-w/2+1.05
      front.prop(industrial?'drum':i%2?'chair':'bin',u2,.03125,-depth+1.12)
      hull(front,u2,-depth+1.12,.72,.69,1)
    }
  }
  f.box(0,H,0,w+.58,.34,d+.58,C.tar,13)
  E.roof(ctx,h,i,f,w,d,H,form,col)
  const shops=['arcade','shop','booth','hotel'].includes(form)
  const panel=industrial||form==='booth'
  const stripe=['clinic','flats','hotel'].includes(form)
  const faceTint=i%2?E.brine:E.oxide
  const apartments=form==='flats'||form==='hotel'
  for(const [angle,W,D] of [[0,w,d],[PI,w,d],[PI/2,d,w],[-PI/2,d,w]]){
    const g=f.local(0,0,angle).local(0,D/2),street=angle===0
    if(petrol&&angle===-PI/2)continue
    if(!street)g.box(0,.02,.04,W,.52,.15,C.iron,3)
    const edge=industrial?.383:.237
    for(const s of [-1,1]){
      g.box(s*(W*.5-edge),.01,.052,edge,H,.164,C.tar,3)
      if(industrial)g.box(s*(W*.5-edge),.112,.115,edge*.59,H-.13,.126,E.slate,13)
    }
    if(!street||Math.abs(a)<W*.5-2.39){
      const u=(W*.5-.411)*(i%2?1:-1)
      g.pipe([u,.25,.272],[u,H-.41,.272],.095,C.iron,3,6)
      g.pipe([u,H-.51,.272],[u,H+.041,.147],.109,E.slate,3,5)
      g.pipe([u,.265,.261],[u,.076,.617],.096,C.iron,3,6)
      for(let m=.74;m<H-.4;m+=3.12)g.box(u,m,.195,.214,.079,.314,E.zinc,13)
    }
    if(stripe)for(let m=1;m<floors;m++)g.box(0,3.6*m,.033,W,.277,.336,C.iron,3)
    // Oversize freight moves through the long flank. The personnel
    // entrance has its own footpath around the short end of the block.
    const relay=h.id==='K-047'&&Math.cos(g.theta)>.99
    const loading=relay||(!street&&angle===PI&&['freezer','plant','saw'].includes(form)&&W>=10.8)
    if(loading){
      const u=relay?4.09:-W*.162,bay=relay?6.88:Math.min(5.41,W*.45)
      const lit=relay||form==='freezer'
      E.shutters(g,u,bay,H,relay?E.oxide:E.brine,lit)
      if(lit)ctx.lamp(g,u,1.136,3.74,1)
      for(const s of [-1,1]){
        const v=u+s*(bay*.5-.13)
        for(let k=0;k<6;k++)g.box(v,.22+k*.288,.36,.178,.135,.052,C.gold,13)
      }
      const point=relay?u-bay*.5-1.028:u+bay*.5+.88
      E.fitting(ctx,g,'knife-box',point,1.07,.248)
      const rim=relay?-W*.5+.684:W*.5-.712
      g.pipe([point,1.45,.376],[point,3.848,.376],.058,C.tar,3,5)
      g.pipe([point,3.848,.376],[rim,3.848,.376],.058,C.tar,3,5)
      if(relay){
        g.poster(-4.21,.895,.234,1.853,2.42,15)
        g.poster(-6.08,1.165,.234,1.249,1.62,6)
      }
    }
    if(form==='garage'&&angle===PI){
      const bays=Math.max(1,Math.floor((W-1.29)/4.8))
      for(let j=0;j<bays;j++){
        const u=(j+.5)*(W-1.29)/bays-(W-1.29)*.5
        E.shutters(g,u,Math.min(5.8,(W-1.29)/bays-.46),H,faceTint,i%3===0&&!j)
      }
      continue
    }
    const n=Math.max(1,Math.floor((W-.556)/(industrial?4.25:3.26)))
    const span=(W-1.22)/n
    for(let j=0;j<n;j++){
      const u=(j+.5-n/2)*span
      // Between support columns only. Do not put a second pane over a
      // steel shutter, blocked door or projecting upper window.
      if(industrial&&j)g.box(u-span/2,.047,.144,.206,H-.04,.259,E.slate,13)
      const ww=Math.min(industrial?3.85:shops?3.021:2.188,span-.584)
      for(let floor=0;floor<floors;floor++){
        if(street&&!floor&&Math.abs(u-a)<ww/2+1.36)continue
        const y=industrial?H-1.83:shops&&!floor?.863:1.154+floor*3.6
        const hh=industrial?.861:shops&&!floor?1.711:1.446
        if(industrial&&street&&Math.abs(u-a)<ww/2+1.81&&y<3.32)continue
        if(loading&&y<4.28)continue
        const service=(j+3*floor+i*13)%7===1
        if(!street&&angle===PI&&service&&ww>=1.54&&y+hh>2.58){
          E.fitting(ctx,g,'condenser',u,Math.max(2.34,y),.226)
          continue
        }
        if(!floor&&street&&panel&&W>8&&ww>1.37&&!j){
          if(!industrial||H>4.87)g.poster(u,1.079,.172,1.164,1.602,(i*5)%24)
          if(!industrial)continue
        }
        if(floor===1&&street&&['terrace','clinic'].includes(form)&&j===Math.floor(n/2)){
          E.fitting(ctx,g,'bay-window',u,3.847,.015,0,{height:.871,width:Math.min(1,span/3.08)})
          continue
        }
        const boarded=!industrial&&!floor&&j%3===1&&i%3===1&&form!=='lodge'
        g.box(u,y,.045,ww,hh,.105,C.ink,3)
        // The west window of the line tender's house is still on a
        // battery. Its light catches the last bend before Pine Lodge.
        const lamplit=h.id==='S-056'&&!street&&angle===PI&&j===0
        if(lamplit)ctx.lamp(g,u,1.06,1.84,2)
        const live=lamplit||(j*13+floor*7+i*19+Math.round(2*angle))%9===2||form==='lodge'&&street
        const base=lamplit?C.mint:live?tint(light,.676):C.glass
        g.rect([u-ww*.46,y+.08,.122],[u+ww*.46,y+.08,.122],[u+ww*.46,y+hh-.08,.122],
          [u-ww*.46,y+hh-.08,.122],base,live?1:59,[0,0,1])
        if(boarded){
          for(let k=0;k<3;k++)g.box(u,y+.112+k*.412,.187,ww+.12,.279,.087,k===1?C.wood:C.clay,13)
          g.pipe([u-.448*ww,y+.17,.251],[u+.41*ww,y+hh-.201,.251],.113,C.wood,13,4)
        }else{
          for(let k=1;k<(industrial?4:2);k++)g.box(u+ww*(k/(industrial?4:2)-.5),y,.146,.082,hh,.057,C.iron)
          if(!industrial)g.box(u,y+hh*.737,.15,ww,.06,.065,C.iron)
        }
        g.box(u,y-.041,.081,ww+.13,.083,.29,C.smoke)
        if(street&&apartments&&floor>0&&j%2===i%2&&span>2.4){
          const size=Math.min(.95,span/3.484)
          E.fitting(ctx,g,'balcony',u,floor*3.6-.381,.117,0,{width:size,paint:{red:faceTint}})
        }
        if(street&&shops&&!floor&&!boarded&&span>2.65&&Math.abs(u-a)>3.55){
          E.fitting(ctx,g,'awning',u,2.388,.124,0,{width:Math.min(1.18,span/3.8),paint:{cab:faceTint}})
        }
      }
    }
    if(!street&&angle===PI&&industrial&&W>=7.35&&H>=4.818)
      E.shutters(g,0,Math.min(W*.54,5.06),Math.min(H-1.63,4.52),faceTint,true)
    if(form==='terrace'){
      g.box(0,3.013,.068,W,.294,.38,faceTint,3)
      g.box(0,3.272,.062,W,.12,.47,C.tar,3)
    }
    // Back of house drop wire and switch. Keep all fittings within the
    // solid outline except for their visible hardware.
    if(angle===PI&&i%4===0&&W>6){
      g.pipe([W*.5-.831,1.4,.14],[W*.5-.831,H+.02,.14],.051,C.ink,3,4)
      E.fitting(ctx,g,'knife-box',W*.5-.831,1.104,.168)
    }
  }
  const shade=shops?C.cream:form==='lodge'?C.wood:C.tar
  front.box(a,2.93,.57,3.35,.25,1.46,shade,3)
  front.box(a,3.0,1.31,2.94,.07,.08,open?light:C.rust,open?1:0)
  if(open)ctx.lamp(front,a,1.5,2.66,tintIndex)
  for(const sign of [-1,1]){
    front.pipe([a+sign*1.426,3.792,.128],[a+sign*1.426,3.174,1.119],.046,C.iron,13,4)
    front.box(a+sign*1.186,.031,.146,.129,2.913,.264,faceTint,13)
  }
  if(shops){
    front.box(a,3.21,.167,2.889,.517,.264,C.tar,13)
    for(let j=0;j<5;j++){
      const u=a-.883+j*.429
      front.box(u,3.313,.337,.263,j===1?.158:.281,.13,open?light:faceTint,open?1:0)
    }
  }
  if(form==='plant'||form==='smokehouse'){
    const u=form==='plant'?-w*.42:-w*.31,v=-d*.24,h0=form==='plant'?H+.41:H+1
    const hi=h0+6+i%4
    f.pipe([u,h0-.68,v],[u,hi,v],.62,C.rust,13,9,.51,true)
    for(let j=0;j<2;j++)f.pipe([u,hi-.62-j*.859,v],[u,hi-.22-j*.859,v],.546,C.chalk,0,9)
  }
}
module.exports={frontage}

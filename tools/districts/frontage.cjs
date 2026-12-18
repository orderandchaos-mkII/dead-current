// The front still follows the surveyed path. Service entrances are measured
// from the same frame as the exterior windows, shutters and interior walls.
'use strict'
const O=require('../../design/maps/structures.cjs')
const {C,tint}=require('./mesh.cjs')
const E=require('./elevations.cjs')
const {passage}=require('./passages.cjs')
const {rooms}=require('./shop-rooms.cjs')
const signwork=require('./shop-signs.cjs')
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
  // This flag allocates a search site. The other addresses provide shelter
  // and alternate routes without changing the order of the raid inventory.
  const loot=h.counter??(petrol||i%3===0||i%13===4)
  const {role,use,exits}=passage(h)
  const doors=[{face:0,pos:a,width:2.2},...exits.map(e=>({...e,width:2.08}))]
  const windows=[],shutters=[]
  const top=industrial?Math.min(H-.22,5.8):form==='chapel'?Math.min(H-.22,5.2):3.43
  mesh.begin(0,'street blocks')
  const front=f.local(0,d/2)
  ctx.footprint(h,'foyer',1,top)
  Object.assign(ctx.plots.at(-1),{use,form,role})
  const elevation=face=>f.local(0,0,face*PI/2).local(0,(face%2?w:d)*.5)
  for(const {face,pos,width} of doors){
    const g=elevation(face)
    ctx.threshold(g,pos,width)
    rows.aisles.push(world(g,pos,-1.06),world(g,pos,1.06))
  }
  f.box(0,-.07,0,w,.10125,d,C.iron,11)
  f.box(0,top,0,w-.4,.17,d-.4,C.tar,0)
  hull(f,0,0,w-.58,d-.58,H-top,top)
  rows.cover.push([...world(f,0,0),w,d,Math.sin(f.theta),Math.cos(f.theta)])
  f.box(0,H,0,w+.58,.34,d+.58,C.tar,13)
  E.roof(ctx,h,i,f,w,d,H,form,col)
  // Reuse the exact roof deck for later skyline and planting passes.
  ctx.roofs??=new Map()
  ctx.roofs.set(h.id,{f,w,d,H,form,i,doors,deck:f.local(0,0,0,H+.34)})
  const shops=['arcade','shop','booth','hotel'].includes(form)
  const shopSign=signwork.shops[h.id]
  const panel=industrial||form==='booth'
  const stripe=['clinic','flats','hotel'].includes(form)
  const faceTint=i%2?E.brine:E.oxide
  const apartments=form==='flats'||form==='hotel'
  for(const face of [0,2,1,-1]){
    const angle=face*PI/2,W=face%2?d:w
    const g=elevation(face),street=face===0
    if(petrol&&face===-1){
      require('./forecourt.cjs').cashier(ctx,f,w,d,H,(x,z,w,d,ht,base=0)=>{
        f.box(x,base,z,w,ht,d,col,paint[h.kind])
        hull(f,x,z,w,d,ht,base)
      })
      continue
    }
    const door=doors.find(e=>e.face===face)
    const clear=(u,r)=>!door||Math.abs(u-door.pos)>r+door.width*.5+.19
    const wall=(l,r,y=0)=>{
      const u=(l+r)/2
      g.box(u,y,-.145,r-l,H-y,.29,col,paint[h.kind])
      hull(g,u,-.145,r-l,.29,H-y,y)
      if(!street&&!y)g.box(u,.02,.04,r-l,.52,.15,C.iron,3)
    }
    const edgeX=W*.5-(face%2?.29:0)
    if(!door)wall(-edgeX,edgeX)
    else{
      const {pos:u,width:span}=door,half=span/2
      if(Math.abs(u)+half>=edgeX)throw Error('Entrance past corner '+h.id)
      wall(-edgeX,u-half)
      wall(u-half,u+half,2.88)
      wall(u+half,edgeX)
      // Personnel doors have a double-sided reveal, weather hood and an
      // illuminated lintel visible from the dark end of the building.
      g.box(u,2.88,-.138,span+.36,.211,.571,C.tar,13)
      g.box(u,2.932,-.433,span-.28,.069,.034,face?C.mint:light,1)
      if(!street){
        for(const sign of [-1,1]){
          g.box(u+sign*(half+.116),.022,-.128,.15,2.86,.54,faceTint,13)
          g.box(u+sign*(half+.116),.645,.151,.102,.28,.032,industrial?C.gold:C.cream)
        }
        g.box(u,2.91,.374,span+.56,.147,.78,C.tar,3)
        g.box(u,2.894,.746,span*.54,.098,.096,C.mint,1)
      }
    }
    const edge=industrial?.383:.237
    for(const s of [-1,1]){
      g.box(s*(W*.5-edge),.01,.052,edge,H,.164,C.tar,3)
      if(industrial)g.box(s*(W*.5-edge),.112,.115,edge*.59,H-.13,.126,E.slate,13)
    }
    if(!door||Math.abs(door.pos)<W*.5-2.39){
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
      shutters.push({face,u,bay})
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
        const bay=Math.min(5.8,(W-1.29)/bays-.46)
        E.shutters(g,u,bay,H,faceTint,i%3===0&&!j)
        shutters.push({face,u,bay})
      }
      continue
    }
    const n=Math.max(1,Math.floor((W-.556)/(industrial?4.25:3.26)))
    const span=(W-1.22)/n
    for(let j=0;j<n;j++){
      const u=(j+.5-n/2)*span
      // Between support columns only. Do not put a second pane over a
      // steel shutter, blocked door or projecting upper window.
      if(industrial&&j&&clear(u-span/2,.126))g.box(u-span/2,.047,.144,.206,H-.04,.259,E.slate,13)
      const ww=Math.min(industrial?3.85:shops?3.021:2.188,span-.584)
      for(let floor=0;floor<floors;floor++){
        if(!floor&&!clear(u,ww/2+.09))continue
        const y=industrial?H-1.83:shops&&!floor?.863:1.154+floor*3.6
        const hh=industrial?.861:shops&&!floor?1.711:1.446
        if(industrial&&!clear(u,ww/2+.57)&&y<3.32)continue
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
        if(!floor&&y+hh<top-.12)windows.push({face,u,y,ww,hh,base,live,boarded})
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
        const besideBlade=shopSign&&Math.abs(u-signwork.position(w,a,shopSign[2]))<1.968
        if(street&&apartments&&floor>0&&j%2===i%2&&span>2.4&&!besideBlade){
          const size=Math.min(.95,span/3.484)
          E.fitting(ctx,g,'balcony',u,floor*3.6-.381,.117,0,{width:size,paint:{red:faceTint}})
        }
        if(street&&shops&&!floor&&!boarded&&span>2.65&&Math.abs(u-a)>3.55){
          E.fitting(ctx,g,'awning',u,2.388,.124,0,{width:Math.min(1.18,span/3.8),paint:{cab:faceTint}})
        }
      }
    }
    if(!loading&&angle===PI&&industrial&&W>=7.35&&H>=4.818){
      const bay=Math.min(W*.54,5.06)
      E.shutters(g,0,bay,Math.min(H-1.63,4.52),faceTint,true)
      shutters.push({face,u:0,bay})
    }
    if(form==='terrace'){
      g.box(0,3.013,.068,W,.294,.38,faceTint,3)
      g.box(0,3.272,.062,W,.12,.47,C.tar,3)
    }
    // Back of house drop wire and switch. Keep all fittings within the
    // solid outline except for their visible hardware.
    if(angle===PI&&i%4===0&&W>6&&clear(W*.5-.831,.6)){
      g.pipe([W*.5-.831,1.4,.14],[W*.5-.831,H+.02,.14],.051,C.ink,3,4)
      E.fitting(ctx,g,'knife-box',W*.5-.831,1.104,.168)
    }
  }
  const shade=shops?C.cream:form==='lodge'?C.wood:C.tar
  front.box(a,2.93,.57,3.35,.25,1.46,shade,3)
  front.box(a,3.0,1.31,2.94,.07,.08,light,1)
  ctx.lamp(front,a,1.5,2.66,tintIndex)
  for(const sign of [-1,1]){
    front.pipe([a+sign*1.426,3.792,.128],[a+sign*1.426,3.174,1.119],.046,C.iron,13,4)
    front.box(a+sign*1.186,.031,.146,.129,2.913,.264,faceTint,13)
  }
  if(shopSign)signwork.signs(ctx,h.id,front,w,a,H)
  else if(shops){
    front.box(a,3.21,.167,2.889,.517,.264,C.tar,13)
    for(let j=0;j<5;j++){
      const u=a-.883+j*.429
      front.box(u,3.313,.337,.263,j===1?.158:.281,.13,light,1)
    }
  }
  if(form==='plant'||form==='smokehouse'){
    const u=form==='plant'?-w*.42:-w*.31,v=-d*.24,h0=form==='plant'?H+.41:H+1
    const hi=h0+6+i%4
    f.pipe([u,h0-.68,v],[u,hi,v],.62,C.rust,13,9,.51,true)
    for(let j=0;j<2;j++)f.pipe([u,hi-.62-j*.859,v],[u,hi-.22-j*.859,v],.546,C.chalk,0,9)
  }
  rooms(ctx,{h,i,f,w,d,doors,windows,shutters,role,loot,industrial,top,form,tintIndex})
}
module.exports={frontage}

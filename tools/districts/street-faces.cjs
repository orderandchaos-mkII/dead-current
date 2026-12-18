// The sealed part of a block is built as one solid volume. Draw recesses,
// window bars and shutter slats as painted faces. Only the eaves, frames,
// downpipes and fittings that change the silhouette need depth.
'use strict'
const {C,PI,pair,tint,panel,brine,zinc,slate,oxide,ochre,gels}=require('./room-kit.cjs')
const {pitch}=require('./elevations.cjs')
const {word}=require('./shop-signs.cjs')
const {mix}=require('./mesh.cjs')
const types={
  tenement:['flats','Shops and flats',C.chalk,55],
  parade:['store','Shopping parade',brine,54],
  court:['house','Workers’ terrace',C.clay,57],
  ice:['plant','Cold storage',zinc,56],
  freight:['shed','Bonded warehouse',slate,56],
  barn:['farm','Threshing shed',C.clay,57],
  salt:['shed','Salting shed',C.wood,57],
  net:['shed','Net loft',brine,57],
  tooth:['plant','Machine hall',C.clay,58],
  exchange:['civic','Switch house',C.smoke,55],
  lock:['shed','Lockup garages',zinc,56],
  tally:['room','Time office',C.cream,58]
}

const {glass,gates,service}=require('./street-fittings.cjs')
const {frontage}=require('./neon.cjs')

// Shutters sit flush to the masonry. A continuous rail and bright hasp
// make the difference from the working, recessed doorways legible.
function shutter(g,x,y,w,h,c,cold,index,type){
  panel(g,x,y,.041,w,h,C.ink)
  panel(g,x,y+.065,.081,w-.16,h-.24,c,56)
  if(cold){
    panel(g,x,y,.115,.11,h,C.tar)
    for(const s of pair){
      const u=x+s*w*.25
      panel(g,u,y+.14,.145,w*.46,.44,zinc)
      g.box(x+s*.23,y+.89,.16,.067,.66,.127,C.iron,13)
      for(let j=0;j<3;j++)panel(g,u,y+.741+j*.07,.147,w*.38,.042,C.tar)
    }
  }else{
    gates(g,x,y,w,h,type,mix(C.ink,c,.294))
    g.box(x,y+.13,.143,w-.084,.089,.17,C.iron,13)
  }
  panel(g,x,y+.66,.201,.62,.165,C.ink)
  panel(g,x,y+.693,.227,.51,.103,index%3?ochre:oxide)
  g.box(x,y+.55,.213,.084,.224,.094,C.chalk,13)
  g.box(x,y+h-.145,.133,w+.22,.26,.332,C.iron,13)
}

// Paper on masonry only needs one step of separation from the plaster.
// On shutters and vents a steel notice board bridges the profiled face.
function notice(g,x,y,w,h,index,depth){
  if(depth)g.box(x,y-.052,depth/2-.008,w+.104,h+.104,depth+.016,slate,13)
  g.poster(x,y,depth+.025,w,h,index)
}

function housing(ctx,f,p,index,H,paint){
  const {w,d,form,kit,floors}=p,shopsBelow=form==='parade'||form==='tenement'
  const street=f.local(0,d/2)
  for(const side of [0,1,2,3]){
    const front=side===0,end=side%2,W=end?d:w
    const g=f.local(0,0,side*PI/2).local(0,(end?w:d)/2)
    const bays=Math.max(1,Math.floor(W/(front&&shopsBelow?4.66:3.83)))
    const step=W/bays
    for(let i=0;i<bays;i++){
      const x=(i+.5)*step-W*.5,k=index+3*i+5*side
      const utility=end&&(side===1?-1:1)===kit.hand&&i===(side===1?bays-1:0)
      if(front&&shopsBelow){
        shutter(g,x,.028,step-.49,2.786,i%2?slate:mix(paint,C.iron,.38),false,k,kit.gate)
        if(i)g.box(x-step/2,.025,.09,.29,H-.04,.29,C.iron,13)
      }else if(!utility&&(!end||k%2)){
        glass(g,x,1.136,step*.62,1.524,k,null,kit.windows)
        for(const s of pair)panel(g,x+s*step*.145,1.08,.19,.047,1.62,zinc)
        g.box(x,1.003,.09,step*.65,.121,.276,slate,13)
      }
      if(end&&k%2===0)continue
      for(let n=1;n<floors;n++){
        const seed=k+7*n,y=4.742+(n-1)*3.14
        glass(g,x,y,step*.64,1.638,seed,seed%13===0?gels[(index+n)%4]:null,kit.windows)
        if(front&&form==='tenement'&&i%2===1){
          g.box(x,y-.43,.46,step*.838,.207,1.047,slate,13)
          g.box(x,y-.25,.893,step*.806,.67,.11,k%3?brine:oxide,56)
          for(const s of pair)g.box(x+s*step*.396,y-.25,.465,.084,.67,.877,C.iron)
        }
      }
    }
    if(floors>1)g.box(0,3.74,.061,W,.21,.205,slate,13)
    if(end){
      const direction=side===1?1:-1
      if(-direction===kit.hand)service(g,W,direction,kit,H)
      else if(bays>1){
        // End bays alternate between blank brick and barred windows.
        const bay=(index+5*side)%2
        notice(g,(bay+.5)*step-W*.5,1.08,1.04,1.51,index,0)
      }
    }
  }
  if(shopsBelow){
    frontage(ctx,street,p,H)
    if(w>15)notice(street,w/2-.772,1.036,.78,1.206,index+2,.197)
  }else{
    street.box(0,2.958,.28,w+.21,.234,.719,paint,13)
    if(index%3===1)street.box(0,2.891,.452,1.596,.087,.141,C.cream,1)
  }
}

function works(ctx,f,p,index,H,paint){
  const {w,d,form}=p
  const ice=form==='ice',power=form==='exchange',garage=form==='lock'
  const bays=Math.max(1,Math.floor(w/(garage?3.74:power?4:5.6)))
  const step=w/bays,front=f.local(0,d/2),back=f.local(0,-d/2,PI)
  const height=Math.min(garage?2.737:3.79,H-1.11),light=index%4
  const rail=ice?brine:garage?oxide:C.iron
  for(let i=0;i<bays;i++){
    const x=(i+.5)*step-w*.5,k=index+i
    if(power||(!garage&&bays>2&&k%3===1)){
      panel(front,x,.937,.066,step*.68,1.72,C.ink)
      for(let j=0;j<7;j++)panel(front,x,1+j*.224,.106,step*.63,.084,zinc)
      front.box(x,2.756,.135,step*.71,.107,.367,C.tar)
      if(!power||i===0)notice(front,x,.484,.641,.863,3+k,.147)
    }else{
      shutter(front,x,.026,Math.min(5.62,step-.65),height,
        ice?zinc:mix(rail,paint,(k%3)*.22),ice,k,p.kit.gate)
    }
    if(i)front.box(x-step/2,.02,.074,.296,H-.04,.284,slate,13)
    if(!garage&&H>5.04){
      glass(front,x,H-1.467,step*.723,.775,k,k%8?null:gels[light],p.kit.windows)
      glass(back,x,H-1.467,step*.773,.675,k+2,null,p.kit.windows)
    }
    if(i)back.box(x-step/2,.026,.063,.23,H-.04,.263,slate,13)
  }
  front.box(0,height+.147,.357,w+.116,.199,.88,C.tar,13)
  front.box(0,height+.134,.809,w+.108,.193,.083,ice?brine:ochre,13)
  const lampX=(index%bays+.5)*step-w*.5
  if(index%3!==1){
    front.box(lampX,height+.065,.633,2.163,.101,.144,gels[light],74)
    ctx.lamp(front,lampX,1.08,height,light)
  }
  if(power||ice||form==='tooth'){
    const x=(index%2?1:-1)*(w*.5-1.076)
    front.box(x,height+.216,.299,1.726,.86,.276,C.tar,13)
    word(front,String(10+index%88),x,height+.392,.471,.49,ice?C.mint:C.gold)
  }
  for(const s of pair){
    const end=f.local(s*w/2,0,-s*PI/2)
    panel(end,0,.49,.041,d,garage?.25:.47,rail,13)
    if(!garage)glass(end,0,Math.min(3.532,H-1.28),d*.58,.797,index,null,p.kit.windows)
    if(s===p.kit.hand)service(end,d,-s,p.kit,H)
    else if(!garage)notice(end,-s*d*.23,1.057,1.042,1.547,index+3,0)
  }
  // Exposed standpipe on the service side, with the return tucked back
  // into the wall. Leave the narrow route behind it clear at eye level.
  back.pipe([-w*.5+.55,.03,.127],[-w*.5+.55,H,.127],.104,rail,13)
  back.pipe([-w*.5+.55,H*.63,.126],[w*.25,H*.63,.126],.091,rail,13)
  back.pipe([w*.25,H*.63,.126],[w*.25,H*.63,-.08],.091,rail,13)
}

function skyline(ctx,f,p,index,H,paint){
  const {w,d,form}=p,roof=f.local(0,0,0,H+.34)
  if(form==='tooth'){
    // North lights. Each bank has a steep, dark glazing strip facing
    // the dock, with a long sloping metal return towards the mill.
    const n=Math.max(2,Math.round(w/5.26)),step=w/n
    for(let i=0;i<n;i++){
      const g=roof.local((i+.5)*step-w/2,0)
      const a=step*.5,b=d*.5,t=1.78
      for(const s of pair)ctx.mesh.tri(g.pt(-a,0,s*b),g.pt(a,0,s*b),g.pt(a,t,s*b),
        paint,g.normal([0,0,s]),58)
      g.rect([-a,0,-b],[a,t,-b],[a,t,b],[-a,0,b],slate,13)
      g.box(a-.042,.013,0,.112,t,d,C.tar,13)
      g.box(a+.032,.152,0,.038,t-.334,d-.441,C.glass,13)
      g.box(a-.11,t-.021,0,.372,.139,d+.36,zinc,13)
    }
  }else if(['net','salt','court','barn'].includes(form)){
    pitch(ctx,roof.local(0,0,PI/2),d,w,Math.min(2.54,d*.246),slate,paint,57,.32)
    if(form==='court')for(const side of pair)
      roof.box(side*(w*.5-.776),.08,-.809,.621,2.9,.663,C.clay,58)
  }else if(form!=='lock'){
    const s=index%2?1:-1
    const g=roof.local(w*.226*s,-d*.166)
    g.box(0,.01,0,4.28,.259,2.701,slate,13)
    g.box(0,.247,0,3.746,1.277,2.177,paint,56)
    g.box(0,1.51,0,3.936,.14,2.411,C.tar,13)
    for(let i=0;i<4;i++)panel(g,0,.55+i*.193,1.115,2.877,.093,C.ink)
    if(form==='tenement'||form==='exchange'){
      g.pipe([1,.16,0],[1,4.12,0],.069,C.iron,13,4)
      for(const y of [3.27,3.77,4.1])g.box(1,y,0,2.764,.062,.059,zinc)
      g.box(1,4.16,0,.176,.24,.176,C.rose,74)
    }
  }
}

function face(ctx,f,p,index){
  const {w,d,form}=p
  const [kind,use,colour,material]=types[form]
  const hues={stock:colour,oxide,olive:C.moss,lagoon:brine,chalk:C.chalk,mulberry:C.plum}
  const paint=tint(mix(colour,hues[p.kit.paint],.654),.85+(index%6)*.055)
  const floors=({tenement:3+index%3,parade:1+index%2,court:2,tally:2})[form]||1
  const home=floors>1||form==='parade'
  const H=home?4.39+(floors-1)*3.14:form==='lock'?3.91:5.46+index%4*.72
  Object.assign(p,{kind,use:p.sign?p.sign+' · '+use:use,floors})
  // Split long runs before wall texture coordinates saturate. No hidden
  // transverse faces inside a row. The roof and collision cover all bays.
  const pieces=Math.ceil(w/30)
  for(let i=0;i<pieces;i++){
    const x=((i+.5)/pieces-.5)*w
    for(const s of pair)panel(f.local(0,s*d/2,s===1?0:PI),x,-.09,0,w/pieces,H+.09,
      s===1?paint:tint(paint,.78),material)
  }
  for(const s of pair)panel(f.local(s*w/2,0,-s*PI/2),0,-.09,0,d,H+.09,tint(paint,.86),material)
  f.box(0,-.061,0,w+.045,.446,d+.045,C.iron,13)
  f.box(0,H,0,w+.58,.34,d+.58,C.tar,13)
  if(home)housing(ctx,f,p,index,H,paint)
  else works(ctx,f,p,index,H,paint)
  skyline(ctx,f,p,index,H,paint)
  return H+.34
}
module.exports={face}

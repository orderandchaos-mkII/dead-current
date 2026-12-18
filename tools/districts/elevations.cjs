// Elevations follow the plan's actual access side. Locals start on the
// centre of the floor plate with +Z towards the entrance. Every silhouette
// uses the same authored roof and fitting pieces on the atlas and in play.
'use strict'
const {C,tint,unit}=require('./mesh.cjs')
const {install}=require('./catalogue.cjs')
const PI=Math.PI
const slate=[.16,.223,.285],zinc=[.407,.45,.47],brine=[.162,.356,.344]
const oxide=[.491,.165,.168]
const uses={
  'Ice docks':['freezer','net','smokehouse'],'Seals yard':['garage','arcade','freezer','shop'],
  'Scale Row':['flats','hotel'],'Dispatch stop':['cottage','terrace','shop'],
  'Signal ridge':['relay','garage','plant'],'Spindle':['saw','plant','saw','smokehouse'],
  'Forecourt':['garage','shop','booth'],'Tithe farm':['farm','barn','net'],
  'Settling tanks':['plant','relay','saw'],'East ferry':['net','freezer','garage'],
  'Exchange':['flats','hotel','flats','terrace'],'Station':['shop','arcade','booth'],
  'Clinic':['clinic','hotel','clinic'],'Dry dock':['garage','saw','smokehouse'],
  'Charcoal Row':['smokehouse','shop','shed'],'Lime bank':['cottage','farm'],
  'Threshing yard':['barn','farm','net'],'Tide parish':['chapel','clinic','terrace'],
  'Old quay':['terrace','shop','cottage','terrace'],'Pine Lodge':['lodge','cottage'],
  'Drain works':['plant','relay','garage'],'Abutment':['net','shop','booth'],
  'Mill':['saw','barn','saw','plant'],'Sluice':['plant','relay','garage'],
  'High Street':['hotel','flats','terrace'],'Ferry landing':['net','booth','shop'],
  'Cannery':['freezer','smokehouse','saw']
}
function type(h,i){
  if(h.id==='S-056')return 'lodge'
  if(h.id==='K-066')return 'fuel'
  const choices=uses[h.group]
  return h.form||(choices?choices[i%choices.length]:h.kind)
}
function fitting(ctx,f,id,x,y,z,angle=0,style={}){
  install(ctx,f.local(x,z,angle,y),id,{scenery:true,...style})
}
function pitch(ctx,f,W,D,rise,colour=slate,wall=C.wood,material=57,over=.5){
  const a=W/2,b=D/2,r=a+over,z=b+over,t=rise/a
  const edge=-over*t
  // A real ridge, fascia boards and distinct eaves from every angle.
  for(const s of [-1,1]){
    const end=f.local(0,s*b,s===-1?PI:0)
    ctx.mesh.tri(end.pt(-a,-.04,0),end.pt(a,-.04,0),end.pt(0,rise,0),
      wall,end.normal([0,0,1]),material)
    end.box(0,.013,.035,W,.216,.18,C.tar,13)
    const n=unit([s*t,1,0])
    f.rect([0,rise,-z],[s*r,edge,-z],[s*r,edge,z],[0,rise,z],colour,13,n)
    f.rect([0,rise-.134,-z],[s*r,edge-.134,-z],[s*r,edge-.134,z],[0,rise-.134,z],C.tar,3,[0,-1,0])
    f.box(s*r,edge-.154,0,.107,.215,2*z+.12,slate,13)
    for(const sign of [-1,1]){
      f.pipe([0,rise-.027,sign*z],[s*r,edge-.027,sign*z],.158,C.tar,3,4,.141,true)
      f.pipe([0,rise+.023,sign*(z+.099)],[s*r,edge+.023,sign*(z+.099)],.068,zinc,3,4)
    }
    const rows=Math.max(4,Math.round(D/1.817))
    for(let j=1;j<rows;j++){
      const v=(j/rows-.5)*2*z
      f.pipe([0,rise+.035,v],[s*r,edge+.035,v],.057,tint(colour,1.34),13,4)
    }
  }
  f.box(0,rise-.09,0,.266,.232,2*z+.149,slate,13)
}
function roof(ctx,h,i,f,w,d,H,form,col){
  const g=f.local(0,0,0,H+.34)
  const long=w>1.4*d&&form!=='lodge'&&form!=='chapel'
  const [W,D]=long?[d,w]:[w,d]
  const a=long?g.local(0,0,PI/2):g
  const b=W/2
  if(['barn','farm','lodge','chapel','cottage','net','smokehouse','terrace'].includes(form)){
    const red=['barn','farm','smokehouse'].includes(form)
    const rise=Math.min(W*(form==='lodge'?.806:form==='chapel'?.648:form==='net'?.235:.365),10.8)
    pitch(ctx,a,W,D,rise,red?(i%2?oxide:C.rust):i%4?slate:brine,col,red?56:57,form==='lodge'?.823:.54)
    for(const dir of [1,-1]){
      const end=a.local(0,dir*D/2,dir<0?PI:0)
      if(form==='lodge'){
        const t=Math.min(2.8,rise*.47)
        end.rect([-b*.53,.36,.044],[b*.53,.36,.044],[.09,t,.044],[-.09,t,.044],C.glass,59,[0,0,1])
        end.box(0,.199,.105,.151,rise-.24,.18,C.cream,13)
        for(const s of [-1,1]){
          end.pipe([s*b*.69,.098,.106],[0,rise*.84,.106],.121,C.wood,13,5)
          end.box(s*.617,.42,.081,.837,t*.45,.092,s<0?C.mint:brine,s<0?1:59)
        }
      }else if(rise>1.73){
        end.box(0,.578,.065,1.49,.991,.103,C.ink,3)
        for(let j=0;j<4;j++)end.box(0,.602+j*.238,.144,1.53,.094,.16,slate,13)
      }
    }
    if(['terrace','cottage'].includes(form)&&rise>2.31){
      const count=D>12?2:1
      for(let j=0;j<count;j++){
        const v=(j*2-count+1)*D*.242
        fitting(ctx,a,'dormer',b-.64,.394,v,-PI/2,{depth:Math.min(1.72,b*.421)})
      }
    }
    if(form!=='net'&&form!=='barn'){
      const y=rise+.71
      a.box(-b*.469,0,-D*.217,.774,y,.959,C.clay,58)
      a.box(-b*.469,y,-D*.217,.922,.207,1.093,C.tar,13)
    }
    return
  }
  if(form==='saw'||form==='freezer'||form==='plant'){
    const n=Math.max(1,Math.floor(W/6.3)),k=Math.max(1,Math.floor(D/5.6))
    for(let v=0;v<k;v++)for(let u=0;u<n;u++)
      fitting(ctx,a,'northlight',W*((u+.5)/n-.5),0,D*((v+.5)/k-.5),0,{
        width:Math.min(1.82,(W/n-.47)/6.17),height:form==='freezer'?.67:1,
        depth:Math.min(1.62,(D/k-.591)/4),paint:(i+u+2*v)%4?{}:{leafglass:C.mint,jade:C.mint}})
    return
  }
  // Inset plant rooms give apartment blocks an uneven skyline.
  const tall=['flats','hotel','clinic'].includes(form)
  if(tall){
    g.box(w*.16,0,-d*.154,w*.423,2.607,d*.56,slate,55)
    g.box(w*.16,2.529,-d*.154,w*.423+.475,.298,d*.56+.578,C.tar,13)
    if(i%3===1&&w>9.7&&d>6.6)
      fitting(ctx,g,'roof-tank',-w*.264,0,-d*.075,0,{width:.861,height:.932,depth:.887})
    else{
      g.pipe([.72,2.797,-.296],[.72,6.824,-.296],.067,C.iron,3)
      for(let j=0;j<4;j++)g.box(.72,5.272+j*.417,-.296,1.972-j*.288,.052,.043,C.chalk)
    }
  }else if(form==='relay'||form==='booth'||form==='arcade'){
    g.box(w*.15,0,-d*.239,w*.56,1.18,1.87,C.iron,56)
    for(let j=0;j<3;j++)g.box(w*.15,.263+j*.231,1-d*.239,w*.51,.132,.12,C.tar,13)
    g.box(0,.11,d*.5,w,.612,.21,C.tar,13)
  }else if(i%3===2)g.prop('vent-box',0,0,0,1.36)
  for(const s of [-1,1]){
    g.box(s*(w/2-.12),-.09,0,.21,.421,d,C.iron,13)
    g.box(0,-.09,s*(d/2-.12),w-.45,.421,.21,C.iron,13)
  }
}
function shutters(g,u,w,H,colour,light=false){
  const h=Math.min(3.92,H-.676)
  g.box(u,.042,.088,w,h,.206,C.tar,3)
  g.box(u,.084,.183,w-.297,h-.361,.115,colour,56)
  for(let y=.286;y<h-.265;y+=.229)g.box(u,y,.255,w-.316,.054,.08,C.iron,3)
  for(let s of [-1,1])g.box(u+s*(w/2-.13),.073,.248,.182,h-.04,.207,C.tar,13)
  g.box(u,h-.26,.236,w+.306,.324,.48,slate,3)
  if(light)g.box(u,h-.054,.516,w*.446,.119,.146,C.rose,1)
  g.box(u,.207,.313,.838,.113,.143,C.chalk,13)
}
module.exports={type,roof,fitting,pitch,shutters,slate,brine,zinc,oxide}
